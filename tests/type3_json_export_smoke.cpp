
#include <iostream>
#include <sstream>
#include <string>
#include <limits>

#include "../src/json_export.hpp"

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

// Construct synthetic reporting data.
// No clone detection is performed here.
AnalysisReport buildTestReport()
{
    AnalysisReport report;

    report.studentFolderCount = 6;
    report.comparedFilePairs = 15;

    report.aggregate.fileCount = 6;

    report.aggregate.type1CandidateCount = 1;
    report.aggregate.type2OnlyCandidateCount = 1;
    report.aggregate.type3OnlyCandidateCount = 1;

    // Production V2 configuration.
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

    // Synthetic similarity evidence.
    const Type3SimilarityEvidence evidence{
        36, 44, 0.90, 0.818182, 0.674419};

    // Type-3 candidate.
    report.cloneCandidates.push_back(
        CloneSummaryEntry{
            CloneCandidateKind::Type3Only,
            "student03/assignment2.cpp", 5, 25,
            "student08/assignment2.cpp", 7, 29,
            evidence});

    // Naming deviation for student03.
    report.studentFindings.push_back(
        StudentStyleFinding{
            "student03", true, true, true, false});

    // Insufficient historical information.
    report.studentFindings.push_back(
        StudentStyleFinding{
            "student15", false, false, false, false});

    return report;
}

