# CloneScope Phase 6 - Type-3 Clone Detection

## 1. Objective

Phase 6 extends CloneScope from exact and identifier-renamed
function-body matching to restricted near-miss candidate detection.

The objective is to report explainable source-code similarity
evidence for instructors, not to infer plagiarism or authorship.

The production application processes Type-1, Type-2-only and
Type-3-only candidates together with source statistics and
historical stylometric findings.

## 2. Function-body comparison model

A token has a type, lexeme, source line and source column.

A CodeRegion describes a half-open token interval:

    [beginTokenIndex, endTokenIndex)

The supported function-body interval includes its outer braces
and excludes the function signature.

Comments are removed through the existing preprocessing module.
Tokens retain source locations for subsequent evidence reporting.

Type-1 requires identical token types and lexemes.

Restricted Type-2 permits consistent, bijective identifier
renaming while preserving non-identifier token lexemes.

Type-3 examines remaining eligible body pairs using normalized
token-sequence similarity.

The three candidate classes are mutually exclusive for each
body pair, not necessarily for each file or student pair.

## 3. Configurable token normalization

Source module:

- src/token_normalization.hpp
- src/token_normalization.cpp

Supported modes:

| Mode | Behavior |
| --- | --- |
| Raw | Retains token types and lexemes |
| IdentifierPlaceholder | Replaces identifier lexemes with a common placeholder |
| CanonicalIdentifier | Assigns identifiers consistent labels in first-occurrence order |

The original source tokens remain unchanged.

Keywords, operators, punctuation and literals retain their
original token types and lexemes.

NormalizedToken equality compares both token type and normalized
lexeme.

NormalizedTokenSequence stores a sequence of normalized tokens.

normalizeTokenRegion validates the region, clears the destination
sequence and constructs the normalized representation.

IdentifierPlaceholder is the production mode. It tolerates
identifier-renaming differences but loses distinctions between
different identifier identities.

CanonicalIdentifier preserves repeated-identifier relationships,
but insertion of new identifiers can shift the numbering of
later identifiers. This affected some calibration examples.

Neither mode performs scope-aware identifier binding.

## 4. Longest Common Subsequence similarity

Source module:

- src/sequence_similarity.hpp
- src/sequence_similarity.cpp

For normalized sequences A and B of lengths m and n,
let L be their longest common subsequence length.

The LCS recurrence is:

    L[i][j] = 1 + L[i-1][j-1]       if A[i-1] == B[j-1]

    L[i][j] = max(L[i-1][j],
                  L[i][j-1])       otherwise

Boundary conditions:

    L[0][j] = 0
    L[i][0] = 0

Normalized similarity:

    S_LCS = 2L / (m + n)

Both empty sequences have similarity 1.
Exactly one empty sequence gives similarity 0.

The implementation stores two dynamic-programming rows and
uses the shorter sequence for the column dimension.

Time complexity: O(mn).
Auxiliary DP space complexity: O(min(m,n)).

Relevant public functions:

- calculateLcsLength
- calculateLcsSimilarity

LCS captures token-order preservation despite inserted or
deleted tokens.

## 5. Levenshtein edit similarity

The edit-distance algorithm determines the minimum number of
unit-cost insertions, deletions and substitutions needed to
transform one normalized sequence into another.

Let D[i][j] represent the minimum distance for two prefixes.

    D[0][j] = j
    D[i][0] = i

    D[i][j] = min(
        D[i-1][j] + 1,
        D[i][j-1] + 1,
        D[i-1][j-1] + substitutionCost
    )

The substitution cost is 0 for equal normalized tokens and
1 otherwise.

Normalized similarity:

    S_Edit = 1 - D / max(m,n)

Both empty sequences have similarity 1.
Exactly one empty sequence gives similarity 0.

Time complexity: O(mn).
Auxiliary DP space complexity: O(min(m,n)).

Relevant public functions:

- calculateEditDistance
- calculateEditSimilarity

Edit similarity is supporting evidence in the production
configuration. It is not an acceptance threshold.

## 6. K-gram Jaccard similarity

A K-gram is a contiguous subsequence of k normalized tokens.

For a sequence of length n, there are n-k+1 sliding windows
when n is at least k.

The implementation constructs sets of distinct K-grams.

