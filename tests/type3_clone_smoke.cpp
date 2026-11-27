
#include <iostream>
#include <string>
#include <cmath>
#include <limits>
#include <stdexcept>

#include "../src/type3_clone.hpp"
#include "../src/preprocessor.hpp"
#include "../src/function_region.hpp"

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

bool approximatelyEqual(
    double first,
    double second)
{
    return std::fabs(first - second) < 0.000000001;
}

// Store tokens together with one recognized function body.
struct TestBody
{
    std::vector<Token> tokens;
    CodeRegion region{};
};

TestBody makeBody(const std::string &source)
{
    TestBody body;

    body.tokens = tokenize(removeComments(source));

    const std::vector<CodeRegion> regions =
        findFunctionBodyRegions(body.tokens);

    if (regions.size() != 1)
    {
        throw std::runtime_error(
            "Expected exactly one function body");
    }

    body.region = regions[0];

    return body;
}

bool compareBodies(
    const TestBody &first,
    const TestBody &second,
    Type3BodyMatch &match,
    const Type3Config &config = Type3Config{})
{
    return areType3BodyCandidates(
        first.tokens,
        first.region,
        second.tokens,
        second.region,
        match,
        config);
}

bool rejectsInvalidConfiguration(
    const TestBody &first,
    const TestBody &second,
    const Type3Config &config)
{
    Type3BodyMatch match;

    try
    {
        compareBodies(first, second, match, config);
    }
    catch (const std::invalid_argument &)
    {
        return true;
    }

    return false;
}

