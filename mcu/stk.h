/**
 * @file stk.h
 * @brief CH32V2 STK Hardare Definitions
 *
 * CH32V2 STK Hardare Definitions
 *
 * @author Samuel Fitzsimons (rainbain)
 * @date 2025
 * @license GPLv2 (see LICENSE file)
 */

#pragma once

#include <stdint.h>

#define STK_BASE 0xE000F000

typedef struct {
    volatile uint32_t CTLR;  // System count control register
    volatile uint32_t SR;    // System count status register
    volatile uint32_t CNTL;  // System counter low register
    volatile uint32_t CNTH;  // System counter high register
    volatile uint32_t CMPLR; // System count comparison value low register 
    volatile uint32_t CMPHR; // System count comparison value high register
} STK_TypeDef;

#define STK ((STK_TypeDef *) STK_BASE)