If G(A) and G(B) are the two sets:

    J(A,B) = |G(A) intersection G(B)|
             / |G(A) union G(B)|

Duplicate K-grams are eliminated.

KGramHash combines token types and lexemes to support
hash-based set membership. Exact equality distinguishes
different K-grams even when hashes collide.

The implementation constructs each window explicitly rather
than using a rolling hash.

Expected time and storage for K-gram construction are
O(k(m+n)), assuming bounded token sizes and ordinary hash
table behavior.

A zero K-gram length is invalid.

Both empty sequences return similarity 1. Otherwise, a
sequence shorter than k results in similarity 0.

Relevant public function:

- calculateJaccardSimilarity

K-gram Jaccard measures local contiguous token-pattern overlap.
It complements the global order-sensitive LCS measurement.

## 7. Production Type-3 matcher

Source module:

- src/type3_clone.hpp
- src/type3_clone.cpp

Public types:

- Type3Config
- Type3BodyMatch

Public functions:

- isValidType3Config
- areType3BodyCandidates
- findType3BodyMatches

Default production configuration, designated V2:

| Parameter | Value |
| --- | --- |
| normalizationMode | IdentifierPlaceholder |
| minimumBodyTokens | 20 |
| kGramSize | 4 |
| minimumLcsSimilarity | 0.80 |
| minimumJaccardSimilarity | 0.55 |

Matching procedure:

1. Validate the configuration.
2. Validate both body regions.
3. Reject bodies below the minimum token count.
4. Exclude Type-1 matches using original tokens.
5. Exclude Type-2 matches using original tokens.
6. Normalize the body tokens.
7. Calculate LCS similarity and reject if below threshold.
8. Calculate K-gram Jaccard and reject if below threshold.
9. Calculate edit similarity for accepted pairs.
10. Return the body locations, token counts and similarities.

Equality with an acceptance threshold is permitted.

The production decision is:

    Type3 = eligible AND not Type1 AND not Type2
            AND LCS >= 0.80 AND Jaccard >= 0.55

Invalid configurations are rejected. Failed pair comparisons
clear previous match evidence.

The list-level matcher compares eligible function-body
combinations between two distinct source files.

Earlier-type exclusion is applied per body pair, rather than
excluding an entire file pair.

## 8. Reporting integration

CloneCandidateKind supports:

- Type1
- Type2Only
- Type3Only

Type3SimilarityEvidence stores both body-token counts and
the three similarity measurements.

CloneSummaryEntry stores candidate category, paths, line
ranges and optional Type-3 evidence.

appendCloneSummaryEntry validates region and evidence
consistency. When path ordering is reversed, the corresponding
locations and token counts are reversed together.

AnalysisReport aggregates source statistics, candidate
records, student findings and the optional Type-3 configuration.

HumanReviewIndicators groups each student with a set of
distinct reported reasons.

The console and both serializers consume the same completed
analysis data rather than performing separate detection.

JSON format version 2 includes the Type-3 configuration and
candidate similarity evidence.

Earlier candidate categories have null JSON similarity
evidence and empty corresponding CSV fields.

## 9. Initial similarity calibration

Experiment:

    tests/type3_similarity_experiment.cpp

Twelve controlled body pairs were measured under all three
normalization modes, producing 36 CSV rows.

The cases included earlier-type controls, near-miss
transformations, negative comparisons and a short-body case.

Jaccard measurements used K-gram lengths from 2 through 5.

Two configurations were carried forward:

| Parameter | V1 | V2 |
| --- | --- | --- |
| Normalization | Placeholder | Placeholder |
| Minimum tokens | 20 | 20 |
| LCS threshold | 0.80 | 0.80 |
| K-gram length | 3 | 4 |
| Jaccard threshold | 0.60 | 0.55 |

Both configurations detected all five principal positive
cases and rejected all four principal negative cases.

Earlier-type controls and the short-body boundary case
were excluded from those principal metrics.

## 10. Separate configuration evaluation

Experiment:

    tests/type3_configuration_evaluation.cpp

Fifteen separate cases were measured.

The principal evaluation included six positive and five
negative comparisons.

Both configurations produced:

    TP = 6
    TN = 4
    FP = 1
    FN = 0

