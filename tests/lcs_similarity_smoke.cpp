#include <iostream>
#include <string>
#include <cmath>
#include <initializer_list>
#include "../src/sequence_similarity.hpp"

void check(
    const std::string &name,
    bool condition,
    bool &allPassed)
{
    std::cout << name << ": "
              << (condition ? "PASS" : "FAIL")
              << '\n';

    if (!condition)
    {
        allPassed = false;
    }
}

bool approximatelyEqual(double first, double second)
{
    return std::fabs(first - second) < 0.000000001;
}

// Create simple token sequences for mathematical tests.
NormalizedTokenSequence makeSequence(
    std::initializer_list<const char *> values)
{
    NormalizedTokenSequence result;

    for (const char *value : values)
    {
        result.push_back(
            NormalizedToken{
                TokenType::Identifier,
                value});
    }

    return result;
}

int main()
{
    bool allPassed = true;

    const NormalizedTokenSequence first =
        makeSequence({"A", "B", "C", "D", "E"});

    const NormalizedTokenSequence substituted =
        makeSequence({"A", "B", "X", "D", "E"});

    const NormalizedTokenSequence shorter =
        makeSequence({"A", "B", "C", "D"});

    const NormalizedTokenSequence inserted =
        makeSequence({"A", "B", "X", "C", "D"});

    const NormalizedTokenSequence empty;

    // Test 1: Identical sequences.
    check(
        "Identical sequences",
        calculateLcsLength(first, first) == 5 &&
            approximatelyEqual(
                calculateLcsSimilarity(first, first), 1.0),
        allPassed);

    // Test 2: One substituted token.
    check(
        "Token substitution",
        calculateLcsLength(first, substituted) == 4 &&
            approximatelyEqual(
                calculateLcsSimilarity(first, substituted),
                0.8),
        allPassed);

    // Test 3: One inserted token.
    check(
        "Token insertion",
        calculateLcsLength(shorter, inserted) == 4 &&
            approximatelyEqual(
                calculateLcsSimilarity(shorter, inserted),
                8.0 / 9.0),
        allPassed);

    // Test 4: Deletion and symmetry.
    check(
        "Token deletion and symmetry",
        calculateLcsLength(inserted, shorter) == 4 &&
            approximatelyEqual(
                calculateLcsSimilarity(inserted, shorter),
                calculateLcsSimilarity(shorter, inserted)),
        allPassed);

    // Test 5: Completely different sequences.
    const NormalizedTokenSequence unrelated =
        makeSequence({"X", "Y", "Z"});

    check(
        "Unrelated sequences",
        calculateLcsLength(first, unrelated) == 0 &&
            approximatelyEqual(
                calculateLcsSimilarity(first, unrelated), 0.0),
        allPassed);

    // Test 6: Repeated tokens.
    const NormalizedTokenSequence repeatedFirst =
        makeSequence({"A", "A", "B"});

    const NormalizedTokenSequence repeatedSecond =
        makeSequence({"A", "B", "B"});

    check(
        "Repeated tokens",
        calculateLcsLength(
            repeatedFirst, repeatedSecond) == 2,
        allPassed);

    // Test 7: Sequence order must be preserved.
    const NormalizedTokenSequence ordered =
        makeSequence({"A", "B", "C"});

    const NormalizedTokenSequence reversed =
        makeSequence({"C", "B", "A"});

    check(
        "Token order preserved",
        calculateLcsLength(ordered, reversed) == 1,
        allPassed);

    // Test 8: Empty first sequence.
    check(
        "Empty first sequence",
        calculateLcsLength(empty, first) == 0 &&
            approximatelyEqual(
                calculateLcsSimilarity(empty, first), 0.0),
        allPassed);

    // Test 9: Empty second sequence.
    check(
        "Empty second sequence",
        calculateLcsLength(first, empty) == 0 &&
            approximatelyEqual(
                calculateLcsSimilarity(first, empty), 0.0),
        allPassed);

    // Test 10: Both sequences empty.
    check(
        "Both sequences empty",
        calculateLcsLength(empty, empty) == 0 &&
            approximatelyEqual(
                calculateLcsSimilarity(empty, empty), 1.0),
        allPassed);

    // Test 11: Token types must match.
    const NormalizedTokenSequence identifier{
        {TokenType::Identifier, "ID1"}};

    const NormalizedTokenSequence stringLiteral{
        {TokenType::StringLiteral, "ID1"}};

    check(
        "Different token types rejected",
        calculateLcsLength(
            identifier, stringLiteral) == 0,
        allPassed);

    // Prepare actual tokenizer output.
    const std::vector<Token> sourceFirst =
        tokenize("a + b + a");

    const std::vector<Token> sourceSecond =
        tokenize("x + y + x");

    const CodeRegion firstRegion{
        0, sourceFirst.size()};

    const CodeRegion secondRegion{
        0, sourceSecond.size()};

    NormalizedTokenSequence normalizedFirst;
    NormalizedTokenSequence normalizedSecond;

    // Test 12: Raw-token integration.
    bool rawPassed =
        normalizeTokenRegion(
            sourceFirst, firstRegion,
            NormalizationMode::Raw, normalizedFirst) &&
        normalizeTokenRegion(
            sourceSecond, secondRegion,
            NormalizationMode::Raw, normalizedSecond) &&
        calculateLcsLength(
            normalizedFirst, normalizedSecond) == 2 &&
        approximatelyEqual(
            calculateLcsSimilarity(
                normalizedFirst, normalizedSecond),
            0.4);

    check(
        "Raw token normalization integration",
        rawPassed, allPassed);

    // Test 13: Canonical-token integration.
    bool canonicalPassed =
        normalizeTokenRegion(
            sourceFirst, firstRegion,
            NormalizationMode::CanonicalIdentifier,
            normalizedFirst) &&
        normalizeTokenRegion(
            sourceSecond, secondRegion,
            NormalizationMode::CanonicalIdentifier,
            normalizedSecond) &&
        calculateLcsLength(
            normalizedFirst, normalizedSecond) == 5 &&
        approximatelyEqual(
            calculateLcsSimilarity(
                normalizedFirst, normalizedSecond),
            1.0);

    check(
        "Canonical normalization integration",
        canonicalPassed, allPassed);

    return allPassed ? 0 : 1;
}