/**
 * @file calendar.h
 * @brief Oil Diffuser Calender Code
 *
 * Oil Diffuser Calender Code
 *
 * @author Samuel Fitzsimons (rainbain)
 * @date 2025
 * @license GPLv2 (see LICENSE file)
 */

#pragma once

#include <stdint.h>

// This line was breaking VS Code, so I had it ignore it.
#ifdef __GNUC__
#define PACKED __attribute__((packed))
#else
#define PACKED
#endif

#define CALENDER_RULE_COUNT 12

// This defines a calender rule
// stored in flash.
typedef struct {
    char name[14];
    uint16_t start_second_high;

    struct {
        uint32_t start_second_low : 1;
        uint32_t enabled : 1;
        uint32_t run_time : 6;
        uint32_t neopixel_mode : 2;
        uint32_t diffuser_light_mode : 3;
        uint32_t days_of_week : 7;
        uint32_t months : 12;
    } flags;
} calender_rule_t;

// Called from console for the calender command
extern void cmd_calendar(int argc, char **argv);

// Initializes the calender
extern void calender_initialize();

// Updates the calender, pulling in any new events.
extern void calendar_update();