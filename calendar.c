/**
 * @file calendar.c
 * @brief Oil Diffuser Calender Code
 *
 * Oil Diffuser Calender Code
 *
 * @author Samuel Fitzsimons (rainbain)
 * @date 2025
 * @license GPLv2 (see LICENSE file)
 */

#include "calendar.h"

#include "console.h"
#include "i2c_hal.h"
#include "config.h"
#include "neopixel.h"
#include "diffuser.h"

#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>

static void cmd_calendar_help() {
    console_puts("Control Diffuser Times"); console_newline();
    console_puts(" -h - Display Help"); console_newline();
    console_puts(" -s - Show Rules"); console_newline();
    console_puts(" -a <NAME> - Add Rule"); console_newline();
    console_puts(" -r <NAME> - Remove Rule"); console_newline();
    console_puts(" -c <NAME> <OPTION> <VALUE> - Configure Rule"); console_newline();
}

static void unknown_option(const char* op) {
    console_puts("Unknown option ");
    console_puts(op);
    console_newline();
}

static void unknown_rule(const char* rule_name) {
    console_puts("Unknown rule ");
    console_puts(rule_name);
    console_newline();
}

static const char* diffuser_light_mode[] = {
    "NONE",
    "GREEN",
    "PURPLE",
    "CYAN",
    "FOREST",
    "LAVENDER",
    "RED"
};

static const char week_days[] = {'S', 'M', 'T', 'W', 't', 'F', 's'};

static const char* months[] = {
    "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"
};

// Shows rules, aka calender events
// To the user
static void show_rules() {
    char name_buff[15];
    name_buff[14] = 0;

    for(int i = 0; i < CALENDER_RULE_COUNT; i++) {
        const calender_rule_t* rule = &config_ram.data.calendar[i];
        if(!rule->flags.enabled)
            continue;
        
        memcpy(name_buff, rule->name, sizeof(rule->name));

        console_puts("Name: ");
        console_puts(name_buff);
        console_newline();

        uint32_t start_second = (((uint32_t)(rule->start_second_high)) << 1) | rule->flags.start_second_low;

        time_elements_t element;
        element.hour = start_second / 60 / 60;
        element.minute = (start_second / 60) % 60;
        element.second = start_second % 60;

        char buff[9];
        time_hms_to_string(&element, buff);

        console_puts("  Start: ");
        console_puts(buff);
        console_newline();

        uint32_t run_time = (uint32_t)rule->flags.run_time * 30 * 60;

        element.hour = run_time / 60 / 60;
        element.minute = (run_time / 60) % 60;
        element.second = 0;
        time_hms_to_string(&element, buff);

        console_puts("  Run Time: ");
        console_puts(buff);
        console_newline();

        console_puts("  LED Mode: ");
        console_puts(neopixel_modes[rule->flags.neopixel_mode]);
        console_newline();

        console_puts("  Diffuser Light: ");
        console_puts(diffuser_light_mode[rule->flags.diffuser_light_mode]);
        console_newline();

        console_puts("  Days: ");
        for(int j = 0; j < 7; j++) {
            if(((1<<6) >> j) & rule->flags.days_of_week) {
                console_putc(week_days[j]);
            } else {
                console_putc('-');
            }
        }
        console_newline();

        console_puts("  Months: ");
        for(int j = 0; j < 12; j++) {
            if(((1<<11) >> j) & rule->flags.months) {
                console_puts(months[j]);
                console_putc(' ');
            }
        }
        console_newline();
        console_newline();
    }
}

static calender_rule_t* rule_from_name(const char* name) {
    for(int i = 0; i < CALENDER_RULE_COUNT; i++) {
        calender_rule_t* rule = &config_ram.data.calendar[i];
        if(!rule->flags.enabled)
            continue;
        
        if(strcmp(rule->name, name) == 0) {
            return rule;
        }
    }

    return NULL;
}

static void add_rule(const char* name) {
    if(rule_from_name(name) != NULL) {
        console_puts(name);
        console_puts(" already exist");
        console_newline();
        return;
    }

    int slot = -1;
    for(int i = 0; i < CALENDER_RULE_COUNT; i++) {
        calender_rule_t* rule = &config_ram.data.calendar[i];
        if(!rule->flags.enabled) {
            slot = i;
            break;
        }
    }

    if(slot == -1) {
        console_puts("No rule slots left");
        console_newline();
        return;
    }

    int copy_size = sizeof(config_ram.data.calendar->name);
    if(copy_size > 14) {
        console_puts("Name too long, Max 14 characters");
        console_newline();
        return;
    }

    if(copy_size < 14)
        copy_size++;

    calender_rule_t* rule = &config_ram.data.calendar[slot];

    // Default rule settings
    memcpy(rule->name, name, copy_size);
    rule->start_second_high = 0;
    rule->flags.start_second_low = 0;
    rule->flags.enabled = 1;
    rule->flags.run_time = 2; // 1 Hour
    rule->flags.neopixel_mode = 0;
    rule->flags.diffuser_light_mode = 0;
    rule->flags.days_of_week = 0;
    rule->flags.months = 0;

    // Reload calender
    calender_initialize();
}

