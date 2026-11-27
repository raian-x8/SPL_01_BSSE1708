
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <limits>

#include "../src/clone_summary.hpp"
#include "../src/source_statistics.hpp"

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

    // Synthetic token vectors for testing report storage.
    const std::vector<Token> firstTokens = {
        {TokenType::Punctuation, "{", 4, 1},
        {TokenType::Identifier, "value", 5, 5},
        {TokenType::Punctuation, "}", 9, 1}};

    const std::vector<Token> secondTokens = {
        {TokenType::Punctuation, "{", 12, 1},
        {TokenType::Identifier, "result", 13, 5},
        {TokenType::Operator, "++", 13, 11},
        {TokenType::Punctuation, "}", 18, 1}};

    const CodeRegion firstRegion{0, 3};
    const CodeRegion secondRegion{0, 4};

    const std::string firstPath =
        "student03/assignment3.cpp";

    const std::string secondPath =
        "student19/assignment3.cpp";

    // Fabricated evidence for report-storage testing only.
    // These are not measured Type-3 detection results.
    const Type3SimilarityEvidence evidence{
        3, 4, 0.90, 0.82, 0.67};

    std::vector<CloneSummaryEntry> entries;

    // Test 1: All category labels are correct.
    check(
        "Clone category labels",
        cloneCandidateKindLabel(
            CloneCandidateKind::Type1) == "Type-1" &&
            cloneCandidateKindLabel(
                CloneCandidateKind::Type2Only) == "Type-2-only" &&
            cloneCandidateKindLabel(
                CloneCandidateKind::Type3Only) == "Type-3-only",
        allPassed);

    // Test 2: Store valid Type-3 evidence.
    const bool added = appendCloneSummaryEntry(
        entries,
        CloneCandidateKind::Type3Only,
        firstPath, firstTokens, firstRegion,
        secondPath, secondTokens, secondRegion,
        evidence);

    check(
        "Type-3 summary entry",
        added && entries.size() == 1 &&
            entries[0].kind ==
                CloneCandidateKind::Type3Only &&
            entries[0].type3Evidence.has_value(),
        allPassed);

    // Test 3: Preserve source locations and measurements.
    check(
        "Type-3 evidence preserved",
        added && entries.size() == 1 &&
            entries[0].type3Evidence.has_value() &&
            entries[0].firstPath == firstPath &&
            entries[0].secondPath == secondPath &&
            entries[0].firstStartLine == 4 &&
            entries[0].firstEndLine == 9 &&
            entries[0].secondStartLine == 12 &&
            entries[0].secondEndLine == 18 &&
            entries[0].type3Evidence->firstTokenCount == 3 &&
            entries[0].type3Evidence->secondTokenCount == 4 &&
            entries[0].type3Evidence->lcsSimilarity == 0.90 &&
            entries[0].type3Evidence->editSimilarity == 0.82 &&
            entries[0].type3Evidence->jaccardSimilarity == 0.67,
        allPassed);

    // Test 4: Reverse input order.
    Type3SimilarityEvidence reversedEvidence{
        4, 3, 0.90, 0.82, 0.67};

    const bool reversedAdded = appendCloneSummaryEntry(
        entries,
        CloneCandidateKind::Type3Only,
        secondPath, secondTokens, secondRegion,
        firstPath, firstTokens, firstRegion,
        reversedEvidence);

    check(
        "Canonical paths and token counts",
        reversedAdded && entries.size() == 2 &&
            entries[1].type3Evidence.has_value() &&
            entries[1].firstPath == firstPath &&
            entries[1].secondPath == secondPath &&
            entries[1].firstStartLine == 4 &&
            entries[1].secondStartLine == 12 &&
            entries[1].type3Evidence->firstTokenCount == 3 &&
            entries[1].type3Evidence->secondTokenCount == 4 &&
            entries[1].type3Evidence->lcsSimilarity == 0.90 &&
            entries[1].type3Evidence->editSimilarity == 0.82 &&
            entries[1].type3Evidence->jaccardSimilarity == 0.67,
        allPassed);

    // Test 5: Type-3 evidence is mandatory.
    const bool missingRejected =
        !appendCloneSummaryEntry(
            entries,
            CloneCandidateKind::Type3Only,
            firstPath, firstTokens, firstRegion,
            secondPath, secondTokens, secondRegion);

    check(
        "Missing Type-3 evidence rejected",
        missingRejected,
        allPassed);

    // Test 6: Earlier categories do not accept Type-3 scores.
    const bool earlierEvidenceRejected =
        !appendCloneSummaryEntry(
            entries,
            CloneCandidateKind::Type1,
            firstPath, firstTokens, firstRegion,
            secondPath, secondTokens, secondRegion,
            evidence) &&
        !appendCloneSummaryEntry(
            entries,
            CloneCandidateKind::Type2Only,
            firstPath, firstTokens, firstRegion,
            secondPath, secondTokens, secondRegion,
            evidence);

    check(
        "Unexpected earlier-type evidence rejected",
        earlierEvidenceRejected,
        allPassed);

    // Test 7: Incorrect token count.
    Type3SimilarityEvidence incorrectCount = evidence;

    incorrectCount.firstTokenCount = 999;

    check(
        "Incorrect token counts rejected",
        !appendCloneSummaryEntry(
            entries,
            CloneCandidateKind::Type3Only,
            firstPath, firstTokens, firstRegion,
            secondPath, secondTokens, secondRegion,
            incorrectCount),
        allPassed);

    // Test 8: Invalid similarity ranges.
    Type3SimilarityEvidence invalidScore = evidence;

    invalidScore.lcsSimilarity = 1.1;

    const bool aboveRangeRejected =
        !appendCloneSummaryEntry(
            entries,
            CloneCandidateKind::Type3Only,
            firstPath, firstTokens, firstRegion,
            secondPath, secondTokens, secondRegion,
            invalidScore);

    invalidScore = evidence;
    invalidScore.jaccardSimilarity = -0.1;

    const bool belowRangeRejected =
        !appendCloneSummaryEntry(
            entries,
            CloneCandidateKind::Type3Only,
            firstPath, firstTokens, firstRegion,
            secondPath, secondTokens, secondRegion,
            invalidScore);

    check(
        "Out-of-range similarity rejected",
        aboveRangeRejected && belowRangeRejected,
        allPassed);

    // Test 9: Nonfinite similarity.
    invalidScore = evidence;

    invalidScore.editSimilarity =
        std::numeric_limits<double>::quiet_NaN();

    const bool nanRejected =
        !appendCloneSummaryEntry(
            entries,
            CloneCandidateKind::Type3Only,
            firstPath, firstTokens, firstRegion,
            secondPath, secondTokens, secondRegion,
            invalidScore);

    invalidScore.editSimilarity =
        std::numeric_limits<double>::infinity();

    const bool infinityRejected =
        !appendCloneSummaryEntry(
            entries,
            CloneCandidateKind::Type3Only,
            firstPath, firstTokens, firstRegion,
            secondPath, secondTokens, secondRegion,
            invalidScore);

    check(
        "Nonfinite similarity rejected",
        nanRejected && infinityRejected,
        allPassed);

    // Test 10: Invalid region.
    check(
        "Invalid Type-3 region rejected",
        !appendCloneSummaryEntry(
            entries,
            CloneCandidateKind::Type3Only,
            firstPath, firstTokens, CodeRegion{0, 99},
            secondPath, secondTokens, secondRegion,
            evidence),
        allPassed);

    // Test 11: Unknown clone category.
    check(
        "Unknown clone category rejected",
        !appendCloneSummaryEntry(
            entries,
            static_cast<CloneCandidateKind>(999),
            firstPath, firstTokens, firstRegion,
            secondPath, secondTokens, secondRegion),
        allPassed);

    // Test 12: Rejected entries must not be appended.
    check(
        "Rejected entries leave collection unchanged",
        entries.size() == 2,
        allPassed);

    // Test 13: Preserve earlier-type API compatibility.
    std::vector<CloneSummaryEntry> earlierEntries;

    const bool type1Added = appendCloneSummaryEntry(
        earlierEntries,
        CloneCandidateKind::Type1,
        firstPath, firstTokens, firstRegion,
        secondPath, secondTokens, secondRegion);

    const bool type2Added = appendCloneSummaryEntry(
        earlierEntries,
        CloneCandidateKind::Type2Only,
        firstPath, firstTokens, firstRegion,
        secondPath, secondTokens, secondRegion);

    check(
        "Earlier categories remain compatible",
        type1Added && type2Added &&
            earlierEntries.size() == 2 &&
            !earlierEntries[0].type3Evidence.has_value() &&
            !earlierEntries[1].type3Evidence.has_value(),
        allPassed);

    // Test 14: Existing aggregate initialization.
    const CloneSummaryEntry legacyEntry{
        CloneCandidateKind::Type1,
        firstPath, 4, 9,
        secondPath, 12, 18};

    check(
        "Legacy aggregate initialization preserved",
        !legacyEntry.type3Evidence.has_value(),
        allPassed);

    // Test 15: Type-3 console details.
    std::ostringstream output;

    printCloneSummaryDetails(output, entries);

    const std::string report = output.str();

    check(
        "Type-3 console evidence displayed",
        report.find("Type-3-only candidate pairs:") !=
                std::string::npos &&
            report.find("Body tokens: 3 vs 4") !=
                std::string::npos &&
            report.find("LCS similarity: 90.00%") !=
                std::string::npos &&
            report.find("Edit similarity: 82.00%") !=
                std::string::npos &&
            report.find("K-gram Jaccard similarity: 67.00%") !=
                std::string::npos,
        allPassed);

    // Test 16: Do not display unmeasured earlier scores.
    std::ostringstream earlierOutput;

    printCloneSummaryDetails(
        earlierOutput, earlierEntries);

    check(
        "Earlier-type scores not fabricated",
        earlierOutput.str().find("LCS similarity:") ==
                std::string::npos &&
            earlierOutput.str().find("Edit similarity:") ==
                std::string::npos &&
            earlierOutput.str().find("K-gram Jaccard similarity:") ==
                std::string::npos,
        allPassed);

    // Test 17: New aggregate counter defaults to zero.
    AggregateStatistics aggregate;

    check(
        "Type-3 aggregate counter initialized",
        aggregate.type1CandidateCount == 0 &&
            aggregate.type2OnlyCandidateCount == 0 &&
            aggregate.type3OnlyCandidateCount == 0,
        allPassed);

    return allPassed ? 0 : 1;
}
