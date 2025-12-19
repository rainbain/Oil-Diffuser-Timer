/**
 * @file console.h
 * @brief Oil Diffuser Console Code
 *
 * Oil Diffuser Console Code
 * Provide a console over virtual com port
 * to configure and test the oil diffuser.
 *
 * @author Samuel Fitzsimons (rainbain)
 * @date 2025
 * @license GPLv2 (see LICENSE file)
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>

// Puts a char to the console
extern void console_putc(char c);

// Puts a string to the console
void console_puts(const char* s);

// Puts a new line to the console
void console_newline(void);

// Puts a backspace to the console
void console_backspace(void);

// Flushes the console
// If force is true, it will wait try and wait till USB
// is flushed, or eventually, give up. It should never actual
// give up, as it trys for 25ms and USB polling period is 10ms
// But if USB id down it will.
extern void console_flush(bool force);

// This processes a line of text, aka, a command
extern void console_process_line(char* line, uint16_t length);