static void remove_rule(const char* name) {
    calender_rule_t* rule = rule_from_name(name);
    if(rule == NULL) {
        unknown_rule(name);
        return;
    }

    rule->flags.enabled = 0;
}

void cmd_configure_rule(const char* rule_name, const char* value, const char* setting) {
    calender_rule_t* rule = rule_from_name(rule_name);
    if(rule == NULL) {
        unknown_rule(rule_name);
        return;
    }

    if(strcmp(value, "start_time") == 0) {
        time_elements_t time_e;
        if(string_to_hms(setting, &time_e) != 0) {
            unknown_option(setting);
            return;
        }

        uint32_t seconds = time_e.second + time_e.minute * 60 + time_e.hour * 60 * 60;

        if(seconds >= 60 * 60 * 24) {
            console_puts("Invalid range. 00:00:00 - 23:59:59 inclusive");
            console_newline();
        }

        rule->start_second_high = seconds >> 1;
        rule->flags.start_second_low = seconds & 1;
        calender_initialize();
        return;
    }

    if(strcmp(value, "run_time") == 0) {
        int value_int = atoi(setting);
        if(!(value_int >= 1 && value_int <= 48)) {
            console_puts("Invalid range. 1 - 48 inclusive");
            console_newline();
            return;
        }

        rule->flags.run_time = value_int;
        calender_initialize();
        return;
    }

    if(strcmp(value, "neopixel_mode") == 0) {
        int mode = -1;
        for(int i = 0; i < NEOPIXEL_MODE_COUNT; i++) {
            if(strcmp(neopixel_modes[i], setting) == 0) {
                mode = i;
                break;
            }
        }
        if(mode == -1) {
            unknown_option(setting);
            return;
        }

        rule->flags.neopixel_mode = mode;
        calender_initialize();
        return;
    }

    if(strcmp(value, "diffuser_light") == 0) {
        int mode = -1;
        for(int i = 0; i < sizeof(diffuser_light_mode) / sizeof(diffuser_light_mode[0]); i++) {
            if(strcmp(diffuser_light_mode[i], setting) == 0) {
                mode = i;
                break;
            }
        }
        if(mode == -1) {
            unknown_option(setting);
            return;
        }

        rule->flags.diffuser_light_mode = mode;
        calender_initialize();
        return;
    }

    if(strcmp(value, "toggle_day") == 0) {
        int bits = 0;
        if(strcmp(setting, "all") == 0) {
            bits = 0b1111111;
        } else {
            char day[2];
            day[1] = 0;
            for(int i = 0; i < 7; i++) {
                day[0] = week_days[i];
                if(strcmp(day, setting) == 0) {
                    bits |= (1<<6) >> i;
                    break;
                }
            }

            if(bits == 0) {
                unknown_option(setting);
            }
        }

        rule->flags.days_of_week ^= bits;
        calender_initialize();
        return;
    }

    if(strcmp(value, "toggle_month") == 0) {
        int bits = 0;
        if(strcmp(setting, "all") == 0) {
            bits = 0b111111111111;
        } else {
            for(int i = 0; i < 12; i++) {
                if(strcmp(months[i], setting) == 0) {
                    bits |= (1<<11) >> i;
                    break;
                }
            }

            if(bits == 0) {
                unknown_option(setting);
            }
        }

        rule->flags.months ^= bits;
        calender_initialize();
        return;
    }

    unknown_option(value);
}

static void cmd_configure_rule_help() {
    console_puts("start_time"); console_puts(" <HH:MM:SS>"); console_newline();
    console_puts("run_time"); console_puts(" <TIME>"); console_newline();
    console_puts("neopixel_mode"); console_puts(" <MODE>"); console_newline();
    console_puts("diffuser_light"); console_puts(" <MODE>"); console_newline();
    console_puts("toggle_day"); console_puts(" <DAY>"); console_newline();
    console_puts("toggle_month"); console_puts(" <MONTH>"); console_newline();
}

