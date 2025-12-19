/**
 * @file atdm.h
 * @brief CH32V2 Advanced Timer Hardware
 *
 * Hardware definitions for the CH32V2 advanced timer.
 *
 * @author Samuel Fitzsimons (rainbain)
 * @date 2025
 * @license GPLv2 (see LICENSE file)
 */

#pragma once

#include <stdint.h>

#define TIM1_BASE  0x40012C00
#define TIM8_BASE  0x40013400
#define TIM9_BASE  0x40014C00
#define TIM10_BASE 0x40015000

typedef struct {
    volatile uint32_t CTLR1;
    volatile uint32_t CTLR2;
    volatile uint32_t SMCFGR;
    volatile uint32_t DMAINTENR;
    volatile uint32_t INTFR;
    volatile uint32_t SWEVGR;
    volatile uint32_t CHCTLR1;
    volatile uint32_t CHCTLR2;
    volatile uint32_t CCER;
    volatile uint32_t CNT;
    volatile uint32_t PSC;
    volatile uint32_t ATRLR;
    volatile uint32_t RPTCR;
    volatile uint32_t CH1CVR;
    volatile uint32_t CH2CVR;
    volatile uint32_t CH3CVR;
    volatile uint32_t CH4CVR;
    volatile uint32_t BDTR;
    volatile uint32_t DMACFGR;
    volatile uint32_t DMAADR;
    volatile uint32_t AUX;
} ADTM_TypeDef;

#define TIM1  ((ADTM_TypeDef *) TIM1_BASE)
#define TIM8  ((ADTM_TypeDef *) TIM8_BASE)
#define TIM9  ((ADTM_TypeDef *) TIM9_BASE)
#define TIM10 ((ADTM_TypeDef *) TIM10_BASE)