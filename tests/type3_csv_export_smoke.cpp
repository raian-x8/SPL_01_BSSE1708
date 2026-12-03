
#include <iostream>
#include <sstream>
#include <string>

#include "../src/csv_export.hpp"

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

bool contains(
    const std::string &text,
    const std::string &expected)
{
    return text.find(expected) != std::string::npos;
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
    report.aggregate.type3OnlyCandidateCount = 1;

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
            "student03/assignment1.cpp", 10, 24,
            "student11/assignment1.cpp", 12, 26});

    // Synthetic evidence for CSV serialization testing.
    const Type3SimilarityEvidence evidence{
        36, 44, 0.90, 0.818182, 0.674419};

    // Type-3 candidate.
    report.cloneCandidates.push_back(
        CloneSummaryEntry{
            CloneCandidateKind::Type3Only,
            "student03/assignment2.cpp", 5, 25,
            "student08/assignment2.cpp", 7, 29,
            evidence});

    report.studentFindings.push_back(
        StudentStyleFinding{
            "student03", true, true, true, false});

    report.studentFindings.push_back(
        StudentStyleFinding{
            "student15", false, false, false, false});

    // Generate all three reports.
    std::ostringstream overviewOutput;
    std::ostringstream candidateOutput;
    std::ostringstream studentOutput;

    writeAnalysisOverviewCsv(
        overviewOutput, report);

    writeCloneCandidatesCsv(
        candidateOutput, report);

    writeStudentFindingsCsv(
        studentOutput, report);

    const std::string overview =
        overviewOutput.str();

    const std::string candidates =
        candidateOutput.str();

    const std::string students =
        studentOutput.str();

    // Test 1: Aggregate candidate and review counts.
    check(
        "CSV aggregate clone counts",
        contains(overview, "type1_candidate_pairs,1\n") &&
            contains(overview, "type2_only_candidate_pairs,1\n") &&
            contains(overview, "type3_only_candidate_pairs,1\n") &&
            contains(overview, "total_candidate_pairs,3\n") &&
            contains(
                overview,
                "students_requiring_human_review,5\n"),
        allPassed);

    // Test 2: Actual V2 configuration.
    check(
        "CSV Type-3 configuration",
        contains(
            overview,
            "type3_analysis_performed,true\n") &&
            contains(
                overview,
                "type3_normalization,Identifier Placeholder\n") &&
            contains(
                overview,
                "type3_minimum_body_tokens,20\n") &&
            contains(
                overview,
                "type3_k_gram_size,4\n") &&
            contains(
                overview,
                "type3_minimum_lcs_similarity,0.800000\n") &&
            contains(
                overview,
                "type3_minimum_jaccard_similarity,0.550000\n") &&
            contains(
                overview,
                "type3_edit_similarity_role,supporting_evidence_only\n"),
        allPassed);

    // Test 3: Type-3 analysis not performed.
    AnalysisReport inactiveReport;

    std::ostringstream inactiveOutput;

    writeAnalysisOverviewCsv(
        inactiveOutput, inactiveReport);

    check(
        "Unavailable configuration handled",
        contains(
            inactiveOutput.str(),
            "type3_analysis_performed,false\n") &&
            contains(
                inactiveOutput.str(),
                "type3_normalization,\n") &&
            contains(
                inactiveOutput.str(),
                "type3_minimum_lcs_similarity,\n") &&
            contains(
                inactiveOutput.str(),
                "type3_minimum_jaccard_similarity,\n"),
        allPassed);

    // Test 4: Exact Type-3 CSV candidate record.
    check(
        "Type-3 CSV evidence record",
        contains(
            candidates,
            "Type-3-only,student03,assignment2.cpp,"
            "student03/assignment2.cpp,5,25,"
            "student08,assignment2.cpp,"
            "student08/assignment2.cpp,7,29,"
            "36,44,0.900000,0.818182,0.674419\n"),
        allPassed);

    // Test 5: Earlier candidates have five empty fields.
    check(
        "Earlier-type similarity fields empty",
        contains(
            candidates,
            "Type-1,student01,assignment3.cpp,"
            "student01/assignment3.cpp,4,29,"
            "student17,assignment3.cpp,"
            "student17/assignment3.cpp,4,29,,,,,\n") &&
            contains(
                candidates,
                "Type-2-only,student03,assignment1.cpp,"
                "student03/assignment1.cpp,10,24,"
                "student11,assignment1.cpp,"
                "student11/assignment1.cpp,12,26,,,,,\n"),
        allPassed);

    // Test 6: Defensive handling of unavailable evidence.
    // Such a record should not normally be produced by
    // appendCloneSummaryEntry().
    AnalysisReport missingEvidenceReport;

    missingEvidenceReport.cloneCandidates.push_back(
        CloneSummaryEntry{
            CloneCandidateKind::Type3Only,
            "student03/assignment2.cpp", 5, 25,
            "student08/assignment2.cpp", 7, 29});

    std::ostringstream missingEvidenceOutput;

    writeCloneCandidatesCsv(
        missingEvidenceOutput,
        missingEvidenceReport);

    check(
        "Missing candidate evidence handled safely",
        contains(
            missingEvidenceOutput.str(),
            "student08/assignment2.cpp,7,29,,,,,\n"),
        allPassed);

    // Test 7: Combined style and clone review reasons.
    check(
        "Student clone participation and review reasons",
        contains(
            students,
            "student03,true,true,deviation,"
            "true,false,no_deviation,"
            "false,true,true,true,"
            "Historical naming-style deviation; "
            "Type-2-only body-level candidate; "
            "Type-3-only body-level candidate\n"),
        allPassed);

    // Test 8: Student with clone evidence but no
    // historical style finding must still be exported.
    check(
        "Clone-only student included",
        contains(
            students,
            "student08,false,false,not_evaluable,"
            "false,false,not_evaluable,"
            "false,false,true,true,"
            "Type-3-only body-level candidate\n"),
        allPassed);

    // Test 9: Insufficient history does not itself
    // produce a human review indicator.
    check(
        "Non-evaluable student handled correctly",
        contains(
            students,
            "student15,false,false,not_evaluable,"
            "false,false,not_evaluable,"
            "false,false,false,false,\n"),
        allPassed);

    // Test 10: Export actual custom configuration.
    Type3Config alternative;

    alternative.kGramSize = 3;
    alternative.minimumJaccardSimilarity = 0.60;

    AnalysisReport alternateReport;
    alternateReport.type3Config = alternative;

    std::ostringstream alternateOutput;

    writeAnalysisOverviewCsv(
        alternateOutput, alternateReport);

    check(
        "Alternative configuration exported",
        contains(
            alternateOutput.str(),
            "type3_analysis_performed,true\n") &&
            contains(
                alternateOutput.str(),
                "type3_k_gram_size,3\n") &&
            contains(
                alternateOutput.str(),
                "type3_minimum_jaccard_similarity,0.600000\n") &&
            contains(
                alternateOutput.str(),
                "type3_only_candidate_pairs,0\n"),
        allPassed);

    return allPassed ? 0 : 1;
}
