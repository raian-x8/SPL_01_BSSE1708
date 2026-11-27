
#include <iostream>
#include <string>
#include "../src/token_normalization.hpp"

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

int main()
{
    bool allPassed = true;

    const std::vector<Token> tokens =
        tokenize("a + b + a");

    const CodeRegion fullRegion{0, tokens.size()};

    NormalizedTokenSequence result;

    // Test 1: Raw normalization.
    const NormalizedTokenSequence expectedRaw{
        {TokenType::Identifier, "a"},
        {TokenType::Operator, "+"},
        {TokenType::Identifier, "b"},
        {TokenType::Operator, "+"},
        {TokenType::Identifier, "a"}};

    bool rawPassed =
        normalizeTokenRegion(
            tokens, fullRegion,
            NormalizationMode::Raw, result) &&
        result == expectedRaw;

    check("Raw normalization", rawPassed, allPassed);

    // Test 2: Universal identifier placeholder.
    const NormalizedTokenSequence expectedPlaceholder{
        {TokenType::Identifier, "ID"},
        {TokenType::Operator, "+"},
        {TokenType::Identifier, "ID"},
        {TokenType::Operator, "+"},
        {TokenType::Identifier, "ID"}};

    bool placeholderPassed =
        normalizeTokenRegion(
            tokens, fullRegion,
            NormalizationMode::IdentifierPlaceholder, result) &&
        result == expectedPlaceholder;

    check(
        "Identifier placeholder normalization",
        placeholderPassed, allPassed);

    // Test 3: Canonical identifier normalization.
    const NormalizedTokenSequence expectedCanonical{
        {TokenType::Identifier, "ID1"},
        {TokenType::Operator, "+"},
        {TokenType::Identifier, "ID2"},
        {TokenType::Operator, "+"},
        {TokenType::Identifier, "ID1"}};

    bool canonicalPassed =
        normalizeTokenRegion(
            tokens, fullRegion,
            NormalizationMode::CanonicalIdentifier, result) &&
        result == expectedCanonical;

    check(
        "Canonical identifier normalization",
        canonicalPassed, allPassed);

    // Test 4: Consistent identifier renaming.
    const std::vector<Token> renamedTokens =
        tokenize("x + y + x");

    bool renamingPassed =
        normalizeTokenRegion(
            renamedTokens,
            CodeRegion{0, renamedTokens.size()},
            NormalizationMode::CanonicalIdentifier, result) &&
        result == expectedCanonical;

    check(
        "Consistent renaming and mapping reset",
        renamingPassed, allPassed);

    // Test 5: Repeated identifier relationships.
    const std::vector<Token> differentTokens =
        tokenize("x + y + y");

    const NormalizedTokenSequence expectedDifferent{
        {TokenType::Identifier, "ID1"},
        {TokenType::Operator, "+"},
        {TokenType::Identifier, "ID2"},
        {TokenType::Operator, "+"},
        {TokenType::Identifier, "ID2"}};

    bool relationshipPassed =
        normalizeTokenRegion(
            differentTokens,
            CodeRegion{0, differentTokens.size()},
            NormalizationMode::CanonicalIdentifier, result) &&
        result == expectedDifferent &&
        !(result == expectedCanonical);

    check(
        "Repeated identifier relationships preserved",
        relationshipPassed, allPassed);

    // Test 6: Preserve non-identifier tokens.
    const std::vector<Token> literalTokens =
        tokenize("int value = 10;");

    const NormalizedTokenSequence expectedLiteral{
        {TokenType::Keyword, "int"},
        {TokenType::Identifier, "ID1"},
        {TokenType::Operator, "="},
        {TokenType::Number, "10"},
        {TokenType::Punctuation, ";"}};

    bool literalPassed =
        normalizeTokenRegion(
            literalTokens,
            CodeRegion{0, literalTokens.size()},
            NormalizationMode::CanonicalIdentifier, result) &&
        result == expectedLiteral;

    check(
        "Keywords, operators and literals preserved",
        literalPassed, allPassed);

    // Test 7: Normalize only a selected region.
    const NormalizedTokenSequence expectedRegion{
        {TokenType::Identifier, "ID1"},
        {TokenType::Operator, "+"},
        {TokenType::Identifier, "ID2"}};

    bool regionPassed =
        normalizeTokenRegion(
            tokens, CodeRegion{2, 5},
            NormalizationMode::CanonicalIdentifier, result) &&
        result == expectedRegion;

    check(
        "Selected region normalization",
        regionPassed, allPassed);

    // Test 8: Empty region rejection.
    bool emptyPassed =
        !normalizeTokenRegion(
            tokens, CodeRegion{0, 0},
            NormalizationMode::Raw, result) &&
        result.empty();

    check("Empty region rejected", emptyPassed, allPassed);

    // Test 9: Reversed region rejection.
    bool reversedPassed =
        !normalizeTokenRegion(
            tokens, CodeRegion{4, 2},
            NormalizationMode::Raw, result) &&
        result.empty();

    check("Reversed region rejected", reversedPassed, allPassed);

    // Test 10: Out-of-bounds region rejection.
    bool boundsPassed =
        !normalizeTokenRegion(
            tokens, CodeRegion{0, tokens.size() + 1},
            NormalizationMode::Raw, result) &&
        result.empty();

    check(
        "Out-of-bounds region rejected",
        boundsPassed, allPassed);

    // Test 11: Original tokens remain unchanged.
    bool originalPassed =
        tokens.size() == 5 &&
        tokens[0].lexeme == "a" &&
        tokens[2].lexeme == "b" &&
        tokens[4].lexeme == "a";

    check(
        "Original identifiers unchanged",
        originalPassed, allPassed);

    // Test 12: Equality requires matching token types.
    const NormalizedToken identifier{
        TokenType::Identifier, "ID1"};

    const NormalizedToken stringLiteral{
        TokenType::StringLiteral, "ID1"};

    check(
        "Token type included in equality",
        !(identifier == stringLiteral), allPassed);

    return allPassed ? 0 : 1;
}
