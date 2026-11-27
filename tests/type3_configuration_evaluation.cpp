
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

// Frozen experimental configurations.
constexpr std::size_t MINIMUM_TOKENS = 20;

constexpr double MINIMUM_LCS = 0.80;

constexpr std::size_t V1_K = 3;
constexpr double V1_JACCARD = 0.60;

constexpr std::size_t V2_K = 4;
constexpr double V2_JACCARD = 0.55;

struct EvaluationCase
{
    std::string id;
    std::string family;
    std::string label;
    std::string expectedEarlierKind;

    std::string firstSource;
    std::string secondSource;
};

std::vector<EvaluationCase> buildEvaluationCases()
{
    const std::string linearSearch = R"(
int linearSearch(int a[], int n, int key)
{
    for (int i = 0; i < n; ++i)
    {
        if (a[i] == key)
        {
            return i;
        }
    }

    return -1;
}
)";

    const std::string binarySearch = R"(
int binarySearch(int a[], int n, int key)
{
    int low = 0;
    int high = n - 1;

    while (low <= high)
    {
        int mid = (low + high) / 2;

        if (a[mid] == key)
        {
            return mid;
        }

        if (a[mid] < key)
        {
            low = mid + 1;
        }
        else
        {
            high = mid - 1;
        }
    }

    return -1;
}
)";

    const std::string bubbleSort = R"(
void bubbleSort(int a[], int n)
{
    for (int i = 0; i < n - 1; ++i)
    {
        for (int j = 0; j < n - i - 1; ++j)
        {
            if (a[j] > a[j + 1])
            {
                int temp = a[j];
                a[j] = a[j + 1];
                a[j + 1] = temp;
            }
        }
    }
}
)";

    const std::string gcd = R"(
int gcd(int a, int b)
{
    while (b != 0)
    {
        int remainder = a % b;
        a = b;
        b = remainder;
    }

    return a;
}
)";

    const std::string primeCheck = R"(
bool isPrime(int n)
{
    if (n < 2)
    {
        return false;
    }

    for (int i = 2; i * i <= n; ++i)
    {
        if (n % i == 0)
        {
            return false;
        }
    }

    return true;
}
)";

    const std::string maximum = R"(