| Metric | Value |
| --- | ---: |
| Precision | 85.71% |
| Recall | 100% |
| Accuracy | 90.91% |
| F1-score | 92.31% |

The maximum-versus-minimum negative example was accepted
because its normalized syntactic structure was highly similar.

This is a false positive against the authored experimental
label, not evidence of copying.

V2 was selected because it provided wider observed Jaccard
threshold margins among detected positives and correctly
rejected principal negatives.

The false-positive case was retained in performance metrics.

The calibration and evaluation experiments were used during
development and configuration selection. Neither constitutes
a completely independent final benchmark.

A shared experimental consistency helper verified production
matcher decisions against the experimental acceptance rules.

There were 54 configuration-case consistency comparisons
across the two experiments.

## 11. Original classroom regression

Dataset:

    tests/fixtures/cohort22

This original synthetic classroom fixture was preserved.

The Type-3-enabled application produced:

| Measurement | Result |
| --- | ---: |
| Students | 22 |
| Source files | 66 |
| File pairs | 2145 |
| Type-1 candidates | 10 |
| Type-2-only candidates | 10 |
| Type-3-only candidates | 1749 |
| Total candidates | 1769 |
| Naming deviations | 3 |
| Commenting deviations | 3 |
| Students with review indicators | 22 |

The recorded elapsed time was 26.3973233 seconds.

Many original submissions were constructed from recurring
implementation templates with small differences in numeric
literals and identifier names.

This produced substantial structural similarity after
Type-3 analysis was introduced.

Retrospective threshold filtering gave:

| LCS threshold | Jaccard threshold | Retained Type-3 candidates |
| ---: | ---: | ---: |
| 0.80 | 0.55 | 1749 |
| 0.85 | 0.60 | 1456 |
| 0.85 | 0.70 | 1456 |
| 0.90 | 0.65 | 1456 |
| 0.90 | 0.75 | 1401 |
| 0.95 | 0.80 | 1291 |
| 0.95 | 0.90 | 816 |

All 22 students remained involved at every tested threshold
combination.

These measurements filter previously reported candidates.
They do not establish accuracy at alternative thresholds.

No complete Type-3 ground truth exists for the original
classroom fixture.

## 12. Combined classroom dataset

Dataset:

    tests/fixtures/classroom22_combined

The primary demonstration dataset combines all three clone
categories and historical stylometric scenarios.

It was derived from the original fixture while preserving
the original fixture itself.

Eight function bodies were modified across three copied files:

- student03/assignment1.cpp
- student06/assignment2.cpp
- student07/assignment3.cpp

Four controlled near-miss relationships and four alternative
implementation controls were documented before analysis.

The remaining 63 source files were preserved.

The original Type-1 group comprises students 01, 02, 17,
18 and 19, using the prime-checking function in assignment3.cpp.

The original Type-2 group comprises students 05, 11, 12,
13 and 14, using the Fibonacci function in assignment3.cpp.

Each group contains ten deliberately injected pairwise
relationships. All twenty were retained in the combined run.

## 13. Controlled Type-3 case results

| Case | Reference | Modified | Transformation |
| --- | --- | --- | --- |
| P01 | student01/assignment1.cpp | student03/assignment1.cpp | Factorial insertion |
| P02 | student04/assignment2.cpp | student06/assignment2.cpp | Selection-sort deletion |
| P03 | student03/assignment3.cpp | student07/assignment3.cpp | Prime-check substitution |
| P04 | student03/assignment3.cpp | student07/assignment3.cpp | Complex-addition mixed modification |
| N01 | student01/assignment1.cpp | student03/assignment1.cpp | Alternative GCD |
| N02 | student01/assignment1.cpp | student03/assignment1.cpp | Alternative palindrome |
| N03 | student04/assignment2.cpp | student06/assignment2.cpp | Binary lifting |
| N04 | student03/assignment3.cpp | student07/assignment3.cpp | Array-based Fibonacci |

All scores below were calculated by a diagnostic program
using the production similarity functions.

For rejected candidates, the scores come from diagnostic
evaluation, not from normal application candidate records.

