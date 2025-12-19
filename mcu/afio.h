/**
 * @file afio.h
 * @brief CH32V2 Alternate IO Functions Controller.
 *
 * Hardware definitions for the CH32V2 alternate IO functions controller.
 *
 * @author Samuel Fitzsimons (rainbain)
 * @date 2025
 * @license GPLv2 (see LICENSE file)
 */

#pragma once

#include <stdint.h>

#define AFIO_BASE  0x40010000

typedef struct {
    volatile uint32_t ECR;
    volatile uint32_t PCFR1;
    volatile uint32_t EXTICR1;
    volatile uint32_t EXTICR2;
    volatile uint32_t EXTICR3;
    volatile uint32_t EXTICR4;
    volatile uint32_t reserved;
    volatile uint32_t PCFR2;
} AFIO_TypeDef;

#define AFIO  ((AFIO_TypeDef *) AFIO_BASE)