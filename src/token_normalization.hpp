
#pragma once

#include <string>
#include <vector>
#include "tokenizer.hpp"
#include "code_region.hpp"

enum class NormalizationMode
{
    Raw,
    IdentifierPlaceholder,
    CanonicalIdentifier
};

struct NormalizedToken
{
    TokenType type;
    std::string lexeme;

    bool operator==(const NormalizedToken &other) const
    {
        return type == other.type &&
               lexeme == other.lexeme;
    }
};

using NormalizedTokenSequence = std::vector<NormalizedToken>;

bool normalizeTokenRegion(
    const std::vector<Token> &tokens,
    const CodeRegion &region,
    NormalizationMode mode,
    NormalizedTokenSequence &result);