int main()
{
    bool allPassed = true;

    const std::string originalSource = R"(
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

    const std::string modifiedSource = R"(
int modifiedSearch(int a[], int n, int key)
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
)";

    const TestBody original =
        makeBody(originalSource);

    const TestBody modified =
        makeBody(modifiedSource);

    const TestBody renamed = makeBody(R"(
int search(int values[], int size, int target)
{
    for (int index = 0; index < size; ++index)
    {
        if (values[index] == target)
        {
            return index;
        }
    }

    return -1;
}
)");

    const TestBody unrelated = makeBody(R"(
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
)");

    const TestBody smallFirst = makeBody(R"(
int increment(int x)
{
    return x + 1;
}
)");

    const TestBody smallSecond = makeBody(R"(
int increment(int x)
{
    return x + 2;
}
)");

    const Type3Config defaults;

    Type3BodyMatch match;

    // Test 1: Default configuration.
    check(
        "Default configuration",
        isValidType3Config(defaults) &&
            defaults.normalizationMode ==
                NormalizationMode::IdentifierPlaceholder &&
            defaults.minimumBodyTokens == 20 &&
            defaults.kGramSize == 4 &&
            approximatelyEqual(
                defaults.minimumLcsSimilarity, 0.80) &&
            approximatelyEqual(
                defaults.minimumJaccardSimilarity, 0.55),
        allPassed);

    // Test 2: Accept a known insertion-based near-miss.
    const bool positiveAccepted =
        compareBodies(original, modified, match);

    check(
        "Type-3 insertion accepted",
        positiveAccepted,
        allPassed);

    const Type3BodyMatch positiveMatch = match;

    // Test 3: Verify stored regions and scores.
    check(
        "Match metadata and similarity scores",
        positiveAccepted &&
            positiveMatch.firstRegion.beginTokenIndex ==
                original.region.beginTokenIndex &&
            positiveMatch.firstRegion.endTokenIndex ==
                original.region.endTokenIndex &&
            positiveMatch.secondRegion.beginTokenIndex ==
                modified.region.beginTokenIndex &&
            positiveMatch.secondRegion.endTokenIndex ==
                modified.region.endTokenIndex &&
            positiveMatch.firstTokenCount == 36 &&
            positiveMatch.secondTokenCount == 44 &&
            approximatelyEqual(
                positiveMatch.lcsSimilarity, 0.90) &&
            approximatelyEqual(
                positiveMatch.editSimilarity, 36.0 / 44.0) &&
            approximatelyEqual(
                positiveMatch.jaccardSimilarity, 29.0 / 43.0),
        allPassed);

    // Test 4: Reversing the pair preserves similarity.
    Type3BodyMatch reverseMatch;

    const bool reverseAccepted =
        compareBodies(modified, original, reverseMatch);

    check(
        "Pair symmetry",
        positiveAccepted &&
            reverseAccepted &&
            reverseMatch.firstTokenCount ==
                positiveMatch.secondTokenCount &&
            reverseMatch.secondTokenCount ==
                positiveMatch.firstTokenCount &&
            approximatelyEqual(
                reverseMatch.lcsSimilarity,
                positiveMatch.lcsSimilarity) &&
            approximatelyEqual(
                reverseMatch.editSimilarity,
                positiveMatch.editSimilarity) &&
            approximatelyEqual(
                reverseMatch.jaccardSimilarity,
                positiveMatch.jaccardSimilarity),
        allPassed);

    // Test 5: Type-1 exclusion.
    check(
        "Type-1 pair excluded",
        !compareBodies(original, original, match),
        allPassed);

    // Test 6: Type-2 exclusion.
    check(
        "Type-2 pair excluded",
        !compareBodies(original, renamed, match),
        allPassed);

    // Test 7: Reject an unrelated implementation.
    check(
        "Unrelated bodies rejected",
        !compareBodies(original, unrelated, match),
        allPassed);

    // Test 8: Minimum body-size enforcement.
    check(
        "Small bodies rejected",
        !compareBodies(smallFirst, smallSecond, match) &&
            !compareBodies(original, smallFirst, match) &&
            !compareBodies(smallFirst, original, match),
        allPassed);

    // Test 9: Invalid region boundaries.
    const CodeRegion emptyRegion{0, 0};
    const CodeRegion reversedRegion{5, 2};

    const CodeRegion outOfBounds{
        0, original.tokens.size() + 1};

    check(
        "Invalid regions rejected",
        !areType3BodyCandidates(
            original.tokens, emptyRegion,
            modified.tokens, modified.region,
            match) &&
            !areType3BodyCandidates(
                original.tokens, reversedRegion,
                modified.tokens, modified.region,
                match) &&
            !areType3BodyCandidates(
                original.tokens, outOfBounds,
                modified.tokens, modified.region,
                match) &&
            !areType3BodyCandidates(
                original.tokens, original.region,
                modified.tokens,
                CodeRegion{0, modified.tokens.size() + 1},
                match),
        allPassed);

    // Test 10: Failed comparisons clear stale match data.
    const bool populated =
        compareBodies(original, modified, match);

    const bool subsequentlyRejected =
        !compareBodies(original, original, match);

    check(
        "Rejected match clears previous result",
        populated &&
            subsequentlyRejected &&
            match.firstTokenCount == 0 &&
            match.secondTokenCount == 0 &&
            match.firstRegion.beginTokenIndex == 0 &&
            match.firstRegion.endTokenIndex == 0 &&
            match.secondRegion.beginTokenIndex == 0 &&
            match.secondRegion.endTokenIndex == 0 &&
            match.lcsSimilarity == 0.0 &&
            match.editSimilarity == 0.0 &&
            match.jaccardSimilarity == 0.0,
        allPassed);

    // Test 11: LCS threshold enforcement.
    Type3Config strictLcs;

    strictLcs.minimumLcsSimilarity = 1.0;

    check(
        "LCS threshold enforced",
        !compareBodies(
            original, modified, match, strictLcs),
        allPassed);

    // Test 12: Jaccard threshold enforcement.
    Type3Config strictJaccard;

    strictJaccard.minimumJaccardSimilarity = 1.0;

    check(
        "Jaccard threshold enforced",
        !compareBodies(
            original, modified, match, strictJaccard),
        allPassed);

    // Test 13: Scores exactly equal to thresholds pass.
    Type3Config exactThresholds;

    exactThresholds.minimumLcsSimilarity =
        positiveMatch.lcsSimilarity;

    exactThresholds.minimumJaccardSimilarity =
        positiveMatch.jaccardSimilarity;

    check(
        "Exact threshold equality accepted",
        positiveAccepted &&
            compareBodies(
                original, modified, match, exactThresholds),
        allPassed);

    // Test 14: Alternative V1 configuration.
    Type3Config alternative;

    alternative.kGramSize = 3;
    alternative.minimumJaccardSimilarity = 0.60;

    check(
        "Alternative configuration supported",
        compareBodies(
            original, modified, match, alternative) &&
            approximatelyEqual(
                match.jaccardSimilarity, 30.0 / 41.0),
        allPassed);

    // Test 15: Reject zero K-gram size.
    Type3Config invalidK;

    invalidK.kGramSize = 0;

    check(
        "Zero K-gram size rejected",
        !isValidType3Config(invalidK) &&
            rejectsInvalidConfiguration(
                original, modified, invalidK),
        allPassed);

    // Test 16: Minimum size cannot be smaller than k.
    Type3Config invalidMinimum;

    invalidMinimum.minimumBodyTokens = 3;
    invalidMinimum.kGramSize = 4;

    check(
        "Invalid minimum body size rejected",
        !isValidType3Config(invalidMinimum) &&
            rejectsInvalidConfiguration(
                original, modified, invalidMinimum),
        allPassed);

    // Test 17: Invalid similarity thresholds.
    Type3Config invalidLcs;
    Type3Config invalidJaccard;
    Type3Config invalidNaN;
    Type3Config invalidInfinity;

    invalidLcs.minimumLcsSimilarity = 1.1;
    invalidJaccard.minimumJaccardSimilarity = -0.1;

    invalidNaN.minimumLcsSimilarity =
        std::numeric_limits<double>::quiet_NaN();

    invalidInfinity.minimumJaccardSimilarity =
        std::numeric_limits<double>::infinity();

    check(
        "Invalid similarity thresholds rejected",
        !isValidType3Config(invalidLcs) &&
            !isValidType3Config(invalidJaccard) &&
            !isValidType3Config(invalidNaN) &&
            !isValidType3Config(invalidInfinity) &&
            rejectsInvalidConfiguration(
                original, modified, invalidLcs) &&
            rejectsInvalidConfiguration(
                original, modified, invalidJaccard) &&
            rejectsInvalidConfiguration(
                original, modified, invalidNaN) &&
            rejectsInvalidConfiguration(
                original, modified, invalidInfinity),
        allPassed);

    // Test 18: Invalid normalization enumeration.
    Type3Config invalidMode;

    invalidMode.normalizationMode =
        static_cast<NormalizationMode>(999);

    check(
        "Invalid normalization mode rejected",
        !isValidType3Config(invalidMode) &&
            rejectsInvalidConfiguration(
                original, modified, invalidMode),
        allPassed);

    // Test 19: Compare multiple function bodies.
    const std::vector<Token> combinedTokens =
        tokenize(removeComments(
            originalSource + modifiedSource));

    const std::vector<CodeRegion> combinedRegions =
        findFunctionBodyRegions(combinedTokens);

    const std::vector<Type3BodyMatch> matches =
        findType3BodyMatches(
            combinedTokens,
            combinedRegions,
            original.tokens,
            {original.region});

    check(
        "Multiple body matching and earlier-type exclusion",
        combinedRegions.size() == 2 &&
            matches.size() == 1 &&
            matches[0].firstRegion.beginTokenIndex ==
                combinedRegions[1].beginTokenIndex &&
            matches[0].firstRegion.endTokenIndex ==
                combinedRegions[1].endTokenIndex &&
            matches[0].secondRegion.beginTokenIndex ==
                original.region.beginTokenIndex &&
            matches[0].secondRegion.endTokenIndex ==
                original.region.endTokenIndex,
        allPassed);

    // Test 20: Empty collections and configuration validation.
    bool invalidCollectionConfigRejected = false;

    try
    {
        findType3BodyMatches(
            original.tokens, {},
            modified.tokens, {},
            invalidK);
    }
    catch (const std::invalid_argument &)
    {
        invalidCollectionConfigRejected = true;
    }

    check(
        "Empty region collections handled",
        findType3BodyMatches(
            original.tokens, {},
            modified.tokens, {modified.region})
                .empty() &&
            findType3BodyMatches(
                original.tokens, {original.region},
                modified.tokens, {})
                .empty() &&
            invalidCollectionConfigRejected,
        allPassed);

    return allPassed ? 0 : 1;
}
