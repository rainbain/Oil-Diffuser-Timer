/**
 * @file console.c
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

#include "vcp.h"

#include <string.h>

#include "system.h"
#include "calendar.h"
#include "time_sys.h"
#include "config.h"
#include "neopixel.h"
#include "diffuser.h"

#include "console.h"

#define console_MAX_LINE 64
#define CONSOLE_MAX_ARGS 8

/* ---------- Output Buffering ---------- */

uint8_t output_buffer[console_MAX_LINE];
uint8_t output_pos = 0;

void console_putc(char c) {
    if(output_pos >= console_MAX_LINE) {
        // Force flush now
        console_flush(true);
        output_pos = 0;
    }

    output_buffer[output_pos] = c;
    output_pos++;
}

void console_flush(bool force) {
    // If TX not ready, and force is true, try for 50ms
    if(force && !vcp_tx_ready()) {
        for(int i = 0; i < 10; i++) {
            system_delay(TICKS_MS(5));
            if(vcp_tx_ready())
                break;
        }
    }

    if(!vcp_tx_ready())
        return;
    
    vcp_send(output_buffer, output_pos);
    output_pos = 0;
}

/* ---------- Line Editor ---------- */

struct {
    uint8_t len;
    char line[console_MAX_LINE];
    uint16_t cursor;
    uint8_t esc_state;
} cli;

void console_init()
{
    cli.len = 0;
    cli.cursor = 0;
    cli.esc_state = 0;
}

void console_puts(const char* s)
{
    while (*s)
        console_putc(*s++);
}

void console_newline(void)
{
    console_putc('\r');
    console_putc('\n');
}

void console_backspace(void)
{
    console_putc('\b');
    console_putc(' ');
    console_putc('\b');
}

// This code is pretty standard for handling a line editor
// for the command line.
// There is likely an error with the handling of arrow keys
// Seems to cause currowted commands sometimes.
static void console_handle_char(uint8_t c)
{
    // Escape Sequences
    if (cli.esc_state) {
        if (cli.esc_state == 1 && c == '[') {
            cli.esc_state = 2;
            return;
        }
        if (cli.esc_state == 2) {
            if (c == 'C' && cli.cursor < cli.len) { // right
                console_putc(cli.line[cli.cursor++]);
            }
            else if (c == 'D' && cli.cursor > 0) { // left
                console_putc('\b');
                cli.cursor--;
            }
            cli.esc_state = 0;
            return;
        }
        cli.esc_state = 0;
        return;
    }

    if (c == 0x1B) { // ESC
        cli.esc_state = 1;
        return;
    }

    // Enter
    if (c == '\r' || c == '\n') {
        console_newline();
        cli.len = cli.cursor;
        cli.cursor = 0;
        cli.esc_state = 0;
        console_process_line(cli.line, cli.len);
        cli.line[0] = 0;
        cli.len = 0;
        console_puts("> ");
        return;
    }

    // Backspace
    if ((c == 0x08 || c == 0x7F) && cli.cursor > 0) {
        for (uint16_t i = cli.cursor - 1; i < cli.len - 1; i++)
            cli.line[i] = cli.line[i + 1];

        cli.len--;
        cli.cursor--;

        console_backspace();
        for (uint16_t i = cli.cursor; i < cli.len; i++)
            console_putc(cli.line[i]);
        console_putc(' ');
        for (uint16_t i = cli.cursor; i <= cli.len; i++)
            console_putc('\b');

        return;
    }

    // Normal printable characters
    if (c >= 32 && c <= 126) {
        if (cli.len < console_MAX_LINE) {
            for (uint16_t i = cli.len; i > cli.cursor; i--)
                cli.line[i] = cli.line[i - 1];

            cli.line[cli.cursor++] = c;
            cli.len++;

            console_putc(c);
            for (uint16_t i = cli.cursor; i < cli.len; i++)
                console_putc(cli.line[i]);
            for (uint16_t i = cli.cursor; i < cli.len; i++)
                console_putc('\b');
        }
    }
}

void vcp_data_in(const uint8_t* data, size_t length) {
    for(int i = 0; i < length; i++) {
        console_handle_char(data[i]);
    }
}

/* ---------- Command Processing ---------- */

typedef void (*console_cmd_fn)(int argc, char **argv);

typedef struct {
    const char *name;
    const char *help;
    console_cmd_fn fn;
} console_cmd;

void cmd_help(int argc, char **argv);
void cmd_echo(int argc, char **argv);
void cmd_save(int argc, char **argv);

static const console_cmd console_cmds[] = {
    { "help", "Show this help", cmd_help },
    { "echo", "Echo arguments", cmd_echo },
    { "time", "Control Time Itself", cmd_time},
    { "calendar", "Control Diffuser Times", cmd_calendar},
    { "save", "Save Configuration", cmd_save},
    { "neopixel", "Change Neopixel", cmd_neopixel},
    { "diffuser", "Oil Diffuser Control", cmd_diffuser}
};

#define CONSOLE_CMD_COUNT (sizeof(console_cmds) / sizeof(console_cmds[0]))

// Split up each arg into a separate ARGV.
static int console_split_args(char *line, uint16_t length, char **argv)
{
    int argc = 0;
    uint16_t i = 0;

    // Ensure null termination
    line[length] = '\0';

    while (i < length && argc < CONSOLE_MAX_ARGS) {

        // Skip leading spaces
        while (line[i] == ' ')
            i++;

        if (line[i] == '\0')
            break;

        argv[argc++] = &line[i];

        // Find end of argument
        while (line[i] && line[i] != ' ')
            i++;

        // Terminate argument
        if (line[i] == ' ') {
            line[i] = '\0';
            i++;
        }
    }

    return argc;
}

void console_process_line(char *line, uint16_t length)
{
    char *argv[CONSOLE_MAX_ARGS];
    int argc = console_split_args(line, length, argv);

    if (argc == 0)
        return;

    for (unsigned i = 0; i < CONSOLE_CMD_COUNT; i++) {
        if (strcmp(argv[0], console_cmds[i].name) == 0) {
            console_cmds[i].fn(argc, argv);
            return;
        }
    }

    console_puts("Unknown command, try help");
    console_newline();
}

void cmd_help(int argc, char **argv)
{
    (void)argc;
    (void)argv;

    for (unsigned i = 0; i < CONSOLE_CMD_COUNT; i++) {
        console_puts(console_cmds[i].name);
        console_puts(" - ");
        console_puts(console_cmds[i].help);
        console_newline();
    }
}

void cmd_echo(int argc, char **argv)
{
    for (int i = 1; i < argc; i++) {
        console_puts(argv[i]);
        if (i + 1 < argc)
            console_puts(" ");
    }
    console_newline();
}

void cmd_save(int argc, char **argv) {
    config_save();
}