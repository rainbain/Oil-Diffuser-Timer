/**
 * @file gpio.h
 * @brief CH32V2 GPIO Hardare Definitions
 *
 * CH32V2 GPIO Hardare Definitions
 *
 * @author Samuel Fitzsimons (rainbain)
 * @date 2025
 * @license GPLv2 (see LICENSE file)
 */

#pragma once

#include <stdint.h>

#define GPIOA_BASE 0x40010800
#define GPIOB_BASE 0x40010C00
#define GPIOC_BASE 0x40011000
#define GPIOD_BASE 0x40011400
#define GPIOE_BASE 0x40011800

typedef struct {
    volatile uint32_t CFGLR; // port configuration register low
    volatile uint32_t CFGHR; // port configuration register high 
    volatile uint32_t INDR;  // port input data register
    volatile uint32_t OUTDR; // port output data register
    volatile uint32_t BSHR;  // port set/reset register
    volatile uint32_t BCR;   // port reset register
    volatile uint32_t LCKR;  // port configuration lock register 
} GPIO_TypeDef;

#define GPIOA ((GPIO_TypeDef *) GPIOA_BASE)
#define GPIOB ((GPIO_TypeDef *) GPIOB_BASE)
#define GPIOC ((GPIO_TypeDef *) GPIOC_BASE)
#define GPIOD ((GPIO_TypeDef *) GPIOD_BASE)
#define GPIOE ((GPIO_TypeDef *) GPIOE_BASE)