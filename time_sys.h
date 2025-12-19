/**
 * @file time_sys.h
 * @brief Oil Diffuser Time System
 *
 * Uses the RTC to deliver time, and provides helper functions
 * for manipulating time.
 *
 * @author Samuel Fitzsimons (rainbain)
 * @date 2025
 * @license GPLv2 (see LICENSE file)
 */
#pragma once

#include <stdint.h>

// This is the time format returned from the RTC
// We will keep it in this format to avoid the complexity
// of converting to and from UTC.
typedef struct {
    uint8_t second;
    uint8_t minute;
    uint8_t hour;
    uint8_t day;
    uint8_t date;
    uint8_t month;
    uint16_t year;
} time_elements_t;

typedef enum {
    DST_NONE = 0,
    DST_US,     // United States / Canada
    DST_EU,     // European Union
    DST_AU,     // Australia (NSW/VIC/TAS)
    DST_INVALID
} dst_rule_t;

// Time command from console
void cmd_time(int argc, char **argv);

// Reads the time from the RTC
void read_time_raw(time_elements_t* time);
void set_time_raw(const time_elements_t* time);

// Apply, undo daylight savings time from a time
void apply_dst(time_elements_t* t);
void remove_dst(time_elements_t* t);

// Reads the current time, applying for DST
void read_time(time_elements_t* time);

uint8_t compute_day_of_week(uint16_t y, uint8_t m, uint8_t d);

// HH:MM:SS to string
void time_hms_to_string(const time_elements_t* t, char* out);

// YYYY-MM-DD HH:MM:SS to string
void time_to_string(const time_elements_t* t, char* out);

// string to HH:MM:SS
int string_to_hms(const char* s, time_elements_t* t);

// string to YYYY-MM-DD HH:MM:SS
int string_to_time(const char* s, time_elements_t* t);

// Daylight savings time setting names
const char* dst_to_string(dst_rule_t dst);
dst_rule_t string_to_dst(const char* string);