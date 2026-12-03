#include "json_export.hpp"

#include <filesystem>
#include <iomanip>
#include <sstream>
#include <locale>
#include <cmath>
#include <set>
#include <vector>

namespace
{
    // Format a valid similarity ratio as a JSON number.
    std::string formatJsonScore(double value)
    {
        if (!std::isfinite(value) ||
            value < 0.0 ||
            value > 1.0)
        {
            return "null";
        }

        std::ostringstream output;

        output.imbue(std::locale::classic());

        output << std::fixed
               << std::setprecision(6)
               << value;

        return output.str();
    }
}

void writeJsonString(
    std::ostream &output,
    const std::string &value)
{
    constexpr char hex[] = "0123456789ABCDEF";

    output << '"';

    for (unsigned char ch : value)
    {
        switch (ch)
        {
        case '"':
            output << "\\\"";
            break;

        case '\\':
            output << "\\\\";
            break;

        case '\b':
            output << "\\b";
            break;

        case '\f':
            output << "\\f";
            break;

        case '\n':
            output << "\\n";
            break;

        case '\r':
            output << "\\r";
            break;

        case '\t':
            output << "\\t";
            break;

        default:
            if (ch < 0x20)
            {
                output << "\\u00"
                       << hex[(ch >> 4) & 0x0F]
                       << hex[ch & 0x0F];
            }
            else
            {
                output << static_cast<char>(ch);
            }
            break;
        }
    }

    output << '"';
}

void writeJsonSummary(
    std::ostream &output,
    const AnalysisReport &report)
{
    output << "{\n";

    output << "  \"dataset_overview\": {\n";

    output << "    \"student_folders\": "
           << report.studentFolderCount << ",\n";

    output << "    \"source_files\": "
           << report.aggregate.fileCount << ",\n";

    output << "    \"compared_file_pairs\": "
           << report.comparedFilePairs << '\n';

    output << "  },\n";

    output << "  \"source_statistics\": {\n";

    output << "    \"total_source_lines\": "
           << report.aggregate.totalLines << ",\n";

    output << "    \"blank_source_lines\": "
           << report.aggregate.blankLines << ",\n";

    output << "    \"total_tokens\": "
           << report.aggregate.totalTokens << ",\n";

    output << "    \"recognized_function_bodies\": "
           << report.aggregate.totalRecognizedFunctionBodies << '\n';

    output << "  },\n";

    output << "  \"clone_detection\": {\n";

    output << "    \"type1_candidate_pairs\": "
           << report.aggregate.type1CandidateCount << ",\n";

    output << "    \"type2_only_candidate_pairs\": "
           << report.aggregate.type2OnlyCandidateCount << ",\n";

    output << "    \"type3_only_candidate_pairs\": "
           << report.aggregate.type3OnlyCandidateCount
           << ",\n";

    output << "    \"total_candidate_pairs\": "
           << (report.aggregate.type1CandidateCount +
               report.aggregate.type2OnlyCandidateCount +
               report.aggregate.type3OnlyCandidateCount)
           << ",\n";

    output << "    \"type3_analysis_performed\": "
           << (report.type3Config.has_value()
                   ? "true"
                   : "false")
           << ",\n";

    output << "    \"type3_configuration\": ";

    if (report.type3Config.has_value())
    {
        const Type3Config &config =
            *report.type3Config;

        output << "{\n";

        output << "      \"normalization\": ";

        writeJsonString(
            output,
            type3NormalizationLabel(
                config.normalizationMode));

        output << ",\n";

        output << "      \"minimum_body_tokens\": "
               << config.minimumBodyTokens
               << ",\n";

        output << "      \"k_gram_size\": "
               << config.kGramSize
               << ",\n";

        output << "      \"minimum_lcs_similarity\": "
               << formatJsonScore(
                      config.minimumLcsSimilarity)
               << ",\n";

        output << "      \"minimum_jaccard_similarity\": "
               << formatJsonScore(
                      config.minimumJaccardSimilarity)
               << ",\n";

        output << "      \"acceptance_rule\": ";

        writeJsonString(
            output,
            "lcs_and_jaccard");

        output << ",\n";

        output << "      \"edit_similarity_role\": ";

        writeJsonString(
            output,
            "supporting_evidence_only");

        output << "\n    }\n";
    }
    else
    {
        output << "null\n";
    }

    // Close the clone_detection object.
    output << "  },\n";

    const HumanReviewIndicators indicators =
        collectHumanReviewIndicators(report);

    output << "  \"students_requiring_human_review\": "
           << indicators.size()
           << '\n';

    // Close the summary object.
    output << "}";
}

