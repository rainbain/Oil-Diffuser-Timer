/**
 * @file usbd.h
 * @brief CH32V2 USBD Hardare Definitions
 *
 * CH32V2 USBD Hardare Definitions
 *
 * @author Samuel Fitzsimons (rainbain)
 * @date 2025
 * @license GPLv2 (see LICENSE file)
 */
#pragma once

#include <stdint.h>

#define USBD_BASE 0x40005C00
#define USB_PMA_BASE 0x40006000

typedef struct {
    volatile uint32_t ADDR_TX;  // Endpoint transmit buffer address register
    volatile uint32_t COUNT_TX; // Endpoint transmit byte count register
    volatile uint32_t ADDR_RX;  // Endpoint receive buffer address register
    volatile uint32_t COUNT_RX; // Endpoint Received Data Bytes Register
} USBD_BD_Typedef;

typedef struct {
    volatile uint32_t EPR[8];         // USB endpoint configuration register
    volatile uint32_t unused_0[8];

    volatile uint32_t CNTR;           // USB control register 
    volatile uint32_t ISTR;           // USB interrupt status register
    volatile uint32_t FNR;            // USB frame number register
    volatile uint32_t DADDR;          // USB device address register
    volatile uint32_t BTABLE;         // USB packet buffer description table address register 

    volatile uint32_t lpmcsr;
    volatile uint32_t bcdr;
} USBD_Typedef;

#define USBD ((USBD_Typedef *) USBD_BASE)

#define USBD_PMA ((uint16_t*)USB_PMA_BASE)
#define USBD_BTABLE ((USBD_BD_Typedef *)(USBD_PMA))