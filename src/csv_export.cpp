#include "csv_export.hpp"

#include <filesystem>
#include <iomanip>
#include <sstream>
#include <locale>
#include <set>

namespace
{
    // Format similarity measurements consistently for CSV.
    std::string formatCsvScore(double value)
    {
        std::ostringstream output;

        output.imbue(std::locale::classic());

        output << std::fixed
               << std::setprecision(6)
               << value;

        return output.str();
    }
}

std::string escapeCsvField(const std::string &field)
{
    bool needsQuotes = false;

    for (char ch : field)
    {
        if (ch == ',' || ch == '"' ||
            ch == '\n' || ch == '\r')
        {
            needsQuotes = true;
            break;
        }
    }

    if (!needsQuotes)
    {
        return field;
    }

    std::string result;

    result.push_back('"');

    for (char ch : field)
    {
        if (ch == '"')
        {
            result.push_back('"');
        }

        result.push_back(ch);
    }

    result.push_back('"');

    return result;
}

void writeAnalysisOverviewCsv(
    std::ostream &output,
    const AnalysisReport &report)
{
    output << "metric,value\n";

    output << "student_folders,"
           << report.studentFolderCount << '\n';

    output << "source_files,"
           << report.aggregate.fileCount << '\n';

    output << "compared_file_pairs,"
           << report.comparedFilePairs << '\n';

    output << "total_source_lines,"
           << report.aggregate.totalLines << '\n';

    output << "blank_source_lines,"
           << report.aggregate.blankLines << '\n';

    output << "total_tokens,"
           << report.aggregate.totalTokens << '\n';

    output << "recognized_function_bodies,"
           << report.aggregate.totalRecognizedFunctionBodies << '\n';

    output << "type1_candidate_pairs,"
           << report.aggregate.type1CandidateCount << '\n';

    output << "type2_only_candidate_pairs,"
           << report.aggregate.type2OnlyCandidateCount << '\n';

    output << "type3_only_candidate_pairs,"
           << report.aggregate.type3OnlyCandidateCount
           << '\n';

    output << "total_candidate_pairs,"
           << report.aggregate.type1CandidateCount +
                  report.aggregate.type2OnlyCandidateCount +
                  report.aggregate.type3OnlyCandidateCount
           << '\n';

    const HumanReviewIndicators indicators =
        collectHumanReviewIndicators(report);

    output << "students_requiring_human_review,"
           << indicators.size()
           << '\n';

    // Distinguish analysis not performed from zero candidates.
    output << "type3_analysis_performed,"
           << (report.type3Config.has_value()
                   ? "true"
                   : "false")
           << '\n';

    if (report.type3Config.has_value())
    {
        const Type3Config &config =
            *report.type3Config;

        output << "type3_normalization,"
               << escapeCsvField(
                      type3NormalizationLabel(
                          config.normalizationMode))
               << '\n';

        output << "type3_minimum_body_tokens,"
               << config.minimumBodyTokens
               << '\n';

        output << "type3_k_gram_size,"
               << config.kGramSize
               << '\n';

        output << "type3_minimum_lcs_similarity,"
               << formatCsvScore(
                      config.minimumLcsSimilarity)
               << '\n';

        output << "type3_minimum_jaccard_similarity,"
               << formatCsvScore(
                      config.minimumJaccardSimilarity)
               << '\n';

        output << "type3_edit_similarity_role,"
               << "supporting_evidence_only\n";
    }
    else
    {
        // Configuration unavailable because Type-3
        // analysis has not been performed.
        output << "type3_normalization,\n";
        output << "type3_minimum_body_tokens,\n";
        output << "type3_k_gram_size,\n";
        output << "type3_minimum_lcs_similarity,\n";
        output << "type3_minimum_jaccard_similarity,\n";
        output << "type3_edit_similarity_role,\n";
    }
}

namespace
{
    std::string studentFromRelativePath(
        const std::string &relativePath)
    {
        const std::filesystem::path path(relativePath);

        if (!path.has_parent_path())
        {
            return "";
        }

        return path.begin()->string();
    }

    std::string assignmentFromRelativePath(
        const std::string &relativePath)
    {
        const std::filesystem::path path(relativePath);

        return path.filename().string();
    }
}