int main(int argc, char *argv[])
{
    const AnalysisReport report =
        buildTestReport();

    // Optional modes for external JSON parser validation.
    if (argc == 2)
    {
        const std::string argument = argv[1];

        if (argument == "--json")
        {
            writeAnalysisReportJson(
                std::cout, report);

            return std::cout ? 0 : 1;
        }

        if (argument == "--empty")
        {
            writeAnalysisReportJson(
                std::cout, AnalysisReport{});

            return std::cout ? 0 : 1;
        }

        if (argument == "--alternate")
        {
            AnalysisReport alternateReport;

            Type3Config alternative;

            alternative.kGramSize = 3;
            alternative.minimumJaccardSimilarity = 0.60;

            alternateReport.type3Config =
                alternative;

            writeAnalysisReportJson(
                std::cout, alternateReport);

            return std::cout ? 0 : 1;
        }
    }

    if (argc != 1)
    {
        std::cerr << "Unknown test argument.\n";
        return 1;
    }

    bool allPassed = true;

    std::ostringstream summaryOutput;
    std::ostringstream candidateOutput;
    std::ostringstream studentOutput;
    std::ostringstream reviewOutput;
    std::ostringstream completeOutput;

    writeJsonSummary(
        summaryOutput, report);

    writeJsonCloneCandidates(
        candidateOutput, report);

    writeJsonStudentFindings(
        studentOutput, report);

    writeJsonHumanReviewIndicators(
        reviewOutput, report);

    writeAnalysisReportJson(
        completeOutput, report);

    const std::string summary =
        summaryOutput.str();

    const std::string candidates =
        candidateOutput.str();

    const std::string students =
        studentOutput.str();

    const std::string review =
        reviewOutput.str();

    const std::string complete =
        completeOutput.str();

    // Test 1: Correct aggregate counts.
    check(
        "JSON aggregate clone counts",
        contains(
            summary,
            "\"type1_candidate_pairs\": 1,") &&
            contains(
                summary,
                "\"type2_only_candidate_pairs\": 1,") &&
            contains(
                summary,
                "\"type3_only_candidate_pairs\": 1,") &&
            contains(
                summary,
                "\"total_candidate_pairs\": 3,") &&
            contains(
                summary,
                "\"students_requiring_human_review\": 5"),
        allPassed);

    // Test 2: Actual V2 configuration.
    check(
        "JSON Type-3 configuration",
        contains(
            summary,
            "\"type3_analysis_performed\": true") &&
            contains(
                summary,
                "\"normalization\": "
                "\"Identifier Placeholder\"") &&
            contains(
                summary,
                "\"minimum_body_tokens\": 20") &&
            contains(
                summary,
                "\"k_gram_size\": 4") &&
            contains(
                summary,
                "\"minimum_lcs_similarity\": 0.800000") &&
            contains(
                summary,
                "\"minimum_jaccard_similarity\": 0.550000") &&
            contains(
                summary,
                "\"acceptance_rule\": \"lcs_and_jaccard\"") &&
            contains(
                summary,
                "\"edit_similarity_role\": "
                "\"supporting_evidence_only\""),
        allPassed);

    // Test 3: Preserve all clone category labels.
    check(
        "JSON clone category labels",
        contains(
            candidates,
            "\"type\": \"Type-1\"") &&
            contains(
                candidates,
                "\"type\": \"Type-2-only\"") &&
            contains(
                candidates,
                "\"type\": \"Type-3-only\""),
        allPassed);

    // Test 4: Type-3 similarity evidence.
    check(
        "JSON Type-3 similarity evidence",
        contains(
            candidates,
            "\"similarity_evidence\": {") &&
            contains(
                candidates,
                "\"token_count_a\": 36") &&
            contains(
                candidates,
                "\"token_count_b\": 44") &&
            contains(
                candidates,
                "\"lcs_similarity\": 0.900000") &&
            contains(
                candidates,
                "\"edit_similarity\": 0.818182") &&
            contains(
                candidates,
                "\"jaccard_similarity\": 0.674419"),
        allPassed);

    // Test 5: Earlier candidates must contain null
    // instead of fabricated Type-3 measurements.
    const std::string nullEvidence =
        "\"similarity_evidence\": null";

    const std::size_t firstNull =
        candidates.find(nullEvidence);

    const std::size_t secondNull =
        firstNull == std::string::npos
            ? std::string::npos
            : candidates.find(
                  nullEvidence,
                  firstNull + nullEvidence.size());

    check(
        "Earlier-type evidence represented as null",
        firstNull != std::string::npos &&
            secondNull != std::string::npos &&
            candidates.find(
                nullEvidence,
                secondNull + nullEvidence.size()) == std::string::npos,
        allPassed);

    // Test 6: Source paths and line ranges.
    check(
        "Type-3 source locations preserved",
        contains(
            candidates,
            "\"path\": \"student03/assignment2.cpp\"") &&
            contains(
                candidates,
                "\"path\": \"student08/assignment2.cpp\"") &&
            contains(
                candidates,
                "\"start_line\": 5") &&
            contains(
                candidates,
                "\"end_line\": 29"),
        allPassed);

    // Test 7: Combined student-level evidence.
    check(
        "JSON student clone involvement",
        contains(
            students,
            "\"clone_involvement\": {\n"
            "      \"type1_involved\": false,\n"
            "      \"type2_only_involved\": true,\n"
            "      \"type3_only_involved\": true\n"
            "    },\n"
            "    \"human_review_required\": true,\n"
            "    \"review_reasons\": "
            "[\"Historical naming-style deviation\", "
            "\"Type-2-only body-level candidate\", "
            "\"Type-3-only body-level candidate\"]"),
        allPassed);

    // Test 8: Students without historical findings
    // must still be present if clone evidence exists.
    check(
        "Clone-only student included in JSON",
        contains(
            students,
            "\"student_id\": \"student08\"") &&
            contains(
                students,
                "\"review_reasons\": "
                "[\"Type-3-only body-level candidate\"]"),
        allPassed);

    // Test 9: Non-evaluable histories do not
    // automatically create review reasons.
    check(
        "Non-evaluable JSON student handled",
        contains(
            students,
            "\"student_id\": \"student15\"") &&
            contains(
                students,
                "\"status\": \"not_evaluable\"") &&
            contains(
                students,
                "\"human_review_required\": false,\n"
                "    \"review_reasons\": []"),
        allPassed);

    // Test 10: Shared human-review collection.
    check(
        "JSON human review indicators",
        contains(
            review,
            "\"student_count\": 5") &&
            contains(
                review,
                "\"student_id\": \"student03\"") &&
            contains(
                review,
                "\"Type-3-only body-level candidate\"") &&
            !contains(
                review,
                "\"student_id\": \"student15\""),
        allPassed);

    // Test 11: Missing configuration and empty arrays.
    const AnalysisReport emptyReport;

    std::ostringstream emptyOutput;

    writeAnalysisReportJson(
        emptyOutput, emptyReport);

    const std::string empty =
        emptyOutput.str();

    check(
        "Empty JSON report and configuration",
        contains(
            empty,
            "\"type3_analysis_performed\": false") &&
            contains(
                empty,
                "\"type3_configuration\": null") &&
            contains(
                empty,
                "\"clone_candidates\": []") &&
            contains(
                empty,
                "\"student_findings\": []") &&
            contains(
                empty,
                "\"student_count\": 0"),
        allPassed);

    // Test 12: Actual alternative configuration.
    AnalysisReport alternateReport;

    Type3Config alternative;

    alternative.kGramSize = 3;
    alternative.minimumJaccardSimilarity = 0.60;

    alternateReport.type3Config =
        alternative;

    std::ostringstream alternateOutput;

    writeJsonSummary(
        alternateOutput, alternateReport);

    check(
        "Alternative JSON configuration",
        contains(
            alternateOutput.str(),
            "\"type3_analysis_performed\": true") &&
            contains(
                alternateOutput.str(),
                "\"k_gram_size\": 3") &&
            contains(
                alternateOutput.str(),
                "\"minimum_jaccard_similarity\": 0.600000") &&
            contains(
                alternateOutput.str(),
                "\"type3_only_candidate_pairs\": 0"),
        allPassed);

    // Test 13: Defensive missing-evidence handling.
    AnalysisReport missingEvidenceReport;

    missingEvidenceReport.cloneCandidates.push_back(
        CloneSummaryEntry{
            CloneCandidateKind::Type3Only,
            "student03/assignment2.cpp", 5, 25,
            "student08/assignment2.cpp", 7, 29});

    std::ostringstream missingEvidenceOutput;

    writeJsonCloneCandidates(
        missingEvidenceOutput,
        missingEvidenceReport);

    check(
        "Missing Type-3 evidence represented as null",
        contains(
            missingEvidenceOutput.str(),
            "\"type\": \"Type-3-only\"") &&
            contains(
                missingEvidenceOutput.str(),
                "\"similarity_evidence\": null"),
        allPassed);

    // Test 14: Nonfinite numerical values must
    // not produce invalid JSON numeric literals.
    AnalysisReport invalidScoreReport = report;

    invalidScoreReport.cloneCandidates[2]
        .type3Evidence->lcsSimilarity =
        std::numeric_limits<double>::quiet_NaN();

    invalidScoreReport.cloneCandidates[2]
        .type3Evidence->editSimilarity =
        std::numeric_limits<double>::infinity();

    std::ostringstream invalidScoreOutput;

    writeJsonCloneCandidates(
        invalidScoreOutput,
        invalidScoreReport);

    check(
        "Nonfinite JSON scores handled safely",
        contains(
            invalidScoreOutput.str(),
            "\"lcs_similarity\": null") &&
            contains(
                invalidScoreOutput.str(),
                "\"edit_similarity\": null"),
        allPassed);

    // Test 15: Report version and final disclaimer.
    check(
        "JSON format version and disclaimer",
        contains(
            complete,
            "\"format_version\": 2") &&
            contains(
                complete,
                "\"interpretation_warning\": "
                "\"Human review required; "
                "similarity is not proof of plagiarism.\""),
        allPassed);

    return allPassed ? 0 : 1;
}