namespace
{
    std::string jsonStudentFromPath(
        const std::string &relativePath)
    {
        const std::filesystem::path path(relativePath);

        if (!path.has_parent_path())
        {
            return "";
        }

        return path.begin()->string();
    }

    void writeJsonLocation(
        std::ostream &output,
        const std::string &relativePath,
        std::size_t startLine,
        std::size_t endLine)
    {
        const std::filesystem::path path(relativePath);

        output << "{\n";

        output << "      \"student_id\": ";
        writeJsonString(
            output,
            jsonStudentFromPath(relativePath));
        output << ",\n";

        output << "      \"assignment\": ";
        writeJsonString(output, path.filename().string());
        output << ",\n";

        output << "      \"path\": ";
        writeJsonString(output, relativePath);
        output << ",\n";

        output << "      \"start_line\": "
               << startLine << ",\n";

        output << "      \"end_line\": "
               << endLine << '\n';

        output << "    }";
    }
}

void writeJsonCloneCandidates(
    std::ostream &output,
    const AnalysisReport &report)
{
    if (report.cloneCandidates.empty())
    {
        output << "[]";
        return;
    }

    output << "[\n";

    for (std::size_t i = 0;
         i < report.cloneCandidates.size();
         ++i)
    {
        const CloneSummaryEntry &candidate =
            report.cloneCandidates[i];

        if (i != 0)
        {
            output << ",\n";
        }

        output << "  {\n";

        output << "    \"type\": ";

        writeJsonString(
            output,
            cloneCandidateKindLabel(candidate.kind));

        output << ",\n";

        output << "    \"first\": ";

        writeJsonLocation(
            output,
            candidate.firstPath,
            candidate.firstStartLine,
            candidate.firstEndLine);

        output << ",\n";

        output << "    \"second\": ";

        writeJsonLocation(
            output,
            candidate.secondPath,
            candidate.secondStartLine,
            candidate.secondEndLine);

        output << ",\n";

        output << "    \"similarity_evidence\": ";

        if (candidate.kind == CloneCandidateKind::Type3Only &&
            candidate.type3Evidence.has_value())
        {
            const Type3SimilarityEvidence &evidence =
                *candidate.type3Evidence;

            output << "{\n";

            output << "      \"token_count_a\": "
                   << evidence.firstTokenCount
                   << ",\n";

            output << "      \"token_count_b\": "
                   << evidence.secondTokenCount
                   << ",\n";

            output << "      \"lcs_similarity\": "
                   << formatJsonScore(
                          evidence.lcsSimilarity)
                   << ",\n";

            output << "      \"edit_similarity\": "
                   << formatJsonScore(
                          evidence.editSimilarity)
                   << ",\n";

            output << "      \"jaccard_similarity\": "
                   << formatJsonScore(
                          evidence.jaccardSimilarity)
                   << '\n';

            output << "    }";
        }
        else
        {
            output << "null";
        }

        output << "\n  }";
    }

    output << "\n]";
}

namespace
{
    std::string jsonStyleStatus(
        bool evaluated,
        bool deviation)
    {
        if (!evaluated)
        {
            return "not_evaluable";
        }

        return deviation ? "deviation" : "no_deviation";
    }

    void writeJsonReasonArray(
        std::ostream &output,
        const std::set<std::string> &reasons)
    {
        output << '[';

        bool firstReason = true;

        for (const std::string &reason : reasons)
        {
            if (!firstReason)
            {
                output << ", ";
            }

            firstReason = false;

            writeJsonString(output, reason);
        }

        output << ']';
    }

}