void writeCloneCandidatesCsv(
    std::ostream &output,
    const AnalysisReport &report)
{
    output
        << "type,student_a,assignment_a,path_a,start_line_a,end_line_a,"
        << "student_b,assignment_b,path_b,start_line_b,end_line_b,"
        << "token_count_a,token_count_b,"
        << "lcs_similarity,edit_similarity,jaccard_similarity\n";

    for (const CloneSummaryEntry &candidate : report.cloneCandidates)
    {
        const std::string type =
            cloneCandidateKindLabel(candidate.kind);

        output << escapeCsvField(type) << ',';

        output << escapeCsvField(
                      studentFromRelativePath(candidate.firstPath))
               << ',';

        output << escapeCsvField(
                      assignmentFromRelativePath(candidate.firstPath))
               << ',';

        output << escapeCsvField(candidate.firstPath) << ',';

        output << candidate.firstStartLine << ',';
        output << candidate.firstEndLine << ',';

        output << escapeCsvField(
                      studentFromRelativePath(candidate.secondPath))
               << ',';

        output << escapeCsvField(
                      assignmentFromRelativePath(candidate.secondPath))
               << ',';

        output << escapeCsvField(candidate.secondPath) << ',';

        output << candidate.secondStartLine << ',';
        output << candidate.secondEndLine;

        if (candidate.kind == CloneCandidateKind::Type3Only &&
            candidate.type3Evidence.has_value())
        {
            const Type3SimilarityEvidence &evidence =
                *candidate.type3Evidence;

            output << ',' << evidence.firstTokenCount;
            output << ',' << evidence.secondTokenCount;

            output << ','
                   << formatCsvScore(evidence.lcsSimilarity);

            output << ','
                   << formatCsvScore(evidence.editSimilarity);

            output << ','
                   << formatCsvScore(evidence.jaccardSimilarity);
        }
        else
        {
            // Five empty fields for unavailable measurements.
            output << ",,,,,";
        }

        output << '\n';
    }
}

void writeStudentFindingsCsv(
    std::ostream &output,
    const AnalysisReport &report)
{
    output
        << "student_id,naming_evaluated,naming_deviation,naming_status,"
        << "commenting_evaluated,commenting_deviation,commenting_status,"
        << "type1_involved,type2_only_involved,type3_only_involved,"
        << "human_review_required,review_reasons\n";

    // Reuse the shared human-review collection.
    const HumanReviewIndicators indicators =
        collectHumanReviewIndicators(report);

    // Preserve all existing historical style findings.
    std::vector<StudentStyleFinding> findings =
        report.studentFindings;

    std::set<std::string> knownStudents;

    for (const StudentStyleFinding &finding : findings)
    {
        knownStudents.insert(finding.studentId);
    }

    // Include review students even when historical
    // style findings are unavailable.
    for (const auto &student : indicators)
    {
        if (knownStudents.insert(student.first).second)
        {
            findings.push_back(
                StudentStyleFinding{
                    student.first,
                    false,
                    false,
                    false,
                    false});
        }
    }

    const std::set<std::string> emptyReasons;

    for (const StudentStyleFinding &finding : findings)
    {
        std::string namingStatus = "not_evaluable";

        if (finding.namingEvaluated)
        {
            namingStatus =
                finding.namingDeviation
                    ? "deviation"
                    : "no_deviation";
        }

        std::string commentingStatus = "not_evaluable";

        if (finding.commentingEvaluated)
        {
            commentingStatus =
                finding.commentingDeviation
                    ? "deviation"
                    : "no_deviation";
        }

        // Find all distinct review reasons for this student.
        const auto review =
            indicators.find(finding.studentId);

        const std::set<std::string> &reasons =
            review == indicators.end()
                ? emptyReasons
                : review->second;

        const bool type1Involved =
            reasons.count(
                "Type-1 body-level candidate") != 0;

        const bool type2Involved =
            reasons.count(
                "Type-2-only body-level candidate") != 0;

        const bool type3Involved =
            reasons.count(
                "Type-3-only body-level candidate") != 0;

        const bool reviewRequired =
            !reasons.empty();

        // Combine the distinct reasons into one CSV field.
        std::string joinedReasons;

        for (const std::string &reason : reasons)
        {
            if (!joinedReasons.empty())
            {
                joinedReasons += "; ";
            }

            joinedReasons += reason;
        }

        // Preserve the original seven fields.
        output << escapeCsvField(finding.studentId)
               << ',';

        output << (finding.namingEvaluated
                       ? "true"
                       : "false")
               << ',';

        output << (finding.namingDeviation
                       ? "true"
                       : "false")
               << ',';

        output << namingStatus << ',';

        output << (finding.commentingEvaluated
                       ? "true"
                       : "false")
               << ',';

        output << (finding.commentingDeviation
                       ? "true"
                       : "false")
               << ',';

        output << commentingStatus << ',';

        // Append clone participation and review information.
        output << (type1Involved ? "true" : "false")
               << ',';

        output << (type2Involved ? "true" : "false")
               << ',';

        output << (type3Involved ? "true" : "false")
               << ',';

        output << (reviewRequired ? "true" : "false")
               << ',';

        output << escapeCsvField(joinedReasons)
               << '\n';
    }
}
