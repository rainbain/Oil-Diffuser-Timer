/**
 * @file flash.h
 * @brief CH32V2 Flash Hardare Definitions
 *
 * CH32V2 Flash Hardare Definitions
 *
 * @author Samuel Fitzsimons (rainbain)
 * @date 2025
 * @license GPLv2 (see LICENSE file)
 */

#pragma once

#include <stdint.h>

#define FLASH_BASE 0x40022004

typedef struct {
    volatile uint32_t KEYR;
    volatile uint32_t OBKEYR;
    volatile uint32_t STATR;
    volatile uint32_t CTLR;
    volatile uint32_t ADDR;
    volatile uint32_t unused;
    volatile uint32_t OBR;
    volatile uint32_t WPR;
    volatile uint32_t MODEKEYR;
} FLASH_TypeDef;

#define FLASH ((FLASH_TypeDef *) FLASH_BASE)