int findMaximum(int a[], int n)
{
    int best = a[0];

    for (int i = 1; i < n; ++i)
    {
        if (a[i] > best)
        {
            best = a[i];
        }
    }

    return best;
}
)";

    return {
        // EP01: Statement insertion.
        {
            "EP01", "linear_search",
            "Positive", "Neither",
            linearSearch,
            R"(
int linearSearch(int a[], int n, int key)
{
    int comparisons = 0;

    for (int i = 0; i < n; ++i)
    {
        ++comparisons;

        if (a[i] == key)
        {
            return i;
        }
    }

    return -1;
}
)"},

        // EP02: Expression modification.
        {
            "EP02", "binary_search",
            "Positive", "Neither",
            binarySearch,
            R"(
int binarySearch(int a[], int n, int key)
{
    int low = 0;
    int high = n - 1;

    while (low <= high)
    {
        int mid = low + (high - low) / 2;

        if (a[mid] == key)
        {
            return mid;
        }

        if (a[mid] < key)
        {
            low = mid + 1;
        }
        else
        {
            high = mid - 1;
        }
    }

    return -1;
}
)"},

        // EP03: Early termination optimization.
        {
            "EP03", "bubble_sort",
            "Positive", "Neither",
            bubbleSort,
            R"(
void bubbleSort(int a[], int n)
{
    for (int i = 0; i < n - 1; ++i)
    {
        bool swapped = false;

        for (int j = 0; j < n - i - 1; ++j)
        {
            if (a[j] > a[j + 1])
            {
                int temp = a[j];
                a[j] = a[j + 1];
                a[j + 1] = temp;

                swapped = true;
            }
        }

        if (!swapped)
        {
            break;
        }
    }
}
)"},

        // EP04: Renaming and insertion.
        {
            "EP04", "gcd",
            "Positive", "Neither",
            gcd,
            R"(
int calculateGcd(int x, int y)
{
    if (x == 0)
    {
        return y;
    }

    while (y != 0)
    {
        int r = x % y;
        x = y;
        y = r;
    }

    return x;
}
)"},

        // EP05: Statement deletion.
        {
            "EP05", "prime_check",
            "Positive", "Neither",
            primeCheck,
            R"(
bool isPrime(int n)
{
    for (int i = 2; i * i <= n; ++i)
    {
        if (n % i == 0)
        {
            return false;
        }
    }

    return true;
}
)"},

        // EP06: Renaming and a new guard.
        {
            "EP06", "maximum",
            "Positive", "Neither",
            maximum,
            R"(
int largest(int values[], int size)
{
    if (size <= 0)
    {
        return 0;
    }

    int largestValue = values[0];

    for (int index = 1; index < size; ++index)
    {
        if (values[index] > largestValue)
        {
            largestValue = values[index];
        }
    }

    return largestValue;
}
)"},

        // EN01: Alternative search implementation.
        {
            "EN01", "linear_search",
            "Negative", "Neither",
            linearSearch,
            R"(
int search(int values[], int size, int target)
{
    int position = 0;

    while (position < size &&
           values[position] != target)
    {
        ++position;
    }

    if (position == size)
    {
        return -1;
    }

    return position;
}
)"},

        // EN02: Bubble sort versus selection sort.
        {
            "EN02", "sorting",
            "Negative", "Neither",
            bubbleSort,
            R"(
void selectionSort(int a[], int n)
{
    for (int i = 0; i < n - 1; ++i)
    {
        int smallest = i;

        for (int j = i + 1; j < n; ++j)
        {
            if (a[j] < a[smallest])
            {
                smallest = j;
            }
        }

        int temp = a[i];
        a[i] = a[smallest];
        a[smallest] = temp;
    }
}
)"},

        // EN03: Alternative GCD algorithm.
        {
            "EN03", "gcd",
            "Negative", "Neither",
            gcd,
            R"(
int gcdSubtract(int a, int b)
{
    if (a == 0)
    {
        return b;
    }

    if (b == 0)
    {
        return a;
    }

    while (a != b)
    {
        if (a > b)
        {
            a -= b;
        }
        else
        {
            b -= a;
        }
    }

    return a;
}
)"},

        // EN04: Structurally very similar negative.
        {
            "EN04", "maximum_minimum",
            "Negative", "Neither",
            maximum,
            R"(
int findMinimum(int values[], int size)
{
    int smallest = values[0];

    for (int j = 1; j < size; ++j)
    {
        if (values[j] < smallest)
        {
            smallest = values[j];
        }
    }

    return smallest;
}
)"},

        // EN05: Different task with similar constructs.
        {
            "EN05", "divisibility",
            "Negative", "Neither",
            primeCheck,
            R"(
int countDivisors(int n)
{
    if (n <= 0)
    {
        return 0;
    }

    int count = 0;

    for (int i = 1; i <= n; ++i)
    {
        if (n % i == 0)
        {
            ++count;
        }
    }

    return count;
}
)"},

        // EC01: Type-1 control.
        {
            "EC01", "linear_search",
            "Control", "Type1",
            linearSearch,
            R"(
int linearSearch(int a[], int n, int key) {
    // Search for the requested value.
    for (int i = 0; i < n; ++i) {
        if (a[i] == key) {
            return i;
        }
    }

    return -1;
}
)"},

        // EC02: Type-2 control.
        {
            "EC02", "binary_search",
            "Control", "Type2Only",
            binarySearch,
            R"(
int search(int values[], int size, int target)
{
    int left = 0;
    int right = size - 1;

    while (left <= right)
    {
        int middle = (left + right) / 2;

        if (values[middle] == target)
        {
            return middle;
        }

        if (values[middle] < target)
        {
            left = middle + 1;
        }
        else
        {
            right = middle - 1;
        }
    }

    return -1;
}
)"},

        // EB01: Small but deliberately modified body.
        {
            "EB01", "small_functions",
            "BoundaryPositive", "Neither",
            R"(
int increment(int x)
{
    return x + 1;
}
)",
            R"(
int increment(int x)
{
    return x + 2;
}
)"},

        // EB02: Small unrelated functions.
        {
            "EB02", "small_functions",
            "BoundaryNegative", "Neither",
            R"(
void reset(int &x)
{
    x = 0;
}
)",
            R"(
void toggle(bool &flag)
{
    flag = !flag;
}
)"}};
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

std::string evaluateConfiguration(
    const std::string &earlierKind,
    std::size_t firstSize,
    std::size_t secondSize,
    double lcs,
    double jaccard,
    double jaccardThreshold)
{
    // Do not duplicate Type-1 and Type-2 candidates.
    if (earlierKind != "Neither")
    {
        return "ExcludedEarlier";
    }

    // Minimum body-size requirement.
    if (firstSize < MINIMUM_TOKENS ||
        secondSize < MINIMUM_TOKENS)
    {
        return "BelowMinimum";
    }

    // Apply the frozen similarity thresholds.
    if (lcs >= MINIMUM_LCS &&
        jaccard >= jaccardThreshold)
    {
        return "Candidate";
    }

    return "NotCandidate";
}

