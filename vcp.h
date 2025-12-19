/**
 * @file vcp.h
 * @brief Oil Diffuser USB VCP
 *
 * Implements a virtual com port on the USBD hardware.
 *
 * @author Samuel Fitzsimons (rainbain)
 * @date 2025
 * @license GPLv2 (see LICENSE file)
 */

#pragma once

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

// Initialize the virtual com port and usb hardware
extern void vcp_initialize();

// Called from system.c on interrupts for the USB hardware
extern void vcp_irq();

// Send data, do not call too often, no buffering, so if you send
// two times in 1 polling period, the first will get overrode
// in a not so atomic way.
extern void vcp_send(const uint8_t* data, size_t length);

// You must define this somewhere in your code
extern void vcp_data_in(const uint8_t* data, size_t length);

// Return true if vcp_send is ready.
extern bool vcp_tx_ready();