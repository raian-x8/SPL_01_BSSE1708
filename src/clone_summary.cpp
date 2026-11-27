
#include "clone_summary.hpp"

#include <algorithm>
#include <filesystem>
#include <tuple>
#include <utility>
#include <cmath>
#include <iomanip>
#include <sstream>

namespace
{
    bool validRegion(
        const std::vector<Token> &tokens,
        const CodeRegion &region)
    {
        return region.beginTokenIndex <
                   region.endTokenIndex &&
               region.endTokenIndex <= tokens.size();
    }

    bool validSimilarity(double score)
    {
        return std::isfinite(score) &&
               score >= 0.0 &&
               score <= 1.0;
    }

    bool validType3Evidence(
        const Type3SimilarityEvidence &evidence,
        const CodeRegion &firstRegion,
        const CodeRegion &secondRegion)
    {
        const std::size_t firstLength =
            firstRegion.endTokenIndex -
            firstRegion.beginTokenIndex;

        const std::size_t secondLength =
            secondRegion.endTokenIndex -
            secondRegion.beginTokenIndex;

        return evidence.firstTokenCount == firstLength &&
               evidence.secondTokenCount == secondLength &&
               validSimilarity(evidence.lcsSimilarity) &&
               validSimilarity(evidence.editSimilarity) &&
               validSimilarity(evidence.jaccardSimilarity);
    }

    std::string studentFolderFromPath(
        const std::string &relativePath)
    {
        const std::filesystem::path path(relativePath);

        if (!path.has_parent_path())
        {
            return "";
        }

        return (*path.begin()).string();
    }

    void printLocation(
        std::ostream &output,
        const std::string &relativePath,
        std::size_t startLine,
        std::size_t endLine)
    {
        const std::string student =
            studentFolderFromPath(relativePath);

        const std::string filename =
            std::filesystem::path(relativePath)
                .filename()
                .string();

        output << "    ";

        if (!student.empty())
        {
            output << "Student: " << student << " | ";

            if (filename.rfind("assignment", 0) == 0)
            {
                output << "Assignment: " << filename;
            }
            else
            {
                output << "File: " << filename;
            }
        }
        else
        {
            output << "File: " << relativePath;
        }

        output << " | lines " << startLine
               << " to " << endLine << '\n';
    }

    void printType3Evidence(
        std::ostream &output,
        const Type3SimilarityEvidence &evidence)
    {
        // Use a local stream so percentage formatting
        // does not affect the rest of the report.
        std::ostringstream details;

        details << "    Body tokens: "
                << evidence.firstTokenCount
                << " vs "
                << evidence.secondTokenCount
                << '\n';

        details << std::fixed
                << std::setprecision(2);

        details << "    LCS similarity: "
                << evidence.lcsSimilarity * 100.0
                << "%\n";

        details << "    Edit similarity: "
                << evidence.editSimilarity * 100.0
                << "%\n";

        details << "    K-gram Jaccard similarity: "
                << evidence.jaccardSimilarity * 100.0
                << "%\n";

        output << details.str();
    }
}

std::string cloneCandidateKindLabel(
    CloneCandidateKind kind)
{
    switch (kind)
    {
    case CloneCandidateKind::Type1:
        return "Type-1";

    case CloneCandidateKind::Type2Only:
        return "Type-2-only";

    case CloneCandidateKind::Type3Only:
        return "Type-3-only";
    }

    return "Unknown";
}

bool appendCloneSummaryEntry(
    std::vector<CloneSummaryEntry> &entries,
    CloneCandidateKind kind,
    const std::string &firstRelativePath,
    const std::vector<Token> &firstTokens,
    const CodeRegion &firstRegion,
    const std::string &secondRelativePath,
    const std::vector<Token> &secondTokens,
    const CodeRegion &secondRegion,
    const std::optional<Type3SimilarityEvidence> &evidence)
{
    // Validate original token-region boundaries.
    if (!validRegion(firstTokens, firstRegion) ||
        !validRegion(secondTokens, secondRegion))
    {
        return false;
    }

    // Validate category and evidence consistency.
    switch (kind)
    {
    case CloneCandidateKind::Type1:
    case CloneCandidateKind::Type2Only:
        if (evidence.has_value())
        {
            return false;
        }
        break;

    case CloneCandidateKind::Type3Only:
        if (!evidence.has_value() ||
            !validType3Evidence(
                *evidence,
                firstRegion,
                secondRegion))
        {
            return false;
        }
        break;

    default:
        return false;
    }

    CloneSummaryEntry entry{
        kind,
        firstRelativePath,
        firstTokens[firstRegion.beginTokenIndex].line,
        firstTokens[firstRegion.endTokenIndex - 1].line,
        secondRelativePath,
        secondTokens[secondRegion.beginTokenIndex].line,
        secondTokens[secondRegion.endTokenIndex - 1].line,
        evidence};

    // Canonicalize file order so a pair has one
    // predictable presentation.
    if (entry.secondPath < entry.firstPath)
    {
        std::swap(
            entry.firstPath,
            entry.secondPath);

        std::swap(
            entry.firstStartLine,
            entry.secondStartLine);

        std::swap(
            entry.firstEndLine,
            entry.secondEndLine);

        // Keep token counts aligned with their source files.
        if (entry.type3Evidence.has_value())
        {
            std::swap(
                entry.type3Evidence->firstTokenCount,
                entry.type3Evidence->secondTokenCount);
        }
    }

    entries.push_back(entry);

    return true;
}

void printCloneSummaryDetails(
    std::ostream &output,
    const std::vector<CloneSummaryEntry> &entries)
{
    output << "\nDetailed clone candidate summary:\n";

    if (entries.empty())
    {
        output << "No body-level clone candidates found.\n";
        return;
    }

    std::vector<CloneSummaryEntry> sorted = entries;

    std::sort(
        sorted.begin(),
        sorted.end(),
        [](const CloneSummaryEntry &left,
           const CloneSummaryEntry &right)
        {
            return std::tie(
                       left.kind,
                       left.firstPath,
                       left.secondPath,
                       left.firstStartLine,
                       left.secondStartLine) <
                   std::tie(
                       right.kind,
                       right.firstPath,
                       right.secondPath,
                       right.firstStartLine,
                       right.secondStartLine);
        });

    for (const CloneCandidateKind kind :
         {CloneCandidateKind::Type1,
          CloneCandidateKind::Type2Only,
          CloneCandidateKind::Type3Only})
    {
        output << '\n'
               << cloneCandidateKindLabel(kind)
               << " candidate pairs:\n";

        std::size_t groupCount = 0;

        for (const CloneSummaryEntry &entry : sorted)
        {
            if (entry.kind != kind)
            {
                continue;
            }

            output << "  Candidate #"
                   << ++groupCount << ":\n";

            printLocation(
                output,
                entry.firstPath,
                entry.firstStartLine,
                entry.firstEndLine);

            printLocation(
                output,
                entry.secondPath,
                entry.secondStartLine,
                entry.secondEndLine);

            if (kind == CloneCandidateKind::Type3Only &&
                entry.type3Evidence.has_value())
            {
                printType3Evidence(
                    output,
                    *entry.type3Evidence);
            }
        }

        if (groupCount == 0)
        {
            output << "  None.\n";
        }
    }
}
