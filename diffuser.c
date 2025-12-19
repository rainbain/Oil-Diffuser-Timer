/**
 * @file diffuser.c
 * @brief Oil Diffuser Code
 *
 * This code controls the actual oil diffuser.
 * Implementation will depend on your particular diffuser.
 *
 * @author Samuel Fitzsimons (rainbain)
 * @date 2025
 * @license GPLv2 (see LICENSE file)
 */

#include "diffuser.h"

#include "mcu/gpio.h"

#include "system.h"
#include "console.h"

#include <string.h>

// The oil diffuser contains 2 buttons.
// You may click them multiple times to transition modes
// This keeps track of the current mode, and uses the buttons
// to traverse them.
static bool diffuser_state = false;
uint8_t diffuser_led_state = 0;

// Pulses a line on the oil diffuser. The buttons are pull to ground
// So the MCU uses open-drain outputs and pulls it to ground when
// Pressing the button.
// This simulates a button press. A long delay is used as the oil
// diffuser seems to require the button to be pressed for some time
// to register it reliably.
static void pulse(uint32_t mask) {
    GPIOB->BCR = mask;

    system_delay(TICKS_MS(250));

    GPIOB->BSHR = mask;

    system_delay(TICKS_MS(250));
}

// Turn on the diffuser
static void diffuser_on() {
    // Click through the first 4 settings into forever mode, this goes
    // OFF -> 1 HOUR -> 3 HOUR -> 6 HOUR -> FOREVER
    for(int i = 0; i < 4; i++) {
        pulse(DIFFUSER_ON);
    }

    diffuser_state = true;
}


static void diffuser_off() {
    // Click the button again when on forever mode to turn it off.
    pulse(DIFFUSER_ON);
    diffuser_state = false;
}

void diffuser_set(bool state) {
    // If the user has requested a state, the diffuser is not already in
    // transition the state.
    if(state && !diffuser_state) {
        diffuser_on();
    }
    if(!state && diffuser_state) {
        diffuser_off();
    }
}

void diffuser_led(uint8_t mode) {
    // The diffuser contains
    uint8_t new_state = 0;

    // Skip past rainbow modes
    if(mode > 0)
        new_state = mode + 2;

    // Keep clicking the button till we arrive at the desired state.
    while(diffuser_led_state != new_state) {
        pulse(DIFFUSER_LIGHT);
        diffuser_led_state++;

        if(diffuser_led_state > 8)
            diffuser_led_state = 0;
    }
}


static void cmd_configure_rule_help() {
    console_puts("on"); console_newline();
    console_puts("off"); console_newline();
    console_puts("led"); console_newline();
    console_puts("pulse"); console_newline();
}

void cmd_diffuser(int argc, char **argv) {
    if(argc < 2) {
        cmd_configure_rule_help();
        return;
    }

    if(strcmp(argv[1], "on") == 0) {
        diffuser_set(true);
    }

    if(strcmp(argv[1], "off") == 0) {
        diffuser_set(false);
    }

    // Manual pulse commands
    // Great for figuring out your diffuser

    if(strcmp(argv[1], "led") == 0) {
        pulse(DIFFUSER_LIGHT);
    }

    if(strcmp(argv[1], "pulse") == 0) {
        pulse(DIFFUSER_ON);
    }
}
