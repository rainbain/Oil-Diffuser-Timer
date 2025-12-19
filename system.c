/**
 * @file system.c
 * @brief Oil Diffuser System
 *
 * Defines various system like helpers.
 *
 * @author Samuel Fitzsimons (rainbain)
 * @date 2025
 * @license GPLv2 (see LICENSE file)
 */

#include "system.h"

#include <stdbool.h>

#include "mcu/stk.h"
#include "neopixel.h"

#include "vcp.h"

uint64_t system_get_tick() {
    uint32_t high1, low, high2;

    do {
        high1 = STK->CNTH;   // read high
        low   = STK->CNTL;   // read low
        high2 = STK->CNTH;   // read high again
    } while (high1 != high2);

    return ((uint64_t)high1 << 32) | low;
}

void system_delay(uint64_t delay) {
    uint64_t end_time = system_get_tick() + delay;
    while(system_get_tick() < end_time);
}

static void system_hardware_isr(int id) {
    switch(id) {
        case IRQ_USB_LP:
            vcp_irq();
            break;
        default:
            system_bugcheck();
    }
}


void system_isr(void)
{
    uint32_t cause = read_csr(mcause);

    // Must be interrupt
    if (!(cause & (1UL << 31))) {
        system_bugcheck();
        return;
    }
    
    // Interrupt ID
    uint32_t irq = cause & 0x7FFFFFFF;
    PFIC->IPRR[irq >> 5] = 1 << (irq & 31);

    system_hardware_isr(irq);
}

void system_bugcheck() {
    system_blink_color(0xFF0000);
}

void system_blink_color(uint32_t rgb) {
        while (true) {
        uint32_t m = neopixel_begin();
        neopixel_send_rgb(rgb >> 16, rgb >> 8, rgb);
        neopixel_show(m);

        system_delay(TICKS_MS(500));

        m = neopixel_begin();
        neopixel_send_rgb(0, 0, 0);
        neopixel_show(m);

        system_delay(TICKS_MS(500));
    }
}

void system_blink_byte(uint8_t byte) {
    DISABLE_INTERRUPTS();

    while (true)
    {
        for(int i = 7; i >= 0; i--) {
            bool bit = (byte >> i) & 1;

            uint32_t m = neopixel_begin();

            if(bit) {
                neopixel_send_rgb(0x30, 0, 0);
                neopixel_show(m);
            } else {
                neopixel_send_rgb(0, 0x30, 0);
                neopixel_show(m);
            }

            system_delay(TICKS_MS(500));

            if(bit) {
                neopixel_send_rgb(0x10, 0, 0);
                neopixel_show(m);
            } else {
                neopixel_send_rgb(0, 0x10, 0);
                neopixel_show(m);
            }

            system_delay(TICKS_MS(500));


        }

        system_delay(TICKS_MS(2000));
    }


}