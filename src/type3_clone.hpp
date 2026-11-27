
#pragma once

#include <cstddef>
#include <vector>
#include "code_region.hpp"
#include "token_normalization.hpp"

// Configurable Type-3 detection parameters.
struct Type3Config
{
    NormalizationMode normalizationMode =
        NormalizationMode::IdentifierPlaceholder;

    std::size_t minimumBodyTokens = 20;

    std::size_t kGramSize = 4;

    double minimumLcsSimilarity = 0.80;

    double minimumJaccardSimilarity = 0.55;
};

// Information about an accepted Type-3 body pair.
struct Type3BodyMatch
{
    CodeRegion firstRegion{};
    CodeRegion secondRegion{};

    std::size_t firstTokenCount = 0;
    std::size_t secondTokenCount = 0;

    double lcsSimilarity = 0.0;
    double editSimilarity = 0.0;
    double jaccardSimilarity = 0.0;
};

// Validate the supplied detection configuration.
bool isValidType3Config(
    const Type3Config &config);

// Compare one pair of function bodies.
// Invalid configurations throw std::invalid_argument.
// The match record is populated only when accepted.
bool areType3BodyCandidates(
    const std::vector<Token> &firstTokens,
    const CodeRegion &firstRegion,
    const std::vector<Token> &secondTokens,
    const CodeRegion &secondRegion,
    Type3BodyMatch &match,
    const Type3Config &config = Type3Config{});

// Find all Type-3 matches between two region collections.
// Invalid configurations throw std::invalid_argument.
std::vector<Type3BodyMatch> findType3BodyMatches(
    const std::vector<Token> &firstTokens,
    const std::vector<CodeRegion> &firstRegions,
    const std::vector<Token> &secondTokens,
    const std::vector<CodeRegion> &secondRegions,
    const Type3Config &config = Type3Config{});
