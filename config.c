/**
 * @file config.c
 * @brief Oil Diffuser Configuration Code
 *
 * Oil Diffuser Configuration Code
 * Stores the config in a 256 byte flash page.
 *
 * @author Samuel Fitzsimons (rainbain)
 * @date 2025
 * @license GPLv2 (see LICENSE file)
 */

#include "config.h"

#include "mcu/flash.h"

#include "neopixel.h"

#include <string.h>

// Default configuration that you will
// see after flashing it
const config_data_padded_t config_flash __attribute__((aligned(256))) = {
    // Default settings
    .data.dst = DST_US,
    .data.neopixel_mode = NEOPIXEL_MODE_RAINBOW,

    .data.calendar[0].flags.enabled = 0,
    .data.calendar[1].flags.enabled = 0,
    .data.calendar[2].flags.enabled = 0,
    .data.calendar[3].flags.enabled = 0,
    .data.calendar[4].flags.enabled = 0,
    .data.calendar[5].flags.enabled = 0,
    .data.calendar[6].flags.enabled = 0,
    .data.calendar[7].flags.enabled = 0,

    .data.calendar[8].name = "Oil Diffuser",
    .data.calendar[8].flags.enabled = 0,

    .data.calendar[9].name = "By Rainbain",
    .data.calendar[9].flags.enabled = 0,

    .data.calendar[10].name = "Dragon",
    .data.calendar[10].flags.enabled = 0,

    .data.calendar[11].name = "2025",
    .data.calendar[11].flags.enabled = 0,
};

// Configuration stored in ram.
config_data_padded_t config_ram;

void config_load() {
    memcpy(&config_ram, &config_flash, sizeof(config_data_padded_t));
}


// This is a function stored in RAM
// so that we can write to flash
// It will unlock flash, erase a 256 byte page
// Then write it back.
// Flash address must be 256 byte aligned
#ifdef __GNUC__
void __attribute__((section(".data"))) flash_write_page(uint32_t address, uint32_t *data) {
#else
void flash_write_page(uint32_t address, uint32_t *data) {
#endif
    if(FLASH->CTLR & (1<<7)) { // Check lock bit
        // Standard unlock
        FLASH->KEYR = 0x45670123;
        FLASH->KEYR = 0xCDEF89AB;
    }

    if(FLASH->CTLR & (1<<15)) { // Check lock bit
        // Fast unlock
        FLASH->MODEKEYR = 0x45670123;
        FLASH->MODEKEYR = 0xCDEF89AB;
    }
    
    // Wait till ready
    while (FLASH->STATR & (1<<0));

    FLASH->CTLR |= (1<<17); // Enable fast programming erasure

    // Write address
    FLASH->ADDR = 0x08000000 + address;

    // Execute
    FLASH->CTLR |= (1<<6);
    while (FLASH->STATR & (1<<0));

    // Transition to programming
    FLASH->CTLR &= ~(1<<17);
    FLASH->CTLR |= (1<<16); // Enable fast programming

    for(int i = 0; i < 64; i ++) {
        ((volatile uint32_t*)(0x08000000 + address))[i] = data[i];

        // Wait ready, for WRBUSY (a special one)
        while (FLASH->STATR & (1<<1));
    }

    // Execute
    FLASH->CTLR |= (1<<21);
    while (FLASH->STATR & (1<<0));

    // Clear Mode
    FLASH->CTLR &= ~(1<<16);

    // Relock
    FLASH->CTLR |= (1<<7) | (1<<15);
}

// Saves the flash, will disable interrupts
// Call the RAM save function,
// return to normal execution and load the config.
void config_save() {
    uint32_t m;
    ENTER_CRITICAL(m);

    // Program new config
    flash_write_page((uint32_t)&config_flash, (uint32_t*)&config_ram);

    EXIT_CRITICAL(m);

    // Load new config
    config_load();
}