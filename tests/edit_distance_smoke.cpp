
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
        makeSequence({"A", "B", "C", "D"});

    const NormalizedTokenSequence substituted =
        makeSequence({"A", "B", "X", "D"});

    const NormalizedTokenSequence inserted =
        makeSequence({"A", "B", "X", "C", "D"});

    const NormalizedTokenSequence empty;

    // Test 1: Identical sequences.
    check(
        "Identical sequences",
        calculateEditDistance(first, first) == 0 &&
            approximatelyEqual(
                calculateEditSimilarity(first, first), 1.0),
        allPassed);

    // Test 2: Single substitution.
    check(
        "Token substitution",
        calculateEditDistance(first, substituted) == 1 &&
            approximatelyEqual(
                calculateEditSimilarity(first, substituted),
                0.75),
        allPassed);

    // Test 3: Single insertion.
    check(
        "Token insertion",
        calculateEditDistance(first, inserted) == 1 &&
            approximatelyEqual(
                calculateEditSimilarity(first, inserted), 0.8),
        allPassed);

    // Test 4: Deletion and symmetry.
    check(
        "Token deletion and symmetry",
        calculateEditDistance(inserted, first) == 1 &&
            approximatelyEqual(
                calculateEditSimilarity(inserted, first),
                calculateEditSimilarity(first, inserted)),
        allPassed);

    // Test 5: Completely unrelated sequences.
    const NormalizedTokenSequence unrelated =
        makeSequence({"X", "Y", "Z"});

    check(
        "Unrelated sequences",
        calculateEditDistance(first, unrelated) == 4 &&
            approximatelyEqual(
                calculateEditSimilarity(first, unrelated), 0.0),
        allPassed);

    // Test 6: Repeated tokens.
    const NormalizedTokenSequence repeatedFirst =
        makeSequence({"A", "A", "B"});

    const NormalizedTokenSequence repeatedSecond =
        makeSequence({"A", "B", "B"});

    check(
        "Repeated tokens",
        calculateEditDistance(
            repeatedFirst, repeatedSecond) == 1,
        allPassed);

    // Test 7: Different token order.
    const NormalizedTokenSequence ordered =
        makeSequence({"A", "B", "C"});

    const NormalizedTokenSequence reversed =
        makeSequence({"C", "B", "A"});

    check(
        "Token order considered",
        calculateEditDistance(ordered, reversed) == 2,
        allPassed);

    // Test 8: Empty first sequence.
    check(
        "Empty first sequence",
        calculateEditDistance(empty, first) == 4 &&
            approximatelyEqual(
                calculateEditSimilarity(empty, first), 0.0),
        allPassed);

    // Test 9: Empty second sequence.
    check(
        "Empty second sequence",
        calculateEditDistance(first, empty) == 4 &&
            approximatelyEqual(
                calculateEditSimilarity(first, empty), 0.0),
        allPassed);

    // Test 10: Both sequences empty.
    check(
        "Both sequences empty",
        calculateEditDistance(empty, empty) == 0 &&
            approximatelyEqual(
                calculateEditSimilarity(empty, empty), 1.0),
        allPassed);

    // Test 11: Token types must match.
    const NormalizedTokenSequence identifier{
        {TokenType::Identifier, "ID1"}};

    const NormalizedTokenSequence stringLiteral{
        {TokenType::StringLiteral, "ID1"}};

    check(
        "Different token types",
        calculateEditDistance(
            identifier, stringLiteral) == 1,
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
        calculateEditDistance(
            normalizedFirst, normalizedSecond) == 3 &&
        approximatelyEqual(
            calculateEditSimilarity(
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
        calculateEditDistance(
            normalizedFirst, normalizedSecond) == 0 &&
        approximatelyEqual(
            calculateEditSimilarity(
                normalizedFirst, normalizedSecond),
            1.0);

    check(
        "Canonical normalization integration",
        canonicalPassed, allPassed);

    // Test 14: Multiple edit operations.
    const NormalizedTokenSequence mixed =
        makeSequence({"A", "X", "B", "C", "Y"});

    check(
        "Combined insertion and substitution",
        calculateEditDistance(first, mixed) == 2 &&
            approximatelyEqual(
                calculateEditSimilarity(first, mixed), 0.6),
        allPassed);

    return allPassed ? 0 : 1;
}
