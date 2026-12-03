
#include <iostream>
#include <iomanip>
#include <string>
#include <vector>

#include "../src/preprocessor.hpp"
#include "../src/tokenizer.hpp"
#include "../src/function_region.hpp"
#include "../src/type1_clone.hpp"
#include "../src/type2_clone.hpp"
#include "../src/token_normalization.hpp"
#include "../src/sequence_similarity.hpp"
#include "type3_experiment_check.hpp"

struct ExperimentCase
{
    std::string id;
    std::string family;
    std::string category;
    std::string expectedEarlierKind;

    std::string firstSource;
    std::string secondSource;
};

std::vector<ExperimentCase> buildExperimentCases()
{
    const std::string sumSource = R"(
int sumArray(int a[], int n)
{
    int total = 0;

    for (int i = 0; i < n; ++i)
    {
        total += a[i];
    }

    return total;
}
)";

    const std::string factorialSource = R"(
int factorial(int n)
{
    if (n < 0)
    {
        return 0;
    }

    int result = 1;

    for (int i = 2; i <= n; ++i)
    {
        result *= i;
    }

    return result;
}
)";

    return {
        // C01: Type-1 control.
        {
            "C01",
            "array_sum",
            "Type1_control",
            "Type1",
            sumSource,
            R"(
int sumArray(int a[], int n) {
    // Initialize the accumulator.
    int total = 0;

    for (int i = 0; i < n; ++i) {
        total += a[i];
    }

    return total;
}
)"},

        // C02: Type-2 control.
        {
            "C02",
            "array_sum",
            "Type2_control",
            "Type2Only",
            sumSource,
            R"(
int calculate(int values[], int size)
{
    int answer = 0;

    for (int index = 0; index < size; ++index)
    {
        answer += values[index];
    }

    return answer;
}
)"},

        // P01: Insert a new identifier.
        {
            "P01",
            "array_sum",
            "Type3_insertion_identifier",
            "Neither",
            sumSource,
            R"(
int sumArray(int a[], int n)
{
    int extra = 0;
    int total = 0;

    for (int i = 0; i < n; ++i)
    {
        total += a[i];
    }

    return total;
}
)"},

        // P02: Insert a conditional statement.
        {
            "P02",
            "array_sum",
            "Type3_insertion_statement",
            "Neither",
            sumSource,
            R"(
int sumArray(int a[], int n)
{
    if (n <= 0)
    {
        return 0;
    }

    int total = 0;

    for (int i = 0; i < n; ++i)
    {
        total += a[i];
    }

    return total;
}
)"},

        // P03: Remove the original guard.
        {
            "P03",
            "factorial",
            "Type3_deletion",
            "Neither",
            factorialSource,
            R"(
int factorial(int n)
{
    int result = 1;

    for (int i = 2; i <= n; ++i)
    {
        result *= i;
    }

    return result;
}
)"},

        // P04: Substitute an operator.
        {
            "P04",
            "array_sum",
            "Type3_substitution",
            "Neither",
            sumSource,
            R"(
int sumArray(int a[], int n)
{
    int total = 0;

    for (int i = 0; i < n; ++i)
    {
        total -= a[i];
    }

    return total;
}
)"},

        // P05: Renaming and statement modifications.
        {
            "P05",
            "factorial",
            "Type3_mixed",
            "Neither",
            factorialSource,
            R"(
int calculateProduct(int limit)
{
    if (limit < 0)
    {
        return 0;
    }

    if (limit == 0)
    {
        return 1;
    }

    int product = 1;

    for (int index = 1;
         index <= limit; ++index)
    {
        product *= index;
    }

    return product;
}
)"},

        // N01: Alternative implementation of summation.
        {
            "N01",
            "array_sum",
            "Negative_same_task",
            "Neither",
            sumSource,
            R"(
int reverseSum(int a[], int n)
{
    int result = 0;

    while (n > 0)
    {
        --n;
        result += a[n];
    }

    return result;
}
)"},

        // N02: Iterative versus recursive factorial.
        {
            "N02",
            "factorial",
            "Negative_same_task",
            "Neither",
            factorialSource,
            R"(
int factorialRecursive(int n)
{
    if (n < 0)
    {
        return 0;
    }

    if (n <= 1)
    {
        return 1;
    }

    return n * factorialRecursive(n - 1);
}
)"},

        // N03: Similar loop structure, different task.
        {
            "N03",
            "array_sum",
            "Negative_similar_structure",
            "Neither",
            sumSource,
            R"(
int countEven(int a[], int n)
{
    int count = 0;

    for (int i = 0; i < n; ++i)
    {
        if (a[i] % 2 == 0)
        {
            ++count;
        }
    }

    return count;
}
)"},

        // N04: Different task and implementation.
        {
            "N04",
            "factorial",
            "Negative_unrelated",
            "Neither",
            factorialSource,
            R"(
int clampValue(int x)
{
    if (x < 0)
    {
        return 0;
    }

    if (x > 100)
    {
        return 100;
    }

    return x;
}
)"},

        // B01: Very small function bodies.
        {
            "B01",
            "small_functions",
            "Boundary_small",
            "Neither",
            R"(
void emptyFunction()
{
}
)",
            R"(
void returnFunction()
{
    return;
}
)"}};
}

std::string normalizationModeName(
    NormalizationMode mode)
{
    switch (mode)
    {
    case NormalizationMode::Raw:
        return "Raw";

    case NormalizationMode::IdentifierPlaceholder:
        return "Placeholder";

    case NormalizationMode::CanonicalIdentifier:
        return "Canonical";
    }

    return "Unknown";
}

