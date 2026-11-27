
#pragma once

#include <cmath>
#include <iostream>
#include <string>

#include "../src/type3_clone.hpp"

// Compare floating-point similarity scores.
inline bool experimentScoresEqual(
    double first,
    double second)
{
    return std::fabs(first - second) < 0.000000001;
}

// Compare two original token regions.
inline bool experimentRegionsEqual(
    const CodeRegion &first,
    const CodeRegion &second)
{
    return first.beginTokenIndex ==
               second.beginTokenIndex &&
           first.endTokenIndex ==
               second.endTokenIndex;
}

// Verify that the production matcher reproduces
// the independently calculated experimental results.
inline bool verifyProductionType3(
    const std::string &caseId,
    const std::string &configurationName,
    const std::vector<Token> &firstTokens,
    const CodeRegion &firstRegion,
    const std::vector<Token> &secondTokens,
    const CodeRegion &secondRegion,
    bool expectedAccepted,
    double expectedLcs,
    double expectedEdit,
    double expectedJaccard,
    const Type3Config &config)
{
    Type3BodyMatch match;

    const bool actualAccepted =
        areType3BodyCandidates(
            firstTokens,
            firstRegion,
            secondTokens,
            secondRegion,
            match,
            config);

    // Verify the classification decision.
    if (actualAccepted != expectedAccepted)
    {
        std::cerr << caseId
                  << " [" << configurationName << "]"
                  << ": Classification mismatch.\n";

        return false;
    }

    // Rejected pairs do not contain measured match data.
    if (!actualAccepted)
    {
        return true;
    }

    // Verify original source-region boundaries.
    const bool regionsCorrect =
        experimentRegionsEqual(
            match.firstRegion, firstRegion) &&
        experimentRegionsEqual(
            match.secondRegion, secondRegion);

    // Verify token counts.
    const bool countsCorrect =
        match.firstTokenCount ==
            firstRegion.endTokenIndex -
                firstRegion.beginTokenIndex &&
        match.secondTokenCount ==
            secondRegion.endTokenIndex -
                secondRegion.beginTokenIndex;

    // Verify all three similarity scores.
    const bool scoresCorrect =
        experimentScoresEqual(
            match.lcsSimilarity, expectedLcs) &&
        experimentScoresEqual(
            match.editSimilarity, expectedEdit) &&
        experimentScoresEqual(
            match.jaccardSimilarity, expectedJaccard);

    if (!regionsCorrect ||
        !countsCorrect ||
        !scoresCorrect)
    {
        std::cerr << caseId
                  << " [" << configurationName << "]"
                  << ": Match evidence mismatch.\n";

        return false;
    }

    return true;
}
