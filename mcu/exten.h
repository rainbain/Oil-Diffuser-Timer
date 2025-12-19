/**
 * @file extern.h
 * @brief CH32V2 Exten Hardare Definitions
 *
 * CH32V2 Exten Hardare Definitions
 *
 * @author Samuel Fitzsimons (rainbain)
 * @date 2025
 * @license GPLv2 (see LICENSE file)
 */

#pragma once

#include <stdint.h>

#define EXTEN_BASE  0x40023800

typedef struct {
    volatile uint32_t CTR;  // Configuration extend control register
    volatile uint32_t CTR2; // Configuration extend control register 2
} EXTEN_TypeDef;

#define EXTEN ((EXTEN_TypeDef *) EXTEN_BASE)