void cmd_configure_rule_help_2(const char* cmd) {
    if(strcmp(cmd, "start_time") == 0) {
        console_puts("Time to start"); console_newline();
        return;
    }
    if(strcmp(cmd, "run_time") == 0) {
        console_puts("Units of 30 minutes"); console_newline();
        return;
    }
    if(strcmp(cmd, "neopixel_mode") == 0) {
        for(int i = 0; i < NEOPIXEL_MODE_COUNT; i++) {
            console_puts(neopixel_modes[i]);
            if(i != NEOPIXEL_MODE_COUNT - 1) {
                console_puts(", ");
            }
        }
        console_newline();
        return;
    }
    if(strcmp(cmd, "diffuser_light") == 0) {
        for(int i = 0; i < sizeof(diffuser_light_mode) / sizeof(diffuser_light_mode[0]); i++) {
            console_puts(diffuser_light_mode[i]);
            if(i != sizeof(diffuser_light_mode) / sizeof(diffuser_light_mode[0]) - 1) {
                console_puts(", ");
            }
        }
        console_newline();
        return;
    }
    if(strcmp(cmd, "toggle_day") == 0) {
        console_puts("all");
        console_puts(", ");
        for(int i = 0; i < 7; i++) {
            console_putc(week_days[i]);
            if(i != 6) {
                console_puts(", ");
            }
        }
        console_newline();
        return;
    }
    if(strcmp(cmd, "toggle_month") == 0) {
        console_puts("all");
        console_puts(", ");
        for(int i = 0; i < 12; i++) {
            console_puts(months[i]);
            if(i != 11) {
                console_puts(", ");
            }
        }
        console_newline();
        return;
    }

    unknown_option(cmd);
}

void cmd_calendar(int argc, char **argv) {
    if(argc < 2) {
        cmd_calendar_help();
        return;
    }

    if(strlen(argv[1]) == 0 || argv[1][0] != '-') {
        unknown_option(argv[1]);
        return;
    }

    switch(argv[1][1]) {
        case 'h':
            cmd_calendar_help();
            break;
        case 's':
            show_rules();
            break;
        case 'a':
            if(argc != 3) {
                cmd_calendar_help();
                break;
            }
            add_rule(argv[2]);
            break;
        case 'r':
            if(argc != 3) {
                cmd_calendar_help();
                break;
            }
            remove_rule(argv[2]);
            break;
        case 'c':
            if(argc < 4) {
                cmd_configure_rule_help();
                break;
            }
            if(argc < 5) {
                cmd_configure_rule_help_2(argv[3]);
                break;
            }

            cmd_configure_rule(argv[2], argv[3], argv[4]);
            break;
        default:
            unknown_option(argv[1]);
            break;
    }
}

// Looks at the current time and returns a rule
// if its active at this time.
static const calender_rule_t* get_rule_now() {
    time_elements_t time;
    read_time(&time);

    int day_bit = (1<<6) >> (time.day - 1);
    int month_bit = (1<<11) >> (time.month - 1);

    uint32_t time_in_seconds = time.second + time.minute * 60 + time.hour * 60 * 60;

    for(int i = 0; i < CALENDER_RULE_COUNT; i++) {
        const calender_rule_t* rule = &config_ram.data.calendar[i];
        if(!rule->flags.enabled)
            continue;
        
        if((rule->flags.days_of_week & day_bit) == 0)
            continue;
        
        if((rule->flags.months & month_bit) == 0)
            continue;
        
        uint32_t start =
            ((uint32_t)rule->start_second_high << 1) |
            (uint32_t)rule->flags.start_second_low;

        uint32_t duration = (uint32_t)rule->flags.run_time * 30 * 60;
        uint32_t end = start + duration;

        if (end < 60*60*24) {
            // Normal same-day rule
            if (time_in_seconds >= start && time_in_seconds <= end)
                return rule;
        } else {
            // Midnight rollover
            uint32_t end_wrapped = end - 60*60*24;
            if (time_in_seconds >= start || time_in_seconds <= end_wrapped)
                return rule;
        }
    }

    return NULL;
}

// Current rule state system
// Copys in a new rule when active
// Or writes a disabled rule
const calender_rule_t* current_rule_id = NULL;
calender_rule_t current_rule = {
    .flags.enabled = 0
};

// Code to handle when a rule is deployed
static void dispatch_current_rule() {
    if(current_rule.flags.enabled == 0) {
        // off condition
        neopixel_mode = config_ram.data.neopixel_mode;
        diffuser_set(false);
        diffuser_led(0);
        return;
    }

    // On condition
    neopixel_mode = current_rule.flags.neopixel_mode;
    diffuser_set(true);
    diffuser_led(current_rule.flags.diffuser_light_mode);
}

// Initialize the calender
void calender_initialize() {
    current_rule.flags.enabled = 0;
    current_rule_id = NULL;
    dispatch_current_rule(current_rule);
}

// Update the calender, look for new rules,
// and apply them.
void calendar_update() {
    const calender_rule_t* next_rule = get_rule_now();

    if(next_rule == NULL && current_rule_id != NULL ) {
        current_rule.flags.enabled = 0;
        dispatch_current_rule();
    } else if(next_rule != current_rule_id) {
        current_rule_id = next_rule;
        memcpy(&current_rule, next_rule, sizeof(calender_rule_t));

        dispatch_current_rule();
    }
}