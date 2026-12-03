
#include <iostream>
#include <sstream>
#include <string>

#include "../src/analysis_report.hpp"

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

    AnalysisReport report;

    report.studentFolderCount = 22;
    report.comparedFilePairs = 2145;

    report.aggregate.fileCount = 66;

    report.aggregate.type1CandidateCount = 1;
    report.aggregate.type2OnlyCandidateCount = 1;
    report.aggregate.type3OnlyCandidateCount = 2;

    // Simulate an analysis performed with V2.
    report.type3Config = Type3Config{};

    // Type-1 candidate.
    report.cloneCandidates.push_back(
        CloneSummaryEntry{
            CloneCandidateKind::Type1,
            "student01/assignment3.cpp", 4, 29,
            "student17/assignment3.cpp", 4, 29});

    // Type-2 candidate.
    report.cloneCandidates.push_back(
        CloneSummaryEntry{
            CloneCandidateKind::Type2Only,
            "student05/assignment3.cpp", 34, 64,
            "student11/assignment3.cpp", 32, 62});

    // Synthetic evidence for reporting tests only.
    const Type3SimilarityEvidence evidence{
        36, 44, 0.90, 0.818182, 0.674419};

    // First Type-3 candidate.
    report.cloneCandidates.push_back(
        CloneSummaryEntry{
            CloneCandidateKind::Type3Only,
            "student03/assignment2.cpp", 5, 25,
            "student08/assignment2.cpp", 7, 29,
            evidence});

    // Second Type-3 candidate.
    // Student03 participates in both pairs.
    report.cloneCandidates.push_back(
        CloneSummaryEntry{
            CloneCandidateKind::Type3Only,
            "student03/assignment2.cpp", 5, 25,
            "student19/assignment2.cpp", 9, 31,
            evidence});

    // Existing stylometric findings.
    report.studentFindings.push_back(
        StudentStyleFinding{
            "student03", true, true, true, false});

    report.studentFindings.push_back(
        StudentStyleFinding{
            "student05", true, false, true, true});

    // Student with insufficient historical evidence.
    report.studentFindings.push_back(
        StudentStyleFinding{
            "student15", false, false, false, false});

    std::ostringstream output;

    printCombinedAnalysisReport(output, report);

    const std::string text = output.str();

    // Test 1: All clone counts and aggregate total.
    check(
        "Combined clone candidate counts",
        text.find("Type-1 body-level candidates: 1\n") != std::string::npos &&
            text.find("Type-2-only body candidates: 1\n") != std::string::npos &&
            text.find("Type-3-only body candidates: 2\n") != std::string::npos &&
            text.find("Total body-level candidates: 4\n") != std::string::npos,
        allPassed);

    // Test 2: Correct category-specific participation.
    check(
        "Distinct students by clone category",
        text.find(
            "Students involved in Type-1 candidates: "
            "student01, student17\n") != std::string::npos &&
            text.find(
                "Students involved in Type-2-only candidates: "
                "student05, student11\n") != std::string::npos &&
            text.find(
                "Students involved in Type-3-only candidates: "
                "student03, student08, student19\n") != std::string::npos,
        allPassed);

    // Test 3: Default V2 configuration displayed.
    check(
        "V2 configuration displayed",
        text.find("Normalization: Identifier Placeholder") != std::string::npos &&
            text.find("Minimum body tokens: 20\n") != std::string::npos &&
            text.find("K-gram size: 4\n") != std::string::npos &&
            text.find("LCS threshold: 80%\n") != std::string::npos &&
            text.find("Jaccard threshold: 55%\n") != std::string::npos &&
            text.find("Acceptance rule: LCS AND Jaccard") != std::string::npos &&
            text.find("Edit similarity: Supporting evidence only") != std::string::npos,
        allPassed);

    // Test 4: Detailed Type-3 evidence included.
    check(
        "Type-3 similarity evidence displayed",
        text.find("Type-3-only candidate pairs:") != std::string::npos &&
            text.find("Body tokens: 36 vs 44") != std::string::npos &&
            text.find("LCS similarity: 90.00%") != std::string::npos &&
            text.find("Edit similarity: 81.82%") != std::string::npos &&
            text.find("K-gram Jaccard similarity: 67.44%") != std::string::npos,
        allPassed);

    const HumanReviewIndicators indicators =
        collectHumanReviewIndicators(report);

    // Test 5: Correct Type-3 review reasons.
    check(
        "Type-3 review reasons",
        indicators.count("student03") == 1 &&
            indicators.count("student08") == 1 &&
            indicators.count("student19") == 1 &&
            indicators.at("student03").count("Type-3-only body-level candidate") == 1 &&
            indicators.at("student08").count("Type-3-only body-level candidate") == 1 &&
            indicators.at("student19").count("Type-3-only body-level candidate") == 1,
        allPassed);

    // Test 6: Type-3 candidates must not be
    // incorrectly reported as Type-2.
    check(
        "Type-3 not misclassified as Type-2",
        indicators.count("student03") == 1 &&
            indicators.count("student08") == 1 &&
            indicators.count("student19") == 1 &&
            indicators.at("student03").count("Type-2-only body-level candidate") == 0 &&
            indicators.at("student08").count("Type-2-only body-level candidate") == 0 &&
            indicators.at("student19").count("Type-2-only body-level candidate") == 0,
        allPassed);

    // Test 7: Earlier clone reasons preserved.
    check(
        "Earlier clone review reasons preserved",
        indicators.count("student01") == 1 &&
            indicators.count("student05") == 1 &&
            indicators.at("student01").count("Type-1 body-level candidate") == 1 &&
            indicators.at("student05").count("Type-2-only body-level candidate") == 1,
        allPassed);

    // Test 8: Multiple candidates must not
    // create duplicate review reasons.
    check(
        "Distinct review students and reasons",
        indicators.size() == 7 &&
            indicators.count("student03") == 1 &&
            indicators.at("student03").size() == 2 &&
            indicators.count("student08") == 1 &&
            indicators.at("student08").size() == 1 &&
            text.find(
                "Students with at least one reported indicator: 7\n") != std::string::npos,
        allPassed);

    // Test 9: Historical style evidence preserved.
    check(
        "Historical stylometric findings preserved",
        indicators.count("student03") == 1 &&
            indicators.count("student05") == 1 &&
            indicators.at("student03").count("Historical naming-style deviation") == 1 &&
            indicators.at("student05").count("Historical commenting-style deviation") == 1 &&
            indicators.count("student15") == 0 &&
            text.find("Naming-style deviations: 1\n") != std::string::npos &&
            text.find("Commenting-style deviations: 1\n") != std::string::npos &&
            text.find("Naming histories not evaluable: student15") != std::string::npos,
        allPassed);

    // Test 10: Custom V1 configuration displayed
    // rather than hardcoded default thresholds.
    AnalysisReport alternateReport;

    Type3Config alternative;

    alternative.kGramSize = 3;
    alternative.minimumJaccardSimilarity = 0.60;

    alternateReport.type3Config = alternative;

    std::ostringstream alternateOutput;

    printCombinedAnalysisReport(
        alternateOutput, alternateReport);

    const std::string alternateText =
        alternateOutput.str();

    check(
        "Alternative configuration displayed",
        alternateText.find("K-gram size: 3\n") != std::string::npos &&
            alternateText.find("Jaccard threshold: 60%\n") != std::string::npos &&
            alternateText.find("Type-3-only body candidates: 0\n") != std::string::npos &&
            alternateText.find("Type-3 analysis not performed.") == std::string::npos,
        allPassed);

    // Test 11: Distinguish an analysis not performed
    // from an analysis producing zero candidates.
    AnalysisReport emptyReport;

    std::ostringstream emptyOutput;

    printCombinedAnalysisReport(
        emptyOutput, emptyReport);

    check(
        "Missing configuration handled",
        !emptyReport.type3Config.has_value() &&
            emptyOutput.str().find(
                "Type-3 analysis not performed.") != std::string::npos &&
            collectHumanReviewIndicators(emptyReport).empty(),
        allPassed);

    // Test 12: Supported normalization labels.
    check(
        "Normalization mode labels",
        type3NormalizationLabel(
            NormalizationMode::Raw) == "Raw" &&
            type3NormalizationLabel(
                NormalizationMode::IdentifierPlaceholder) == "Identifier Placeholder" &&
            type3NormalizationLabel(
                NormalizationMode::CanonicalIdentifier) == "Canonical Identifier",
        allPassed);

    // Test 13: Preserve instructor-assist warning.
    check(
        "Human review disclaimer preserved",
        text.find("not proof of plagiarism") != std::string::npos,
        allPassed);

    return allPassed ? 0 : 1;
}
