/* SPDX-License-Identifier: LicenseRef-NEXORA-Evaluation-1.0 */
/* Synthetic sparse sensor-status patterns; labels are application supplied. */
#include "combinatorial_memory.h"
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>

int main(void) {
    union { long double ld; void *ptr; uint64_t u64; unsigned int ui; unsigned char bytes[65536]; } arena;
    const cm_config config = {64u, 0u, 64u, 16u, 2u, 12u, 1u, 4u};
    const uint8_t normal[8] = {0x05u, 0u, 0u, 0u, 0u, 0u, 0u, 0u};
    const uint8_t query[8]  = {0x07u, 0u, 0u, 0u, 0u, 0u, 0u, 0u};
    cm_context *memory = NULL;
    cm_result result;
    size_t need, alignment;
    if (cm_memory_requirements(&config, &need, &alignment) != CM_OK ||
        need > sizeof arena.bytes || (uintptr_t)arena.bytes % alignment != 0u) return 1;
    if (cm_init(&memory, arena.bytes, sizeof arena.bytes, &config) != CM_OK) return 2;
    if (cm_train(memory, normal, sizeof normal, 0u) != CM_OK) return 3;
    if (cm_classify(memory, query, sizeof query, &result) != CM_OK) return 4;
    printf("synthetic sensor class=%u Hamming-distance=%u\n",
           (unsigned)result.label, (unsigned)result.distance);
    return 0;
}
