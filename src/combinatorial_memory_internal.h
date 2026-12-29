/* SPDX-License-Identifier: LicenseRef-NEXORA-Evaluation-1.0 */
#ifndef COMBINATORIAL_MEMORY_INTERNAL_H
#define COMBINATORIAL_MEMORY_INTERNAL_H

#include <stddef.h>
#include <stdint.h>

/* Shared only with the ESP32 benchmark. Keeping this portable kernel inline
 * lets the core and fair baseline use the same implementation without a
 * function-call penalty in the per-prototype loop. */
static inline unsigned cm_internal_pc8(uint8_t x)
{
    x = (uint8_t)(x - ((x >> 1) & 0x55u));
    x = (uint8_t)((x & 0x33u) + ((x >> 2) & 0x33u));
    return (unsigned)((x + (x >> 4)) & 0x0fu);
}

static inline unsigned cm_internal_popcount32(uint32_t x)
{
    x -= (x >> 1) & 0x55555555u;
    x = (x & 0x33333333u) + ((x >> 2) & 0x33333333u);
    x = (x + (x >> 4)) & 0x0f0f0f0fu;
    x += x >> 8;
    x += x >> 16;
    return (unsigned)(x & 0x3fu);
}

static inline uint32_t cm_internal_hamming_byte(const uint8_t *a,
                                                const uint8_t *b, size_t n)
{
    uint32_t distance = 0;
    size_t i;
    for (i = 0; i < n; ++i)
        distance += cm_internal_pc8((uint8_t)(a[i] ^ b[i]));
    return distance;
}

static inline uint32_t cm_internal_hamming(const uint8_t *a, const uint8_t *b,
                                           size_t n)
{
    uint32_t distance = 0;
    size_t i = 0;
    for (; n - i >= 4u; i += 4u) {
        uint32_t x = (uint32_t)(a[i] ^ b[i]) |
                     ((uint32_t)(a[i + 1u] ^ b[i + 1u]) << 8) |
                     ((uint32_t)(a[i + 2u] ^ b[i + 2u]) << 16) |
                     ((uint32_t)(a[i + 3u] ^ b[i + 3u]) << 24);
        distance += cm_internal_popcount32(x);
    }
    for (; i < n; ++i)
        distance += cm_internal_pc8((uint8_t)(a[i] ^ b[i]));
    return distance;
}

static inline void cm_internal_overlap(const uint8_t *a, const uint8_t *b,
                                       size_t n, uint32_t *intersection,
                                       uint32_t *union_count)
{
    uint32_t both = 0, either = 0;
    size_t i;
    for (i = 0; i < n; ++i) {
        both += cm_internal_pc8((uint8_t)(a[i] & b[i]));
        either += cm_internal_pc8((uint8_t)(a[i] | b[i]));
    }
    *intersection = both;
    *union_count = either;
}

#endif
