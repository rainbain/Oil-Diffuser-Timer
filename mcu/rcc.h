/**
 * @file rcc.h
 * @brief CH32V2 RCC Hardare Definitions
 *
 * CH32V2 RCC Hardare Definitions
 *
 * @author Samuel Fitzsimons (rainbain)
 * @date 2025
 * @license GPLv2 (see LICENSE file)
 */

#pragma once

#include <stdint.h>

#define RCC_BASE 0x40021000

typedef struct {
    volatile uint32_t CTLR;      // Clock control register 
    volatile uint32_t CFGR0;     // Clock configuration register 0
    volatile uint32_t INTR;      // Clock interrupt register
    volatile uint32_t APB2PRSTR; // PB2 peripheral reset register
    volatile uint32_t APB1PRSTR; // PB1 peripheral reset register 
    volatile uint32_t AHBPCENR;  // HB peripheral clock enable register
    volatile uint32_t APB2PCENR; // PB2 peripheral clock enable register
    volatile uint32_t APB1PCENR; // PB1 peripheral clock enable register
    volatile uint32_t BDCTLR;    // Backup domain control register
    volatile uint32_t RSTSCKR;   // Control/status register 
    volatile uint32_t AHBRSTR;   // HB peripheral reset register 
    volatile uint32_t CFGR2;     // Clock configuration register 2
} RCC_TypeDef;

#define RCC ((RCC_TypeDef *) RCC_BASE)