| Case | Tokens A | Tokens B | LCS | Edit | Jaccard | Outcome |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| P01 | 72 | 83 | 0.929032 | 0.867470 | 0.864865 | TP |
| P02 | 116 | 108 | 0.964286 | 0.931034 | 0.903226 | TP |
| P03 | 103 | 105 | 0.980769 | 0.971429 | 0.876543 | TP |
| P04 | 86 | 95 | 0.861878 | 0.821053 | 0.447761 | FN |
| N01 | 76 | 106 | 0.516484 | 0.377358 | 0.088710 | TN |
| N02 | 74 | 91 | 0.666667 | 0.527473 | 0.256410 | TN |
| N03 | 103 | 116 | 0.602740 | 0.456897 | 0.236111 | TN |
| N04 | 111 | 91 | 0.584158 | 0.450450 | 0.147651 | TN |

P04 passed LCS but failed Jaccard.

Its LCS length was 78 tokens and its Levenshtein edit
distance was 17 operations.

    LCS = 156 / 181 = 0.861878...

    Edit = 1 - 17 / 95 = 0.821052...

The Jaccard score was approximately 0.447761, below 0.55.

The inserted constant declaration, repeated literal
substitutions and conditional modifications affected local
four-token patterns despite high global similarity.

The production threshold was not lowered to recover this
single case.

All four negative controls failed the LCS threshold.

The diagnostic classifications agreed with the actual
application report for all eight comparisons.

## 14. Classroom labeled-case performance

    TP = 3
    TN = 4
    FP = 0
    FN = 1

    Precision   = TP / (TP + FP)
    Recall      = TP / (TP + FN)
    Accuracy    = (TP + TN) / (TP + TN + FP + FN)
    F1          = 2TP / (2TP + FP + FN)
    Specificity = TN / (TN + FP)

| Metric | Value |
| --- | ---: |
| Precision | 100% |
| Recall | 75% |
| Accuracy | 87.5% |
| F1-score | 85.71% |
| Specificity | 100% |

These metrics describe eight labeled synthetic body pairs,
not all possible comparisons across the classroom.

The alternative implementations were deliberately authored
controls rather than independently collected student work.

Unlabeled candidate relationships cannot automatically
be counted as false positives or true positives.

## 15. Classroom comparison

| Measurement | Original | Combined |
| --- | ---: | ---: |
| Student folders | 22 | 22 |
| Source files | 66 | 66 |
| File pairs | 2145 | 2145 |
| Total source lines | 6973 | 7005 |
| Blank lines | 242 | 269 |
| Tokens | 30995 | 31049 |
| Function bodies | 242 | 242 |
| Type-1 candidates | 10 | 10 |
| Type-2-only candidates | 10 | 10 |
| Type-3-only candidates | 1749 | 1687 |
| Total candidates | 1769 | 1707 |
| Naming deviations | 3 | 3 |
| Commenting deviations | 3 | 3 |
| Naming histories evaluable | 21 | 21 |
| Commenting histories evaluable | 21 | 19 |
| Students with review indicators | 22 | 22 |
| Recorded elapsed seconds | 26.3973233 | 25.5389617 |

The net Type-3 candidate count decreased by 62.

This reduction cannot be interpreted as 62 eliminated
false positives because complete labels are unavailable.

Combined Type-3 candidate distribution:

- Assignment 1: 541
- Assignment 2: 551
- Assignment 3: 595

Naming deviations:

- student01
- student05
- student09

Commenting deviations:

- student05
- student09
- student20

Naming history not evaluable:

- student15

Commenting histories not evaluable:

- student03
- student06
- student15

The fixture modifications affected historical commenting
evidence for students 03 and 06.

## 16. Regression testing

Verified local results:

- 22 reusable production modules compiled successfully.
- All 37 smoke-test programs compiled and passed.
- Both standalone similarity experiments passed.
- All 51 experiment CSV rows were reproduced identically.
- Complete production application build passed.
- All 13 application integration assertions passed.
- All four external JSON parser scenarios passed.

The controlled application fixture is:

    tests/fixtures/type3/application_four

It contains four students, four source files and six file
pairs.

Expected and observed candidate counts:

- Type-1: 1
- Type-2-only: 2
- Type-3-only: 3
- Total: 6

The Type-3 relationships have LCS 0.90, edit similarity
0.818182 and Jaccard similarity 0.674419.

Integration checks verify exact candidate relationships,
source locations, evidence, report agreement, review
reasons and non-evaluable historical findings.