double measureJaccard(
    const NormalizedTokenSequence &first,
    const NormalizedTokenSequence &second,
    std::size_t k)
{
    // Negative sentinel means unavailable evidence.
    if (first.size() < k || second.size() < k)
    {
        return -1.0;
    }

    return calculateJaccardSimilarity(
        first, second, k);
}

void printJaccard(double value)
{
    if (value < 0.0)
    {
        std::cout << "NA";
    }
    else
    {
        std::cout << value;
    }
}

bool runEvaluationCase(
    const EvaluationCase &evaluation)
{
    const std::vector<Token> firstTokens =
        tokenize(removeComments(evaluation.firstSource));

    const std::vector<Token> secondTokens =
        tokenize(removeComments(evaluation.secondSource));

    const std::vector<CodeRegion> firstRegions =
        findFunctionBodyRegions(firstTokens);

    const std::vector<CodeRegion> secondRegions =
        findFunctionBodyRegions(secondTokens);

    if (firstRegions.size() != 1 ||
        secondRegions.size() != 1)
    {
        std::cerr << evaluation.id
                  << ": Unexpected function-body count.\n";

        return false;
    }

    const CodeRegion &firstRegion = firstRegions[0];
    const CodeRegion &secondRegion = secondRegions[0];

    const std::string earlierKind =
        determineEarlierKind(
            firstTokens, firstRegion,
            secondTokens, secondRegion);

    if (earlierKind != evaluation.expectedEarlierKind)
    {
        std::cerr << evaluation.id
                  << ": Expected "
                  << evaluation.expectedEarlierKind
                  << ", received "
                  << earlierKind << '\n';

        return false;
    }

    NormalizedTokenSequence first;
    NormalizedTokenSequence second;

    // Both frozen configurations use placeholders.
    if (!normalizeTokenRegion(
            firstTokens, firstRegion,
            NormalizationMode::IdentifierPlaceholder,
            first) ||
        !normalizeTokenRegion(
            secondTokens, secondRegion,
            NormalizationMode::IdentifierPlaceholder,
            second))
    {
        std::cerr << evaluation.id
                  << ": Normalization failed.\n";

        return false;
    }

    const double lcs =
        calculateLcsSimilarity(first, second);

    const double edit =
        calculateEditSimilarity(first, second);

    const double jaccard3 =
        measureJaccard(first, second, V1_K);

    const double jaccard4 =
        measureJaccard(first, second, V2_K);

    const std::string decisionV1 =
        evaluateConfiguration(
            earlierKind,
            first.size(),
            second.size(),
            lcs,
            jaccard3,
            V1_JACCARD);

    const std::string decisionV2 =
        evaluateConfiguration(
            earlierKind,
            first.size(),
            second.size(),
            lcs,
            jaccard4,
            V2_JACCARD);

    // Compare the frozen experimental decisions
    // against the actual production matcher.
    Type3Config configV1;

    configV1.kGramSize = V1_K;
    configV1.minimumJaccardSimilarity = V1_JACCARD;

    // Production defaults represent configuration V2.
    const Type3Config configV2;

    const bool v1Correct =
        verifyProductionType3(
            evaluation.id,
            "V1",
            firstTokens,
            firstRegion,
            secondTokens,
            secondRegion,
            decisionV1 == "Candidate",
            lcs,
            edit,
            jaccard3,
            configV1);

    const bool v2Correct =
        verifyProductionType3(
            evaluation.id,
            "V2",
            firstTokens,
            firstRegion,
            secondTokens,
            secondRegion,
            decisionV2 == "Candidate",
            lcs,
            edit,
            jaccard4,
            configV2);

    if (!v1Correct || !v2Correct)
    {
        return false;
    }

    std::cout << evaluation.id << ','
              << evaluation.family << ','
              << evaluation.label << ','
              << earlierKind << ','
              << first.size() << ','
              << second.size() << ','
              << lcs << ','
              << edit << ',';

    printJaccard(jaccard3);

    std::cout << ',';

    printJaccard(jaccard4);

    std::cout << ','
              << decisionV1 << ','
              << decisionV2 << '\n';

    return true;
}

int main()
{
    const std::vector<EvaluationCase> evaluations =
        buildEvaluationCases();

    std::cout << std::fixed
              << std::setprecision(6);

    std::cout
        << "case_id,family,label,earlier_kind,"
        << "first_tokens,second_tokens,"
        << "lcs_similarity,edit_similarity,"
        << "jaccard_k3,jaccard_k4,"
        << "decision_v1,decision_v2\n";

    for (const EvaluationCase &evaluation : evaluations)
    {
        if (!runEvaluationCase(evaluation))
        {
            return 1;
        }
    }

    return 0;
}