std::string determineEarlierKind(
    const std::vector<Token> &firstTokens,
    const CodeRegion &firstRegion,
    const std::vector<Token> &secondTokens,
    const CodeRegion &secondRegion)
{
    if (areType1BodyCandidates(
            firstTokens, firstRegion,
            secondTokens, secondRegion))
    {
        return "Type1";
    }

    if (areType2BodyCandidates(
            firstTokens, firstRegion,
            secondTokens, secondRegion))
    {
        return "Type2Only";
    }

    return "Neither";
}

void printJaccardValue(
    const NormalizedTokenSequence &first,
    const NormalizedTokenSequence &second,
    std::size_t k)
{
    if (first.size() < k || second.size() < k)
    {
        std::cout << "NA";
        return;
    }

    std::cout << calculateJaccardSimilarity(
        first, second, k);
}

bool runExperimentCase(
    const ExperimentCase &experiment)
{
    // Stage 1: Preprocessing and tokenization.
    const std::vector<Token> firstTokens =
        tokenize(removeComments(experiment.firstSource));

    const std::vector<Token> secondTokens =
        tokenize(removeComments(experiment.secondSource));

    // Stage 2: Recognize function-body regions.
    const std::vector<CodeRegion> firstRegions =
        findFunctionBodyRegions(firstTokens);

    const std::vector<CodeRegion> secondRegions =
        findFunctionBodyRegions(secondTokens);

    // Every experimental snippet must contain one body.
    if (firstRegions.size() != 1 ||
        secondRegions.size() != 1)
    {
        std::cerr << experiment.id
                  << ": Unexpected function-body count.\n";

        return false;
    }

    const CodeRegion &firstRegion = firstRegions[0];
    const CodeRegion &secondRegion = secondRegions[0];

    // Stage 3: Verify earlier clone classifications.
    const std::string earlierKind =
        determineEarlierKind(
            firstTokens, firstRegion,
            secondTokens, secondRegion);

    if (earlierKind != experiment.expectedEarlierKind)
    {
        std::cerr << experiment.id
                  << ": Expected earlier classification "
                  << experiment.expectedEarlierKind
                  << ", but received "
                  << earlierKind << '\n';

        return false;
    }

    const NormalizationMode modes[] = {
        NormalizationMode::Raw,
        NormalizationMode::IdentifierPlaceholder,
        NormalizationMode::CanonicalIdentifier};

    // Stage 4: Evaluate each normalization mode.
    for (NormalizationMode mode : modes)
    {
        NormalizedTokenSequence first;
        NormalizedTokenSequence second;

        if (!normalizeTokenRegion(
                firstTokens, firstRegion, mode, first) ||
            !normalizeTokenRegion(
                secondTokens, secondRegion, mode, second))
        {
            std::cerr << experiment.id
                      << ": Normalization failed.\n";

            return false;
        }

        // Stage 5: Calculate similarity measurements.
        const double lcsSimilarity =
            calculateLcsSimilarity(first, second);

        const double editSimilarity =
            calculateEditSimilarity(first, second);

        // Cross-check the production matcher using the
        // normalization selected for configurations V1 and V2.
        if (mode == NormalizationMode::IdentifierPlaceholder)
        {
            const double jaccard3 =
                calculateJaccardSimilarity(first, second, 3);

            const double jaccard4 =
                calculateJaccardSimilarity(first, second, 4);

            const bool eligible =
                earlierKind == "Neither" &&
                first.size() >= 20 &&
                second.size() >= 20;

            // Frozen experimental decision rules.
            const bool expectedV1 =
                eligible &&
                lcsSimilarity >= 0.80 &&
                jaccard3 >= 0.60;

            const bool expectedV2 =
                eligible &&
                lcsSimilarity >= 0.80 &&
                jaccard4 >= 0.55;

            Type3Config configV1;

            configV1.kGramSize = 3;
            configV1.minimumJaccardSimilarity = 0.60;

            const Type3Config configV2;

            const bool v1Correct =
                verifyProductionType3(
                    experiment.id,
                    "V1",
                    firstTokens,
                    firstRegion,
                    secondTokens,
                    secondRegion,
                    expectedV1,
                    lcsSimilarity,
                    editSimilarity,
                    jaccard3,
                    configV1);

            const bool v2Correct =
                verifyProductionType3(
                    experiment.id,
                    "V2",
                    firstTokens,
                    firstRegion,
                    secondTokens,
                    secondRegion,
                    expectedV2,
                    lcsSimilarity,
                    editSimilarity,
                    jaccard4,
                    configV2);

            if (!v1Correct || !v2Correct)
            {
                return false;
            }
        }

        // Stage 6: Write the experimental CSV row.
        std::cout << experiment.id << ','
                  << experiment.family << ','
                  << experiment.category << ','
                  << earlierKind << ','
                  << normalizationModeName(mode) << ','
                  << first.size() << ','
                  << second.size() << ','
                  << lcsSimilarity << ','
                  << editSimilarity;

        for (std::size_t k = 2; k <= 5; ++k)
        {
            std::cout << ',';

            printJaccardValue(first, second, k);
        }

        std::cout << '\n';
    }

    return true;
}

int main()
{
    const std::vector<ExperimentCase> experiments =
        buildExperimentCases();

    std::cout << std::fixed
              << std::setprecision(6);

    std::cout
        << "case_id,family,category,earlier_kind,"
        << "normalization,first_tokens,second_tokens,"
        << "lcs_similarity,edit_similarity,"
        << "jaccard_k2,jaccard_k3,"
        << "jaccard_k4,jaccard_k5\n";

    for (const ExperimentCase &experiment : experiments)
    {
        if (!runExperimentCase(experiment))
        {
            return 1;
        }
    }

    return 0;
}