void writeJsonStudentFindings(
    std::ostream &output,
    const AnalysisReport &report)
{
    // Use the same student-wise evidence as the CSV report.
    const HumanReviewIndicators indicators =
        collectHumanReviewIndicators(report);

    std::vector<StudentStyleFinding> findings =
        report.studentFindings;

    std::set<std::string> knownStudents;

    for (const StudentStyleFinding &finding : findings)
    {
        knownStudents.insert(finding.studentId);
    }

    // Include students with clone evidence even if
    // historical style findings are unavailable.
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

    if (findings.empty())
    {
        output << "[]";
        return;
    }

    const std::set<std::string> emptyReasons;

    output << "[\n";

    for (std::size_t i = 0;
         i < findings.size();
         ++i)
    {
        const StudentStyleFinding &finding =
            findings[i];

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

        if (i != 0)
        {
            output << ",\n";
        }

        output << "  {\n";

        output << "    \"student_id\": ";
        writeJsonString(output, finding.studentId);
        output << ",\n";

        output << "    \"naming\": {\n";

        output << "      \"evaluated\": "
               << (finding.namingEvaluated ? "true" : "false")
               << ",\n";

        output << "      \"deviation\": "
               << (finding.namingDeviation ? "true" : "false")
               << ",\n";

        output << "      \"status\": ";

        writeJsonString(
            output,
            jsonStyleStatus(
                finding.namingEvaluated,
                finding.namingDeviation));

        output << "\n    },\n";

        output << "    \"commenting\": {\n";

        output << "      \"evaluated\": "
               << (finding.commentingEvaluated ? "true" : "false")
               << ",\n";

        output << "      \"deviation\": "
               << (finding.commentingDeviation ? "true" : "false")
               << ",\n";

        output << "      \"status\": ";

        writeJsonString(
            output,
            jsonStyleStatus(
                finding.commentingEvaluated,
                finding.commentingDeviation));

        output << "\n    },\n";

        output << "    \"clone_involvement\": {\n";

        output << "      \"type1_involved\": "
               << (type1Involved ? "true" : "false")
               << ",\n";

        output << "      \"type2_only_involved\": "
               << (type2Involved ? "true" : "false")
               << ",\n";

        output << "      \"type3_only_involved\": "
               << (type3Involved ? "true" : "false")
               << '\n';

        output << "    },\n";

        output << "    \"human_review_required\": "
               << (!reasons.empty() ? "true" : "false")
               << ",\n";

        output << "    \"review_reasons\": ";

        writeJsonReasonArray(output, reasons);

        output << "\n  }";
    }

    output << "\n]";
}

void writeAnalysisReportJson(
    std::ostream &output,
    const AnalysisReport &report)
{
    output << "{\n";

    output << "  \"tool\": {\n";
    output << "    \"name\": \"CloneScope\",\n";
    output << "    \"format_version\": 2\n";
    output << "  },\n";

    output << "  \"summary\": ";
    writeJsonSummary(output, report);
    output << ",\n";

    output << "  \"clone_candidates\": ";
    writeJsonCloneCandidates(output, report);
    output << ",\n";

    output << "  \"student_findings\": ";
    writeJsonStudentFindings(output, report);
    output << ",\n";

    output << "  \"human_review_indicators\": ";
    writeJsonHumanReviewIndicators(output, report);
    output << ",\n";

    output << "  \"interpretation_warning\": ";

    writeJsonString(
        output,
        "Human review required; similarity is not proof of plagiarism.");

    output << "\n}\n";
}

void writeJsonHumanReviewIndicators(
    std::ostream &output,
    const AnalysisReport &report)
{
    const HumanReviewIndicators indicators =
        collectHumanReviewIndicators(report);

    output << "{\n";

    output << "    \"student_count\": "
           << indicators.size() << ",\n";

    if (indicators.empty())
    {
        output << "    \"students\": []\n";
        output << "  }";
        return;
    }

    output << "    \"students\": [\n";

    bool firstStudent = true;

    for (const auto &student : indicators)
    {
        if (!firstStudent)
        {
            output << ",\n";
        }

        firstStudent = false;

        output << "      {\n";

        output << "        \"student_id\": ";
        writeJsonString(output, student.first);
        output << ",\n";

        output << "        \"reasons\": [";

        bool firstReason = true;

        for (const std::string &reason : student.second)
        {
            if (!firstReason)
            {
                output << ", ";
            }

            firstReason = false;

            writeJsonString(output, reason);
        }

        output << "]\n";

        output << "      }";
    }

    output << "\n    ]\n";
    output << "  }";
}