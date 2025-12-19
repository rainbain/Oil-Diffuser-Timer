/**
 * @file i2c_hal.c
 * @brief CH32V02 I2C HAL Library
 *
 * This is a minimal, maybe broken HAL library
 * for my oil diffuser. It gets the job done.
 *
 * @author Samuel Fitzsimons (rainbain)
 * @date 2025
 * @license GPLv2 (see LICENSE file)
 */

#include "i2c_hal.h"

#include "mcu/i2c.h"

#include "system.h"

#include <stdbool.h>

#define I2C_TIMEOUT 100

#define CTRL_PE         (1<<0) // Enable I2C
#define CTRL_SMBUS      (1<<1) // Enable SMBus Mode
#define CTRL_SMBTYPE    (1<<3)
#define CTRL_ENARP      (1<<4)
#define CTRL_ENPEC      (1<<5)
#define CTRL_ENGC       (1<<6)
#define CTRL_NO_STRETCH (1<<7) // No clock stretching
#define CTRL_START      (1<<8) // Host start condition
#define CTRL_STOP       (1<<9) // Host stop condition
#define CTRL_ACK        (1<<10) // Acknowledge income
#define CTRL_POS        (1<<11) // For AEC and PEC
#define CTRL_PEC        (1<12)  // Enable PEC on packet
#define CTRL_ALERT      (1<<13) // SMBus Alert
#define CTRL_SWRST      (1<<15) // Software reset

#define EVENT_SB       (1<<0)   // Generated following a start condition
#define EVENT_ADDR     (1<<1)   // Address has finished transmitting
#define EVENT_BTF      (1<<2)   // Byte Transmission Complete Flag
#define EVENT_ADD10    (1<<3)   // 10 bit address sent
#define EVENT_STOPF    (1<<4)   // Stop event detected
#define EVENT_RXNE     (1<<6)   // Data register has been filled
#define EVENT_TXE      (1<<7)   // Transmission finished
#define EVENT_BERR     (1<<8)   // Bus error or start/stop condition
#define EVENT_ARLO     (1<<9)   // Arbitration Lost
#define EVENT_AF       (1<<10)  // Acknowledge error
#define EVENT_OVR      (1<<11)  // Overrun/underrun event
#define EVENT_PEC      (1<<12)
#define EVENT_TIMEOUT  (1<<14)
#define EVENT_SMBALERT (1<<15)

// I based the logic of this code from here: https://medium.com/@jchrysaphiades/stm32-bare-metal-programming-i2c-4b1f9ed66f53
// If there are any issues, I recommend referencing this and trying to fix my logic,
// As it explains it quite well.

void i2c_initialize() {
    // Reset i2c
    I2C1->CTLR1 = CTRL_SWRST;
    I2C1->CTLR1 = 0;

    I2C1->CTLR2 = 12; // Clear settings, input clock = 48 MHz
    I2C1->CKCFGR = 60; // Standard mode, normal duty, 12 MHz /(60 * 2), so a 100 KHz SCLK
    I2C1->RTR = 60; // 5us / (1 / 12 MHz)

    I2C1->CTLR1 |= CTRL_PE;
}

static bool i2c_wait_event(uint16_t event_bits) {
    for(int i = 0; i < I2C_TIMEOUT * 1000; i++) {
        if(I2C1->STAR1 & event_bits)
            return true;
        system_delay(TICKS_US(1));
    }
    return false;
}

static bool i2c_start(uint8_t addr, uint8_t read, uint8_t len) {
    I2C1->CTLR1 |= CTRL_ACK | CTRL_START;

    // Create a start event and wait for it
    if(!i2c_wait_event(EVENT_SB))
        return false;

    // Address, and wait for it
    I2C1->DATAR = (addr << 1) | read;
    if(!i2c_wait_event(EVENT_ADDR))
        return false;

    // Clear address flag by reading it
    volatile uint32_t temp = I2C1->STAR1;
    temp = I2C1->STAR2;
    (void)temp;

    return true;
}

static bool i2c_write_bytes(uint8_t *data, uint8_t len) {
    while(len--) {
        // Wait for transmit to open up
        if(!i2c_wait_event(EVENT_TXE))
            return false;

        I2C1->DATAR = *data++;
    }

    // Byte transmission complete
   if(!i2c_wait_event(EVENT_TXE | EVENT_BTF))
        return false;

    return true;
}

static void i2c_stop() {
    I2C1->CTLR1 |= CTRL_STOP; // Generate stop
}

static bool i2c_read_bytes(uint8_t *data, uint8_t len) {
    for(int i = 0; i < len; i++) {
        if( i + 1 == len) {
            I2C1->CTLR1 &= ~CTRL_ACK;
            i2c_stop();
        }

        if(!i2c_wait_event(EVENT_RXNE))
            return false;

        data[i] = I2C1->DATAR;
    }
    return true;
}

bool i2c_write(uint8_t addr, uint8_t* data, uint8_t len) {
    if(!i2c_start(addr, 0, len))
        return false;
    if(!i2c_write_bytes(data, len))
        return false;
    i2c_stop();
    return true;
}

bool i2c_read(uint8_t addr, uint8_t *data, uint8_t len) {
    if(!i2c_start(addr, 1, len))
        return false;
    if(!i2c_read_bytes(data, len))
        return false;
    return true;
}

bool i2c_write_read(uint8_t addr, uint8_t reg, uint8_t *data, uint8_t len) {
    if(!i2c_start(addr, 0, 0))
        return false;
    if(!i2c_write_bytes(&reg, 1)) {
        return false;
    }

    if(!i2c_start(addr, 1, len))
        return false;
    if(!i2c_read_bytes(data, len))
        return false;
    return true;
}