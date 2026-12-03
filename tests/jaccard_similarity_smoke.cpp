
#include <iostream>
#include <string>
#include <cmath>
#include <initializer_list>
#include <stdexcept>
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
        makeSequence({"A", "B", "C", "D", "E", "F"});

    const NormalizedTokenSequence inserted =
        makeSequence({"A", "B", "C", "X", "D", "E", "F"});

    const NormalizedTokenSequence empty;

    // Test 1: Identical sequences.
    check(
        "Identical sequences",
        approximatelyEqual(
            calculateJaccardSimilarity(first, first, 3),
            1.0),
        allPassed);

    // Test 2: One inserted token.
    check(
        "Token insertion",
        approximatelyEqual(
            calculateJaccardSimilarity(first, inserted, 3),
            2.0 / 7.0),
        allPassed);

    // Test 3: Symmetry.
    check(
        "Similarity symmetry",
        approximatelyEqual(
            calculateJaccardSimilarity(first, inserted, 3),
            calculateJaccardSimilarity(inserted, first, 3)),
        allPassed);

    // Test 4: Completely unrelated sequences.
    const NormalizedTokenSequence unrelated =
        makeSequence({"X", "Y", "Z"});

    check(
        "Unrelated sequences",
        approximatelyEqual(
            calculateJaccardSimilarity(first, unrelated, 3),
            0.0),
        allPassed);

    // Test 5: Duplicate K-grams counted only once.
    const NormalizedTokenSequence repeatedFirst =
        makeSequence({"A", "B", "A"});

    const NormalizedTokenSequence repeatedSecond =
        makeSequence({"A", "B", "A", "B", "A"});

    check(
        "Duplicate K-grams eliminated",
        approximatelyEqual(
            calculateJaccardSimilarity(
                repeatedFirst, repeatedSecond, 2),
            1.0),
        allPassed);

    // Test 6: Order within a K-gram matters.
    const NormalizedTokenSequence ordered =
        makeSequence({"A", "B", "C"});

    const NormalizedTokenSequence reversed =
        makeSequence({"C", "B", "A"});

    check(
        "Local token order preserved",
        approximatelyEqual(
            calculateJaccardSimilarity(
                ordered, reversed, 2),
            0.0),
        allPassed);

    // Test 7: Single-token K-grams.
    const NormalizedTokenSequence shifted =
        makeSequence({"B", "C", "D"});

    check(
        "Single-token K-grams",
        approximatelyEqual(
            calculateJaccardSimilarity(
                ordered, shifted, 1),
            0.5),
        allPassed);

    // Test 8: K equals sequence length.
    check(
        "Full-length K-grams",
        approximatelyEqual(
            calculateJaccardSimilarity(
                ordered, ordered, 3),
            1.0) &&
            approximatelyEqual(
                calculateJaccardSimilarity(
                    ordered, shifted, 3),
                0.0),
        allPassed);

    // Test 9: Both sequences shorter than k.
    check(
        "Both sequences shorter than k",
        approximatelyEqual(
            calculateJaccardSimilarity(
                ordered, ordered, 4),
            0.0),
        allPassed);

    // Test 10: One sequence shorter than k.
    check(
        "One sequence shorter than k",
        approximatelyEqual(
            calculateJaccardSimilarity(
                ordered, first, 4),
            0.0) &&
            approximatelyEqual(
                calculateJaccardSimilarity(
                    first, ordered, 4),
                0.0),
        allPassed);

    // Test 11: Both sequences empty.
    check(
        "Both sequences empty",
        approximatelyEqual(
            calculateJaccardSimilarity(empty, empty, 3),
            1.0),
        allPassed);

    // Test 12: Only one sequence empty.
    check(
        "One sequence empty",
        approximatelyEqual(
            calculateJaccardSimilarity(empty, first, 3),
            0.0) &&
            approximatelyEqual(
                calculateJaccardSimilarity(first, empty, 3),
                0.0),
        allPassed);

    // Test 13: Token types must match.
    const NormalizedTokenSequence identifier{
        {TokenType::Identifier, "ID1"}};

    const NormalizedTokenSequence stringLiteral{
        {TokenType::StringLiteral, "ID1"}};

    check(
        "Different token types rejected",
        approximatelyEqual(
            calculateJaccardSimilarity(
                identifier, stringLiteral, 1),
            0.0),
        allPassed);

    // Test 14: Preserve individual token boundaries.
    const NormalizedTokenSequence boundaryFirst =
        makeSequence({"AB", "C"});

    const NormalizedTokenSequence boundarySecond =
        makeSequence({"A", "BC"});

    check(
        "Token boundaries preserved",
        approximatelyEqual(
            calculateJaccardSimilarity(
                boundaryFirst, boundarySecond, 2),
            0.0),
        allPassed);

    // Test 15: Reject an invalid K-gram size.
    bool invalidKRejected = false;

    try
    {
        calculateJaccardSimilarity(first, inserted, 0);
    }
    catch (const std::invalid_argument &)
    {
        invalidKRejected = true;
    }

    check(
        "Zero K-gram size rejected",
        invalidKRejected,
        allPassed);

    // Prepare real tokenizer output.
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

    // Test 16: Raw-token integration.
    bool rawPassed =
        normalizeTokenRegion(
            sourceFirst, firstRegion,
            NormalizationMode::Raw, normalizedFirst) &&
        normalizeTokenRegion(
            sourceSecond, secondRegion,
            NormalizationMode::Raw, normalizedSecond) &&
        approximatelyEqual(
            calculateJaccardSimilarity(
                normalizedFirst, normalizedSecond, 2),
            0.0);

    check(
        "Raw normalization integration",
        rawPassed, allPassed);

    // Test 17: Canonical normalization integration.
    bool canonicalPassed =
        normalizeTokenRegion(
            sourceFirst, firstRegion,
            NormalizationMode::CanonicalIdentifier,
            normalizedFirst) &&
        normalizeTokenRegion(
            sourceSecond, secondRegion,
            NormalizationMode::CanonicalIdentifier,
            normalizedSecond) &&
        approximatelyEqual(
            calculateJaccardSimilarity(
                normalizedFirst, normalizedSecond, 2),
            1.0);

    check(
        "Canonical normalization integration",
        canonicalPassed, allPassed);

    // Test 18: Universal placeholder integration.
    bool placeholderPassed =
        normalizeTokenRegion(
            sourceFirst, firstRegion,
            NormalizationMode::IdentifierPlaceholder,
            normalizedFirst) &&
        normalizeTokenRegion(
            sourceSecond, secondRegion,
            NormalizationMode::IdentifierPlaceholder,
            normalizedSecond) &&
        approximatelyEqual(
            calculateJaccardSimilarity(
                normalizedFirst, normalizedSecond, 2),
            1.0);

    check(
        "Identifier placeholder integration",
        placeholderPassed, allPassed);

    return allPassed ? 0 : 1;
}
