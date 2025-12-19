/**
 * @file system.h
 * @brief Oil Diffuser System
 *
 * Defines various system like helpers.
 *
 * @author Samuel Fitzsimons (rainbain)
 * @date 2025
 * @license GPLv2 (see LICENSE file)
 */
#pragma once

#include <stdint.h>

#include "mcu/pfic.h"

#define IRQ_USB_LP 36

#define HSI 4000000
#define SYSTEM_CLOCK (HSI*18)
#define TICK_RACE (SYSTEM_CLOCK / 8)

#define TICKS_MS(x) ((int64_t)x * TICK_RACE / 1000)
#define TICKS_US(x) ((int64_t)x * TICK_RACE / 1000000)

#define read_csr(csr)                                     \
({                                                        \
    unsigned long __tmp;                                  \
    asm volatile ("csrr %0, " #csr                         \
                  : "=r"(__tmp));                          \
    __tmp;                                                \
})

#define write_csr(csr, val)                                \
({                                                        \
    asm volatile ("csrw " #csr ", %0"                      \
                  :: "rK"(val));                           \
})

#define set_csr_bits(csr, bits)                            \
({                                                        \
    asm volatile ("csrs " #csr ", %0"                      \
                  :: "rK"(bits));                          \
})

#define clear_csr_bits(csr, bits)                          \
({                                                        \
    asm volatile ("csrc " #csr ", %0"                      \
                  :: "rK"(bits));                          \
})

#define ENABLE_INTERRUPT(id) PFIC->IENR[(id) >> 5] = (1 << ((id) & 0x1F))
#define DISABLE_INTERRUPT(id) PFIC->IRER[(id) >> 5] = (1 << ((id) & 0x1F))

// Set 
#define ENABLE_INTERRUPTS() set_csr_bits(mstatus, (1<<3))
#define DISABLE_INTERRUPTS() clear_csr_bits(mstatus, (1<<3))

extern uint64_t system_get_tick();
extern void system_delay(uint64_t delay);

// This line was breaking VS Code, so I had it ignore it.
#ifdef __GNUC__
extern void system_isr(void) __attribute__((interrupt)) __attribute__((aligned(4)));
#else
extern void system_isr(void);
#endif

// This is a crash function that blinks the neopixel red
// so I can know when something has gone wrong.
extern void system_bugcheck();

// This is like bugcheck but custom color
extern void system_blink_color(uint32_t rgb);

// This actually sort of, color based morse codes a byte.
// I originally coded this without UART, only USB
// So in order to get everything working, the LED was my only debug
void system_blink_byte(uint8_t byte);

#define ENTER_CRITICAL(m) \
    m = read_csr(mstatus); \
    DISABLE_INTERRUPTS();

#define EXIT_CRITICAL(m) write_csr(mstatus, m)