/**
 * @file neopixel.h
 * @brief Oil diffuser Neopixel Controller
 *
 * This controls the built in neopixel for viewing and debug.
 * Saddly this is through bit-bang, as the pin is not on a pin
 * that has any PWM able to do it.
 *
 * @author Samuel Fitzsimons (rainbain)
 * @date 2025
 * @license GPLv2 (see LICENSE file)
 */

#pragma once

#include <stdint.h>

typedef enum {
    NEOPIXEL_MODE_NONE,
    NEOPIXEL_MODE_RAINBOW,
    NEOPIXEL_MODE_TRANS,
    NEOPIXEL_MODE_NIGHTLIGHT,
    NEOPIXEL_MODE_COUNT
} neopixel_mode_t;

extern volatile uint8_t neopixel_mode;

extern const char* neopixel_modes[];

// Begin writing to LEDS
// This really just disables interrupts if enabled
// So that I can keep deterministic bit bang timing
extern uint32_t neopixel_begin();

// Write out to LEDs
extern void neopixel_send_rgb(uint8_t r, uint8_t g, uint8_t b);

// This will tell the LEDs to display their new values
// Then relable interrupts if originally enabled
extern void neopixel_show(uint32_t m);

// This animates them according to the animation mode from before
extern void neopixel_animate();

// neopixel command from console
void cmd_neopixel(int argc, char **argv);