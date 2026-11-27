#include "sequence_similarity.hpp"
#include <algorithm>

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