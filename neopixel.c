/**
 * @file neopixel.c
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

#include "neopixel.h"

#include "mcu/gpio.h"

#include "system.h"
#include "config.h"
#include "console.h"

#include <string.h>

// Macros for easy bit switching of the led data line
// The set/clear registers are used to make
// the number of opcodes, and thus timing, a bit more predictable
// than the read, modify, write cycle
#define NP_PIN   4
#define NP_HIGH() (GPIOA->BSHR = (1 << NP_PIN))
#define NP_LOW()  (GPIOA->BCR  = (1 << NP_PIN))

volatile uint8_t neopixel_mode = NEOPIXEL_MODE_NONE;
static uint8_t neopixel_mode_local = NEOPIXEL_MODE_NONE;

// Precise wait so you can get the nanosecond level timing
static void delay_cycles(uint32_t cycles) {
    __asm volatile (
        "1: \n"
        "addi %[c], %[c], -1 \n"
        "bnez %[c], 1b \n"
        : [c] "+r" (cycles)
    );
}

// This is a dummy variable I use to tweak timing when messing with clock
// speed
#define RAT_IO 0

// Send a bit using the high and low times
// The way I find cycles from ns is just to experiment and find how many cycles are
// In a second.
// I usually then have to remove 5 or so cycles due to other opcodes causing delay
static void neopixel_send_bit(uint8_t bit) {
    if (bit) {
        NP_HIGH();
        delay_cycles(15+RAT_IO);   // 700 ns (T1H)
        NP_LOW();
        delay_cycles(9+RAT_IO);   // 550 ns
    } else {
        NP_HIGH();
        delay_cycles(3+RAT_IO);   // 350 ns (T0H)
        NP_LOW();
        delay_cycles(22+RAT_IO);   // 900 ns
    }
}

// Send a whole string of bits
static void neopixel_send_byte(uint8_t b) {
    for (int i = 7; i >= 0; i--) {
        neopixel_send_bit((b >> i) & 1);
    }
}

uint32_t neopixel_begin() {
    uint32_t m;
    ENTER_CRITICAL(m);
    return m;
}

void neopixel_send_rgb(uint8_t r, uint8_t g, uint8_t b) {
    neopixel_send_byte(g);
    neopixel_send_byte(r);
    neopixel_send_byte(b);
}

void neopixel_show(uint32_t m) {
    NP_LOW();
    delay_cycles(1579);  // ~55 µs

    EXIT_CRITICAL(m);
}

#define RGB(r,g,b) ((uint32_t)((r)<<16 | (g)<<8 | (b)))

//
// List of colors for each animation mode
//

static const uint32_t mode_none[] = {
    RGB(0, 0, 0)
};

static const uint32_t mode_rainbow[] = {
    RGB(255,   0,   0),  // Red
    RGB(255, 128,   0),  // Orange
    RGB(255, 255,   0),  // Yellow
    RGB(  0, 255,   0),  // Green
    RGB(  0, 255, 255),  // Cyan
    RGB(  0,   0, 255),  // Blue
    RGB(255,   0, 255),  // Magenta
    RGB(255,   0,   0)   // Back to red
};

static const uint32_t mode_trans[] = {
    RGB(  0, 180, 255),  // Bright cyan-blue
    RGB(255,  60, 120),  // Saturated pink
    RGB(255, 255, 255),  // White (still needed)
    RGB(255,  60, 120),  // Pink
    RGB(  0, 180, 255)   // Blue
};

static const uint32_t mode_nightlight[] = {
    RGB(32,  8,  0),   // Deep ember
    RGB(64, 16,  0),   // Warm orange
    RGB(96, 24,  0),   // Candle
    RGB(64, 16,  0),   // Back down
    RGB(32,  8,  0)
};

// Animations arranged

static const uint32_t* const mode_colors[NEOPIXEL_MODE_COUNT] = {
    [NEOPIXEL_MODE_NONE]       = mode_none,
    [NEOPIXEL_MODE_RAINBOW]    = mode_rainbow,
    [NEOPIXEL_MODE_TRANS]      = mode_trans,
    [NEOPIXEL_MODE_NIGHTLIGHT] = mode_nightlight
};

static const uint8_t mode_color_counts[NEOPIXEL_MODE_COUNT] = {
    [NEOPIXEL_MODE_NONE]       = sizeof(mode_none)       / sizeof(mode_none[0]),
    [NEOPIXEL_MODE_RAINBOW]    = sizeof(mode_rainbow)    / sizeof(mode_rainbow[0]),
    [NEOPIXEL_MODE_TRANS]      = sizeof(mode_trans)      / sizeof(mode_trans[0]),
    [NEOPIXEL_MODE_NIGHTLIGHT] = sizeof(mode_nightlight) / sizeof(mode_nightlight[0])
};

const char* neopixel_modes[] = {
    "NONE",
    "RAINBOW",
    "TRANS",
    "NIGHTLIGHT",
};

static int current_frame = 0;
static int current_color = 0;

// This is a simple, no division LED animation code
// I wrote it this way to make early testing easier so I did not
// need to enable ISA extensions and or implement the division functions
void neopixel_animate() {
    if(neopixel_mode_local != neopixel_mode) {
        neopixel_mode_local = neopixel_mode;
    }

    // In case of switch, cap color
    if(current_color >= mode_color_counts[neopixel_mode_local]) {
        current_color = 0;
    }

    const uint32_t* colors = mode_colors[neopixel_mode_local];

    int r_l = (colors[current_color] >> 16) & 0xFF;
    int g_l = (colors[current_color] >> 8) & 0xFF;
    int b_l = (colors[current_color] >> 0) & 0xFF;

    int color_next = current_color + 1;
    if(color_next >= mode_color_counts[neopixel_mode_local])
        color_next = 0;
    
    int r_r = (colors[color_next] >> 16) & 0xFF;
    int g_r = (colors[color_next] >> 8) & 0xFF;
    int b_r = (colors[color_next] >> 0) & 0xFF;

    int lm = (256 - current_frame);
    int rm = current_frame;

    int r = ((r_l * lm) + (r_r * rm)) >> 8;
    int g = ((g_l * lm) + (g_r * rm)) >> 8;
    int b = ((b_l * lm) + (b_r * rm)) >> 8;

    current_frame += 4;
    if(current_frame > 256) {
        current_frame = 0;
        current_color = color_next;
    }

    uint32_t m = neopixel_begin();
    neopixel_send_rgb(r & 0xFF, g & 0xFF, b & 0xFF);
    neopixel_show(m);
}

static void cmd_neopixel_help() {
    console_puts("neopixel"); console_puts(" <MODE>"); console_newline();
    for(int i = 0; i < NEOPIXEL_MODE_COUNT; i++) {
        console_puts(neopixel_modes[i]);
        if(i != NEOPIXEL_MODE_COUNT - 1) {
            console_puts(", ");
        }
    }
    console_newline();
}

static void unknown_option(const char* op) {
    console_puts("Unknown option ");
    console_puts(op);
    console_newline();
}

void cmd_neopixel(int argc, char **argv) {
    if(argc < 2) {
        cmd_neopixel_help();
        return;
    }

    for(int i = 0; i < NEOPIXEL_MODE_COUNT; i++) {
        if(strcmp(neopixel_modes[i], argv[1]) == 0) {
            config_ram.data.neopixel_mode = i;
            calender_initialize(); // Display new change
            return;
        }
    }

    unknown_option(argv[1]);
}