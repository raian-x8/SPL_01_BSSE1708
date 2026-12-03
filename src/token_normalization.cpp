
#include "token_normalization.hpp"
#include <unordered_map>

bool normalizeTokenRegion(
    const std::vector<Token> &tokens,
    const CodeRegion &region,
    NormalizationMode mode,
    NormalizedTokenSequence &result)
{
    result.clear();

    // Validate the supplied token region.
    if (region.beginTokenIndex >= region.endTokenIndex ||
        region.endTokenIndex > tokens.size())
    {
        return false;
    }

    // Allocate enough space for the normalized tokens.
    result.reserve(
        region.endTokenIndex - region.beginTokenIndex);

    // Store consistent identifier mappings.
    std::unordered_map<std::string, std::string> identifierMap;

    std::size_t nextIdentifierId = 1;

    // Traverse only the requested token region.
    for (std::size_t i = region.beginTokenIndex;
         i < region.endTokenIndex;
         ++i)
    {
        const Token &token = tokens[i];

        std::string normalizedLexeme = token.lexeme;

        if (token.type == TokenType::Identifier)
        {
            if (mode == NormalizationMode::IdentifierPlaceholder)
            {
                normalizedLexeme = "ID";
            }
            else if (mode == NormalizationMode::CanonicalIdentifier)
            {
                auto existing = identifierMap.find(token.lexeme);

                if (existing != identifierMap.end())
                {
                    normalizedLexeme = existing->second;
                }
                else
                {
                    normalizedLexeme =
                        "ID" + std::to_string(nextIdentifierId);

                    identifierMap.emplace(
                        token.lexeme,
                        normalizedLexeme);

                    ++nextIdentifierId;
                }
            }
        }

        result.push_back(
            NormalizedToken{
                token.type,
                normalizedLexeme});
    }

    return true;
}
