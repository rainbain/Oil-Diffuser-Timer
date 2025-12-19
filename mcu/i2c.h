/**
 * @file i2c.h
 * @brief CH32V2 I2C Hardare Definitions
 *
 * CH32V2 I2C Hardare Definitions
 *
 * @author Samuel Fitzsimons (rainbain)
 * @date 2025
 * @license GPLv2 (see LICENSE file)
 */

#pragma once

#include <stdint.h>

#define I2C1_BASE 0x40005400
#define I2C2_BASE 0x40005800

typedef struct {
    volatile uint32_t CTLR1;
    volatile uint32_t CTLR2;
    volatile uint32_t OADDR1;
    volatile uint32_t OADDR2;
    volatile uint32_t DATAR;
    volatile uint32_t STAR1;
    volatile uint32_t STAR2;
    volatile uint32_t CKCFGR;
    volatile uint32_t RTR;
} I2C_TypeDef;

#define I2C1 ((I2C_TypeDef *) I2C1_BASE)
#define I2C2 ((I2C_TypeDef *) I2C2_BASE)