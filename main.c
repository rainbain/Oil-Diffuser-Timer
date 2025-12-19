/**
 * @file main.c
 * @brief Oil Diffuser Mail File
 *
 * Oil Diffuser Main Control
 *
 * @author Samuel Fitzsimons (rainbain)
 * @date 2025
 * @license GPLv2 (see LICENSE file)
 */

#include <stdbool.h>

#include "mcu/rcc.h"
#include "mcu/gpio.h"
#include "mcu/stk.h"
#include "mcu/adtm.h"
#include "mcu/afio.h"
#include "mcu/exten.h"

#include "system.h"
#include "neopixel.h"
#include "i2c_hal.h"
#include "vcp.h"
#include "console.h"
#include "config.h"
#include "calendar.h"

#include <string.h>

// Configures all GPIO
static void configure_gpio() {
    // GPIOA
    // PA4 = 0x3, output, push pull, max speed, neopixel
    // PA10, PA12, output, push pull, stuck zero until usb comes online form known state.
    GPIOA->CFGLR = 0x44434444;
    GPIOA->CFGHR = 0x444B4B44;

    // Clear out states
    GPIOA->OUTDR = 0b11; // PA0, PA1 high

    // GPIOB
    // PB 6, 7 = Alternate function (I2C) open drain
    // PB0, PB1 = open drain low speed
    GPIOB->CFGLR = 0xFF444455;
}

// Configures the Clock Network
static void configure_clocks() {
    // Disable PLL
    RCC->CTLR &= ~(1<<24);

    // Configure PLL to 12x of 8 MHz HSI to make 96 MHz MHz
    RCC->CFGR0 = (RCC->CFGR0 & ~((0b1111 << 18) | (1<<16) | (1<<17) | (0b11 << 22) | (0b111 << 8))) |
        (0b1010 << 18) |  // 12x
        (0 << 16 ) |      // PLLSRC = HCI
        (0 << 17) |       // PLLXTPRE = / 1
        (0b01 << 22) |    // USBPRE = / 2 for 48 MHz
        (0b101 << 8) |    // PB1 CLK = 12 MHz
        (0b101 << 11);    // PB2 CLK = 12 MHz

    // Disable divider on HSI
    EXTEN->CTR |= (1<<4);

    // Enable PLL
    RCC->CTLR |= (1 << 24);

    // Wait for PLL lock
    while((RCC->CTLR & (1<<25)) == 0);

    // Switch to PLL For system Clock
    RCC->CFGR0 = (RCC->CFGR0 & ~(0b11)) | 0b10;

    while(((RCC->CFGR0 >> 2) & (0b11)) != 0b10);

    // Configure System Tick
    STK->CTLR = (1 << 0); // Enable Ticking

    // Enable Clocks
    RCC->APB2PCENR |= (1 << 2) |   // GPIOA Clock On
                      (1<<0)   |   // AFIO Clock on
                      (1<<3)   ;   // GPIOB Clock On
    RCC->APB1PCENR |= (1<<23) | (1<<21);   // USBD Clock On, I2C1 Clock On
    
}

// Configuring Interrupts
static void configure_interrupts() {
    // Mode zero interrupt handler.
    // No vectorization, direct handler
    write_csr(mtvec, (uint32_t)system_isr | 0b00);

    // Configuring MIE (the CSR), is skipped
    // As it does not exist on this processor.
}

int main() {
    // Initialize all components
    configure_clocks();
    configure_interrupts();
    config_load();
    configure_gpio();
    i2c_initialize();
    calender_initialize();
    vcp_initialize();

    // Now interrupts make come
    ENABLE_INTERRUPTS();

    // Update calender every second
    // And do led animation and console over 50ms
    int till_next_cal_update = 0;
    while (1) {
        system_delay(TICKS_MS(50));
        console_flush(false);
        neopixel_animate();

        till_next_cal_update--;
        if(till_next_cal_update <= 0) {
            till_next_cal_update = 1000 / 50;
            calendar_update();
        }
    }

    return 0;
}