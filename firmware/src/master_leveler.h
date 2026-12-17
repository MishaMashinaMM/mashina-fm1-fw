/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef MASHINA_MASTER_LEVELER_H
#define MASHINA_MASTER_LEVELER_H
#include <stdint.h>
enum { LEVELER_OFF, LEVELER_LITE, LEVELER_FULL };
/* UI publishes a byte; only the audio render owner changes gain state. */
static volatile uint8_t master_leveler = LEVELER_FULL;
static inline uint8_t leveler_from_stored(uint8_t v)
{
    return v == 0xA2u ? LEVELER_OFF : v == 0xA3u ? LEVELER_LITE : LEVELER_FULL;
}
static inline uint8_t leveler_to_stored(uint8_t v)
{
    return v == LEVELER_OFF ? 0xA2u : v == LEVELER_LITE ? 0xA3u : 0u;
}
#endif