The external JSON parser scenarios cover full, empty,
alternative-configuration and legacy earlier-type reports.

The recorded module regression and application rebuild
took 74.8646633 seconds.

These are local test results, not automated CI results.

## 17. Reproducing the module regression

Execute from the repository root in Windows PowerShell:

```powershell
& {
    $ErrorActionPreference = "Stop"

    $build = ".\clonescope_reports\regression"
    New-Item $build -ItemType Directory -Force | Out-Null

    $modules = @(
        Get-ChildItem .\src -File -Filter *.cpp |
        Where-Object {
            $_.Name -notin @("main.cpp", "application.cpp")
        }
    )

    $objects = @(
        foreach ($module in $modules) {
            $object = Join-Path $build ($module.BaseName + ".o")

            g++ -std=c++17 -Wall -Wextra -pedantic -I .\src -c $module.FullName -o $object

            if ($LASTEXITCODE -ne 0) {
                throw "Module compilation failed: $($module.Name)"
            }

            $object
        }
    )

    $tests = @(Get-ChildItem .\tests -File -Filter "*_smoke.cpp")

    foreach ($test in $tests) {
        $exe = Join-Path $build ($test.BaseName + ".exe")

        g++ -std=c++17 -Wall -Wextra -pedantic -I .\src $test.FullName $objects -o $exe

        if ($LASTEXITCODE -ne 0) {
            throw "Test compilation failed: $($test.Name)"
        }

        & $exe

        if ($LASTEXITCODE -ne 0) {
            throw "Smoke test failed: $($test.Name)"
        }
    }

    foreach ($name in @(
        "type3_similarity_experiment",
        "type3_configuration_evaluation"
    )) {
        $source = ".\tests\$name.cpp"
        $exe = Join-Path $build "$name.exe"

        g++ -std=c++17 -Wall -Wextra -pedantic -I .\src $source $objects -o $exe

        if ($LASTEXITCODE -ne 0) {
            throw "Experiment compilation failed: $name"
        }

        $output = @(& $exe)

        if ($LASTEXITCODE -ne 0) {
            throw "Experiment execution failed: $name"
        }

        $output | Set-Content (Join-Path $build "$name.csv") -Encoding UTF8
    }

    Write-Host "Smoke tests passed: $($tests.Count)"
    Write-Host "Both similarity experiments passed."
}
```

The script above reproduces module and experiment execution.
The separate application integration verification described
in Section 16 was also performed during development.

## 18. Instructor-facing interpretation

CloneScope provides:

- Candidate category.
- Both student and assignment locations.
- Function-body source line ranges.
- Type-3 token counts.
- LCS, edit and Jaccard similarity evidence.
- Historical naming and commenting findings.
- Student-wise reasons for human review.

The application does not assign guilt or a plagiarism
probability.

Multiple indicators may occur for legitimate reasons,
including standard solutions and assignment scaffolding.

## 19. Limitations and future work

- Heuristic C/C++ tokenization and function recognition.
- No full parser, AST or scope-aware identifier binding.
- Function-body rather than arbitrary fragment detection.
- Exhaustive comparison of discovered source-file pairs.
- Identifier placeholder normalization can overgeneralize.
- High candidate volume on recurring assignment templates.
- Missed mixed transformations under strict local-pattern rules.
- Small synthetic evaluation samples.
- Incomplete classroom-wide ground truth.
- Historical evidence may be insufficient or unstable.
- Verbose terminal output and instructor-review workload.
- Large-scale runtime and memory behavior not benchmarked.
- No automated CI.
- Restricted Type-4 detection remains future work.

Future evaluation should use more diverse, appropriately
authorized submissions and assignment-aware interpretation.

Potential improvements include candidate prioritization,
template-awareness and reduced repeated computation.

Such improvements should be evaluated independently rather
than tuned solely to obtain desirable synthetic results.

## 20. Conclusion

Phase 6 integrates restricted Type-3 near-miss detection
into the existing CloneScope application.

Type-1, Type-2-only, Type-3-only and historical stylometric
analysis now operate together and produce a consolidated
instructor evidence report.

The implemented algorithms and reporting pipeline passed
the recorded regression suite.

The experimental limitations remain visible and are not
concealed by the successful software verification results.

Human review is required.
