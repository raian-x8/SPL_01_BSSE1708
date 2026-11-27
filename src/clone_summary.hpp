
#pragma once

#include <cstddef>
#include <ostream>
#include <string>
#include <vector>
#include <optional>

#include "code_region.hpp"

enum class CloneCandidateKind
{
    Type1,
    Type2Only,
    Type3Only
};

// Additional measurements for Type-3 candidates.
struct Type3SimilarityEvidence
{
    std::size_t firstTokenCount = 0;
    std::size_t secondTokenCount = 0;

    double lcsSimilarity = 0.0;
    double editSimilarity = 0.0;
    double jaccardSimilarity = 0.0;
};

struct CloneSummaryEntry
{
    CloneCandidateKind kind;
    std::string firstPath;
    std::size_t firstStartLine;
    std::size_t firstEndLine;
    std::string secondPath;
    std::size_t secondStartLine;
    std::size_t secondEndLine;

    // Only Type-3 candidates contain these measurements.
    std::optional<Type3SimilarityEvidence> type3Evidence =
        std::nullopt;
};

// Shared readable name for each clone category.
std::string cloneCandidateKindLabel(
    CloneCandidateKind kind);

// Extract and retain original source locations.
// Type-3 entries require valid similarity evidence.
// Earlier clone categories must not contain Type-3 evidence.
bool appendCloneSummaryEntry(
    std::vector<CloneSummaryEntry> &entries,
    CloneCandidateKind kind,
    const std::string &firstRelativePath,
    const std::vector<Token> &firstTokens,
    const CodeRegion &firstRegion,
    const std::string &secondRelativePath,
    const std::vector<Token> &secondTokens,
    const CodeRegion &secondRegion,
    const std::optional<Type3SimilarityEvidence> &evidence =
        std::nullopt);

// Print detailed candidates grouped by clone category.
void printCloneSummaryDetails(
    std::ostream &output,
    const std::vector<CloneSummaryEntry> &entries);
