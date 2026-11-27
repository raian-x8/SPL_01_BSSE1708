#include "sequence_similarity.hpp"
#include <algorithm>
#include <unordered_set>
#include <functional>
#include <stdexcept>
#include <utility>

std::size_t calculateLcsLength(
    const NormalizedTokenSequence &first,
    const NormalizedTokenSequence &second)
{
    // An empty sequence has no common subsequence.
    if (first.empty() || second.empty())
    {
        return 0;
    }

    // Keep the shorter sequence as the DP columns.
    if (first.size() < second.size())
    {
        return calculateLcsLength(second, first);
    }

    const std::size_t m = first.size();
    const std::size_t n = second.size();

    // Initialize two DP rows with zeros.
    std::vector<std::size_t> previous(n + 1, 0);
    std::vector<std::size_t> current(n + 1, 0);

    for (std::size_t i = 1; i <= m; ++i)
    {
        current[0] = 0;

        for (std::size_t j = 1; j <= n; ++j)
        {
            if (first[i - 1] == second[j - 1])
            {
                current[j] = 1 + previous[j - 1];
            }
            else
            {
                current[j] = std::max(
                    previous[j],
                    current[j - 1]);
            }
        }

        previous.swap(current);
    }

    return previous[n];
}

double calculateLcsSimilarity(
    const NormalizedTokenSequence &first,
    const NormalizedTokenSequence &second)
{
    // Define the similarity of two empty sequences.
    if (first.empty() && second.empty())
    {
        return 1.0;
    }

    // An empty and a nonempty sequence share no tokens.
    if (first.empty() || second.empty())
    {
        return 0.0;
    }

    const std::size_t lcsLength =
        calculateLcsLength(first, second);

    const double totalLength =
        static_cast<double>(first.size()) +
        static_cast<double>(second.size());

    return (2.0 * static_cast<double>(lcsLength)) /
           totalLength;
}

std::size_t calculateEditDistance(
    const NormalizedTokenSequence &first,
    const NormalizedTokenSequence &second)
{
    // Handle empty sequences.
    if (first.empty())
    {
        return second.size();
    }

    if (second.empty())
    {
        return first.size();
    }

    // Keep the shorter sequence as the DP columns.
    if (first.size() < second.size())
    {
        return calculateEditDistance(second, first);
    }

    const std::size_t m = first.size();
    const std::size_t n = second.size();

    // Allocate two DP rows.
    std::vector<std::size_t> previous(n + 1, 0);
    std::vector<std::size_t> current(n + 1, 0);

    // Initialize the first row with insertion costs.
    for (std::size_t j = 0; j <= n; ++j)
    {
        previous[j] = j;
    }

    for (std::size_t i = 1; i <= m; ++i)
    {
        // Cost of deleting all tokens in the current prefix.
        current[0] = i;

        for (std::size_t j = 1; j <= n; ++j)
        {
            if (first[i - 1] == second[j - 1])
            {
                current[j] = previous[j - 1];
            }
            else
            {
                const std::size_t deletion =
                    previous[j];

                const std::size_t insertion =
                    current[j - 1];

                const std::size_t substitution =
                    previous[j - 1];

                current[j] = 1 + std::min(
                                     {deletion, insertion, substitution});
            }
        }

        previous.swap(current);
    }

    return previous[n];
}

double calculateEditSimilarity(
    const NormalizedTokenSequence &first,
    const NormalizedTokenSequence &second)
{
    // Two empty sequences are treated as identical.
    if (first.empty() && second.empty())
    {
        return 1.0;
    }

    const std::size_t distance =
        calculateEditDistance(first, second);

    const std::size_t maximumLength =
        std::max(first.size(), second.size());

    return 1.0 -
           static_cast<double>(distance) /
               static_cast<double>(maximumLength);
}

namespace
{
    // Calculate a hash value for an entire K-gram.
    struct KGramHash
    {
        std::size_t operator()(
            const NormalizedTokenSequence &gram) const
        {
            std::size_t seed = 0;

            for (const NormalizedToken &token : gram)
            {
                // Include the token type in the hash.
                seed = seed * 31 +
                       static_cast<std::size_t>(token.type);

                // Include the token lexeme in the hash.
                seed = seed * 31 +
                       std::hash<std::string>{}(token.lexeme);
            }

            return seed;
        }
    };

    using KGramSet =
        std::unordered_set<
            NormalizedTokenSequence,
            KGramHash>;

    // Generate all unique contiguous K-grams.
    KGramSet generateKGrams(
        const NormalizedTokenSequence &tokens,
        std::size_t k)
    {
        KGramSet grams;

        if (k == 0 || k > tokens.size())
        {
            return grams;
        }

        // Move the window across the token sequence.
        for (std::size_t start = 0;
             start <= tokens.size() - k;
             ++start)
        {
            NormalizedTokenSequence gram;

            gram.reserve(k);

            // Collect exactly k contiguous tokens.
            for (std::size_t offset = 0;
                 offset < k;
                 ++offset)
            {
                gram.push_back(tokens[start + offset]);
            }

            // Duplicate K-grams are automatically ignored.
            grams.insert(std::move(gram));
        }

        return grams;
    }
}

double calculateJaccardSimilarity(
    const NormalizedTokenSequence &first,
    const NormalizedTokenSequence &second,
    std::size_t k)
{
    // A K-gram must contain at least one token.
    if (k == 0)
    {
        throw std::invalid_argument(
            "K-gram size must be greater than zero");
    }

    // Follow the existing empty-sequence convention.
    if (first.empty() && second.empty())
    {
        return 1.0;
    }

    // Insufficient tokens provide no usable K-gram evidence.
    if (first.size() < k || second.size() < k)
    {
        return 0.0;
    }

    const KGramSet firstGrams =
        generateKGrams(first, k);

    const KGramSet secondGrams =
        generateKGrams(second, k);

    std::size_t intersectionCount = 0;

    // Count the K-grams present in both sets.
    for (const NormalizedTokenSequence &gram : firstGrams)
    {
        if (secondGrams.find(gram) != secondGrams.end())
        {
            ++intersectionCount;
        }
    }

    // Count all distinct K-grams across both sets.
    const std::size_t unionCount =
        firstGrams.size() +
        secondGrams.size() -
        intersectionCount;

    return static_cast<double>(intersectionCount) /
           static_cast<double>(unionCount);
}
