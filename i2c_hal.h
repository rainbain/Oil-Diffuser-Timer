/**
 * @file i2c_hal.h
 * @brief CH32V02 I2C HAL Library
 *
 * This is a minimal, maybe broken HAL library
 * for my oil diffuser. It gets the job done.
 *
 * @author Samuel Fitzsimons (rainbain)
 * @date 2025
 * @license GPLv2 (see LICENSE file)
 */

#pragma once

#include <stdint.h>
#include <stdbool.h>

extern void i2c_initialize();

extern bool i2c_write(uint8_t addr, uint8_t* data, uint8_t len);
extern bool i2c_read(uint8_t addr, uint8_t *data, uint8_t len);
extern bool i2c_write_read(uint8_t addr, uint8_t reg, uint8_t *data, uint8_t len);