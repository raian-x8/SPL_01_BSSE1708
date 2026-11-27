
#include "type3_clone.hpp"

#include "type1_clone.hpp"
#include "type2_clone.hpp"
#include "sequence_similarity.hpp"

#include <cmath>
#include <stdexcept>

bool isValidType3Config(
    const Type3Config &config)
{
    // Only supported normalization modes are valid.
    switch (config.normalizationMode)
    {
    case NormalizationMode::Raw:
    case NormalizationMode::IdentifierPlaceholder:
    case NormalizationMode::CanonicalIdentifier:
        break;

    default:
        return false;
    }

    // The K-gram window must contain tokens.
    if (config.kGramSize == 0)
    {
        return false;
    }

    // Every eligible body must produce a complete K-gram.
    if (config.minimumBodyTokens < config.kGramSize)
    {
        return false;
    }

    // Similarity thresholds must be finite and within [0, 1].
    if (!std::isfinite(config.minimumLcsSimilarity) ||
        config.minimumLcsSimilarity < 0.0 ||
        config.minimumLcsSimilarity > 1.0)
    {
        return false;
    }

    if (!std::isfinite(config.minimumJaccardSimilarity) ||
        config.minimumJaccardSimilarity < 0.0 ||
        config.minimumJaccardSimilarity > 1.0)
    {
        return false;
    }

    return true;
}

namespace
{
    bool isValidRegion(
        const std::vector<Token> &tokens,
        const CodeRegion &region)
    {
        return region.beginTokenIndex <
                   region.endTokenIndex &&
               region.endTokenIndex <= tokens.size();
    }

    // Internal matcher for an already validated configuration.
    bool matchValidatedType3Pair(
        const std::vector<Token> &firstTokens,
        const CodeRegion &firstRegion,
        const std::vector<Token> &secondTokens,
        const CodeRegion &secondRegion,
        Type3BodyMatch &match,
        const Type3Config &config)
    {
        // Prevent stale results after an unsuccessful comparison.
        match = Type3BodyMatch{};

        // Stage 1: Validate both regions.
        if (!isValidRegion(firstTokens, firstRegion) ||
            !isValidRegion(secondTokens, secondRegion))
        {
            return false;
        }

        // Stage 2: Calculate and validate body sizes.
        const std::size_t firstLength =
            firstRegion.endTokenIndex -
            firstRegion.beginTokenIndex;

        const std::size_t secondLength =
            secondRegion.endTokenIndex -
            secondRegion.beginTokenIndex;

        if (firstLength < config.minimumBodyTokens ||
            secondLength < config.minimumBodyTokens)
        {
            return false;
        }

        // Stage 3: Exclude existing Type-1 matches.
        if (areType1BodyCandidates(
                firstTokens, firstRegion,
                secondTokens, secondRegion))
        {
            return false;
        }

        // Stage 4: Exclude existing Type-2 matches.
        if (areType2BodyCandidates(
                firstTokens, firstRegion,
                secondTokens, secondRegion))
        {
            return false;
        }

        // Stage 5: Normalize both function bodies.
        NormalizedTokenSequence firstNormalized;
        NormalizedTokenSequence secondNormalized;

        if (!normalizeTokenRegion(
                firstTokens,
                firstRegion,
                config.normalizationMode,
                firstNormalized) ||
            !normalizeTokenRegion(
                secondTokens,
                secondRegion,
                config.normalizationMode,
                secondNormalized))
        {
            return false;
        }

        // Stage 6: Require sufficient global similarity.
        const double lcsSimilarity =
            calculateLcsSimilarity(
                firstNormalized,
                secondNormalized);

        if (lcsSimilarity < config.minimumLcsSimilarity)
        {
            return false;
        }

        // Stage 7: Require sufficient local pattern similarity.
        const double jaccardSimilarity =
            calculateJaccardSimilarity(
                firstNormalized,
                secondNormalized,
                config.kGramSize);

        if (jaccardSimilarity <
            config.minimumJaccardSimilarity)
        {
            return false;
        }

        // Stage 8: Calculate supporting edit evidence.
        const double editSimilarity =
            calculateEditSimilarity(
                firstNormalized,
                secondNormalized);

        // Stage 9: Populate the accepted match record.
        match.firstRegion = firstRegion;
        match.secondRegion = secondRegion;

        match.firstTokenCount = firstLength;
        match.secondTokenCount = secondLength;

        match.lcsSimilarity = lcsSimilarity;
        match.editSimilarity = editSimilarity;
        match.jaccardSimilarity = jaccardSimilarity;

        return true;
    }
}

bool areType3BodyCandidates(
    const std::vector<Token> &firstTokens,
    const CodeRegion &firstRegion,
    const std::vector<Token> &secondTokens,
    const CodeRegion &secondRegion,
    Type3BodyMatch &match,
    const Type3Config &config)
{
    match = Type3BodyMatch{};

    if (!isValidType3Config(config))
    {
        throw std::invalid_argument(
            "Invalid Type-3 detection configuration");
    }

    return matchValidatedType3Pair(
        firstTokens,
        firstRegion,
        secondTokens,
        secondRegion,
        match,
        config);
}

std::vector<Type3BodyMatch> findType3BodyMatches(
    const std::vector<Token> &firstTokens,
    const std::vector<CodeRegion> &firstRegions,
    const std::vector<Token> &secondTokens,
    const std::vector<CodeRegion> &secondRegions,
    const Type3Config &config)
{
    // Validate once before comparing multiple body pairs.
    if (!isValidType3Config(config))
    {
        throw std::invalid_argument(
            "Invalid Type-3 detection configuration");
    }

    std::vector<Type3BodyMatch> matches;

    for (const CodeRegion &firstRegion : firstRegions)
    {
        for (const CodeRegion &secondRegion : secondRegions)
        {
            Type3BodyMatch match;

            if (matchValidatedType3Pair(
                    firstTokens,
                    firstRegion,
                    secondTokens,
                    secondRegion,
                    match,
                    config))
            {
                matches.push_back(match);
            }
        }
    }

    return matches;
}
