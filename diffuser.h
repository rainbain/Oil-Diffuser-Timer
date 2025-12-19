/**
 * @file diffuser.h
 * @brief Oil Diffuser Code
 *
 * This code controls the actual oil diffuser.
 * Implementation will depend on your particular diffuser.
 *
 * @author Samuel Fitzsimons (rainbain)
 * @date 2025
 * @license GPLv2 (see LICENSE file)
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>


#define DIFFUSER_ON (1<<1)
#define DIFFUSER_LIGHT (1<<0)

// Turn the diffuser on or off
extern void diffuser_set(bool state);

// Set the diffuser LED color
extern void diffuser_led(uint8_t mode);

// Oil diffuser command from console.
extern void cmd_diffuser(int argc, char **argv);