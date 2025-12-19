/**
 * @file config.h
 * @brief Oil Diffuser Configuration Code
 *
 * Oil Diffuser Configuration Code
 * Stores the config in a 256 byte flash page.
 *
 * @author Samuel Fitzsimons (rainbain)
 * @date 2025
 * @license GPLv2 (see LICENSE file)
 */

#pragma once

#include "time_sys.h"
#include "system.h"
#include "calendar.h"

// Config data structure stored in flash.
typedef struct {
    uint8_t dst; // Current daylight savings time settings.
    uint8_t neopixel_mode; // Default background neopixel mode.
    calender_rule_t calendar[CALENDER_RULE_COUNT];
} config_data_t;

// Padded data structure to take up the whole flash page.
typedef struct {
    config_data_t data;
    uint8_t unused[256 - sizeof(config_data_t)];
} config_data_padded_t;

// The constant version stored in flash,
// The temporary view of it in ram
extern const config_data_padded_t __attribute__((aligned(256))) config_flash;
extern config_data_padded_t config_ram;

// Copys the flash from FLASH to RAM
extern void config_load();

// Saves the config from RAM to FLASH, then reloads it
extern void config_save();