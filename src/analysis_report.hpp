
#pragma once

#include <cstddef>
#include <ostream>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <optional>

#include "clone_summary.hpp"
#include "source_statistics.hpp"
#include "type3_clone.hpp"

// Each student receives at most one historical analysis
// for each style metric.
// A false evaluation flag means insufficient, ambiguous,
// or unstable history, not necessarily a clean result.
struct StudentStyleFinding
{
    std::string studentId;
    bool namingEvaluated = false;
    bool namingDeviation = false;
    bool commentingEvaluated = false;
    bool commentingDeviation = false;
};

// Gather results already computed by the analyzer.
// Reports must not repeat clone or stylometric detection.
struct AnalysisReport
{
    std::size_t studentFolderCount = 0;
    std::size_t comparedFilePairs = 0;

    AggregateStatistics aggregate;

    std::vector<CloneSummaryEntry> cloneCandidates;

    std::vector<StudentStyleFinding> studentFindings;

    // Present when Type-3 analysis has been performed.
    // Store the actual configuration used by the analyzer.
    std::optional<Type3Config> type3Config =
        std::nullopt;
};

// Shared readable normalization-mode name.
std::string type3NormalizationLabel(
    NormalizationMode mode);

// Shared collection of student-wise human-review reasons.
using HumanReviewIndicators =
    std::map<std::string, std::set<std::string>>;

HumanReviewIndicators collectHumanReviewIndicators(
    const AnalysisReport &report);

void printCombinedAnalysisReport(
    std::ostream &output,
    const AnalysisReport &report);
