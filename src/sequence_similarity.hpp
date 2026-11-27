#pragma once

#include <cstddef>
#include "token_normalization.hpp"

std::size_t calculateLcsLength(
    const NormalizedTokenSequence &first,
    const NormalizedTokenSequence &second);

double calculateLcsSimilarity(
    const NormalizedTokenSequence &first,
    const NormalizedTokenSequence &second);