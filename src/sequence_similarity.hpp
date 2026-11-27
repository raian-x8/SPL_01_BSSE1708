#pragma once

#include <cstddef>
#include "token_normalization.hpp"

std::size_t calculateLcsLength(
    const NormalizedTokenSequence &first,
    const NormalizedTokenSequence &second);

double calculateLcsSimilarity(
    const NormalizedTokenSequence &first,
    const NormalizedTokenSequence &second);

std::size_t calculateEditDistance(
    const NormalizedTokenSequence &first,
    const NormalizedTokenSequence &second);

double calculateEditSimilarity(
    const NormalizedTokenSequence &first,
    const NormalizedTokenSequence &second);

double calculateJaccardSimilarity(
    const NormalizedTokenSequence &first,
    const NormalizedTokenSequence &second,
    std::size_t k);