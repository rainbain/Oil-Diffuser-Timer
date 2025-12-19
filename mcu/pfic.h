/**
 * @file pfic.h
 * @brief CH32V2 PFIC Hardare Definitions
 *
 * CH32V2 PFIC Hardare Definitions
 *
 * @author Samuel Fitzsimons (rainbain)
 * @date 2025
 * @license GPLv2 (see LICENSE file)
 */

#pragma once

#include <stdint.h>

#define PFIC_BASE 0xE000E000

typedef struct {
    volatile uint32_t ISR[8];          // 0xE000E000
    volatile uint32_t IPR[8];          // 0xE000E020
    volatile uint32_t ITHRESDR;        // 0xE000E040
    volatile uint32_t unused_1;        // 0xE000E044

    volatile uint32_t CFGR;            // 0xE000E048
    volatile uint32_t GISR;            // 0xE000E04C
    volatile uint32_t unused_2[4];     // 0xE000E050

    volatile uint32_t VTFADDRR[4];     // 0xE000E060
    volatile uint32_t unused_3[36];    // 0xE000E070

    volatile uint32_t IENR[8];         // 0xE000E100
    volatile uint32_t unused_4[24];    // 0xE000E120

    volatile uint32_t IRER[8];         // 0xE000E180
    volatile uint32_t unused_5[24];    // 0xE000E1A0

    volatile uint32_t IPSR[8];         // 0xE000E200
    volatile uint32_t unused_6[24];    // 0xE000E220

    volatile uint32_t IPRR[8];         // 0xE000E280
    volatile uint32_t unused_7[24];    // 0xE000E2A0

    volatile uint32_t IACTR[8];        // 0xE000E300
    volatile uint32_t unused_8[56];    // 0xE000E320

    volatile uint32_t PFIC_IPRIOR[16]; // 0xE000E400
    volatile uint32_t unused_9[564];   // 0xE000E440

    volatile uint32_t SCTLR;           // 0xE000ED10
} PFIC_TypeDef;

#define PFIC ((PFIC_TypeDef *) PFIC_BASE)