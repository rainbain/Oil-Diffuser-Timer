/**
 * @file time_sys.c
 * @brief Oil Diffuser Time System
 *
 * Uses the RTC to deliver time, and provides helper functions
 * for manipulating time.
 *
 * @author Samuel Fitzsimons (rainbain)
 * @date 2025
 * @license GPLv2 (see LICENSE file)
 */
#include "time_sys.h"

#include "console.h"

#include "i2c_hal.h"

#include "config.h"

#include <string.h>
#include <stdlib.h>

#define DS3231_ADDR 0b1101000

static const char* DST_STR[] = {
    "NONE", "US", "EU", "AU"
};

static void cmd_time_help() {
    console_puts("Control Time Itself"); console_newline();
    console_puts(" -h - Display Help."); console_newline();
    console_puts(" -t - Get current time."); console_newline();
    console_puts(" -s YYYY-MM-DD HH:MM:SS - Set time"); console_newline();
    console_puts(" -d <OPTIONAL> - Get or set daylight saving time."); console_newline();
}

static void unknown_option(const char* op) {
    console_puts("Unknown option ");
    console_puts(op);
    console_newline();
}

static void print_time() {
    time_elements_t time;
    char time_string[20];
    read_time(&time);
    time_to_string(&time, time_string);
    console_puts(time_string);
    console_newline();
}

void cmd_time(int argc, char **argv) {
    if(argc < 2) {
        cmd_time_help();
        return;
    }

    if(strlen(argv[1]) == 0 || argv[1][0] != '-') {
        unknown_option(argv[1]);
        return;
    }

    switch(argv[1][1]) {
        case 'h':
            cmd_time_help();
            break;
        case 't': {
            print_time();
            break;
        }
        case 's': {
            if(argc < 4) {
                cmd_time_help();
                break;
            }

            char time_string[20];
            if(strlen(argv[2]) != 10) {
                unknown_option(argv[2]);
                break;
            }
            if(strlen(argv[3]) != 8) {
                unknown_option(argv[3]);
                break;
            }
            memcpy(time_string, argv[2], 10);
            time_string[10] = ' ';
            memcpy(time_string+11, argv[3], 8);


            time_elements_t time;
            if(string_to_time(time_string, &time) != 0){
                unknown_option(time_string);
                break;
            }

            remove_dst(&time);

            set_time_raw(&time);
            break;
        }
        case 'd':
            // If no arguments print options
            if(argc < 3) {
                console_puts("Current: ");
                console_puts(dst_to_string(config_ram.data.dst));
                console_newline();
                console_puts("Possible: ");
                for(int i = 0; i < sizeof(DST_STR) / sizeof(DST_STR[0]); i++) {
                    console_puts(DST_STR[i]);
                    if(i != sizeof(DST_STR) / sizeof(DST_STR[0]) - 1) {
                        console_puts(", ");
                    }
                }
                console_newline();
                break;
            }

            dst_rule_t new_rule = string_to_dst(argv[2]);
            if(new_rule == DST_INVALID) {
                unknown_option(argv[2]);
                break;
            }

            config_ram.data.dst = new_rule;

            console_puts("New Time: ");
            print_time();
            break;
        default:
            unknown_option(argv[1]);
    }
}

static uint8_t bcd_to_dec(uint8_t bcd)
{
    return ((bcd >> 4) * 10) + (bcd & 0x0F);
}

static uint8_t dec_to_bcd(uint8_t v) {
    return ((v / 10) << 4) | (v % 10);
}

void read_time_raw(time_elements_t* time) {
    uint8_t buf[7];

    // Read registers 0x00–0x06
    i2c_write_read(DS3231_ADDR, 0x00, buf, 7);

    time->second = bcd_to_dec(buf[0] & 0x7F);
    time->minute = bcd_to_dec(buf[1] & 0x7F);

    // Hour settings
    // assumes 24-hour mode
    time->hour = bcd_to_dec(buf[2] & 0x3F);

    time->day   = buf[3] & 0x07;
    time->date  = bcd_to_dec(buf[4] & 0x3F);
    time->month = bcd_to_dec(buf[5] & 0x1F);

    // DS3231 year is offset from 2000
    time->year  = 2000 + bcd_to_dec(buf[6]);
}

void set_time_raw(const time_elements_t* time) {
    uint8_t buf[8];

    // Start register address
    buf[0] = 0x00;

    buf[1] = dec_to_bcd(time->second) & 0x7F;
    buf[2] = dec_to_bcd(time->minute) & 0x7F;
    buf[3] = dec_to_bcd(time->hour) & 0x3F;
    buf[4] = time->day & 0x07;
    buf[5] = dec_to_bcd(time->date) & 0x3F;
    buf[6] = dec_to_bcd(time->month) & 0x1F;
    buf[7] = dec_to_bcd(time->year - 2000);

    i2c_write(DS3231_ADDR, buf, 8);
}

uint8_t compute_day_of_week(uint16_t y, uint8_t m, uint8_t d) {
    static const uint8_t t[] = { 0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4 };

    if (m < 3)
        y -= 1;

    uint8_t w = (y + y/4 - y/100 + y/400 + t[m-1] + d) % 7;

    // Convert: 0=Sunday → 1=Sunday ... 7=Saturday
    return (w == 0) ? 1 : (w + 1);
}


static uint8_t is_leap_year(uint16_t year) {
    return ((year % 4 == 0 && year % 100 != 0) || (year % 400 == 0));
}

static uint8_t days_in_month(uint8_t month, uint16_t year) {
    static const uint8_t days[] = {
        31,28,31,30,31,30,31,31,30,31,30,31
    };
    if (month == 2 && is_leap_year(year)) return 29;
    return days[month - 1];
}

static uint8_t is_dst_us(const time_elements_t* t) {
    if (t->month < 3 || t->month > 11) return 0;
    if (t->month > 3 && t->month < 11) return 1;

    // March: second Sunday
    if (t->month == 3) {
        uint8_t second_sunday = 14 - ((t->date - t->day + 7) % 7);
        return (t->date >= second_sunday);
    }

    // November: first Sunday
    uint8_t first_sunday = 7 - ((t->date - t->day + 7) % 7);
    return (t->date < first_sunday);
}

static uint8_t is_dst_eu(const time_elements_t* t) {
    if (t->month < 3 || t->month > 10) return 0;
    if (t->month > 3 && t->month < 10) return 1;

    uint8_t last_sunday = days_in_month(t->month, t->year) -
                          ((t->day - 1) % 7);

    if (t->month == 3)  return (t->date >= last_sunday);
    if (t->month == 10) return (t->date < last_sunday);
    return 0;
}

static uint8_t is_dst_au(const time_elements_t* t) {
    if (t->month > 10 || t->month < 4) return 1;
    if (t->month > 4 && t->month < 10) return 0;

    uint8_t first_sunday = 7 - ((t->date - t->day + 7) % 7);

    if (t->month == 10) return (t->date >= first_sunday);
    if (t->month == 4)  return (t->date < first_sunday);
    return 0;
}

void apply_dst(time_elements_t* t) {
    uint8_t dst_active = 0;

    switch (config_ram.data.dst) {
        case DST_US: dst_active = is_dst_us(t); break;
        case DST_EU: dst_active = is_dst_eu(t); break;
        case DST_AU: dst_active = is_dst_au(t); break;
        default: return;
    }

    if (!dst_active) return;

    t->hour++;

    if (t->hour >= 24) {
        t->hour = 0;
        t->date++;
        t->day = (t->day % 7) + 1;

        if (t->date > days_in_month(t->month, t->year)) {
            t->date = 1;
            t->month++;

            if (t->month > 12) {
                t->month = 1;
                t->year++;
            }
        }
    }
}

void remove_dst(time_elements_t* t) {
    uint8_t dst_active = 0;

    switch (config_ram.data.dst) {
        case DST_US: dst_active = is_dst_us(t); break;
        case DST_EU: dst_active = is_dst_eu(t); break;
        case DST_AU: dst_active = is_dst_au(t); break;
        default: return;
    }

    if (!dst_active) return;

    if (t->hour == 0) {
        t->hour = 23;
        t->date--;
        t->day = (t->day == 1) ? 7 : (t->day - 1);

        if (t->date == 0) {
            t->month--;
            if (t->month == 0) {
                t->month = 12;
                t->year--;
            }
            t->date = days_in_month(t->month, t->year);
        }
    } else {
        t->hour--;
    }
}


void read_time(time_elements_t* time) {
    // Reset i2c each time to be safe
    i2c_initialize();

    read_time_raw(time);
    apply_dst(time);
}

static char* write_2d(char* p, uint8_t v) {
    *p++ = '0' + (v / 10);
    *p++ = '0' + (v % 10);
    return p;
}

static char* write_4d(char* p, uint16_t v) {
    char buf[6];
    itoa(v, buf, 10);

    size_t len = strlen(buf);
    for (size_t i = 0; i < 4 - len; i++)
        *p++ = '0';

    strcpy(p, buf);
    return p + len;
}

void time_hms_to_string(const time_elements_t* t, char* out)
{
    char* p = out;

    p = write_2d(p, t->hour);
    *p++ = ':';
    p = write_2d(p, t->minute);
    *p++ = ':';
    p = write_2d(p, t->second);

    *p = '\0';
}

void time_to_string(const time_elements_t* t, char* out)
{
    char* p = out;

    p = write_4d(p, t->year);
    *p++ = '-';
    p = write_2d(p, t->month);
    *p++ = '-';
    p = write_2d(p, t->date);
    *p++ = ' ';

    time_hms_to_string(t, p);
}

int string_to_hms(const char* s, time_elements_t* t)
{
    /* Expected format: HH:MM:SS */
    if (s[2] != ':' || s[5] != ':')
        return -1;

    t->hour   = atoi(s);
    t->minute = atoi(s + 3);
    t->second = atoi(s + 6);

    if (t->hour   < 0 || t->hour   > 23) return -1;
    if (t->minute < 0 || t->minute > 59) return -1;
    if (t->second < 0 || t->second > 59) return -1;

    return 0;
}

// Returns 0 on success, -1 on format/range error
int string_to_time(const char* s, time_elements_t* t) {
    /* Minimal structural checks */
    if (s[4]  != '-' || s[7]  != '-' ||
        s[10] != ' ' ||
        s[13] != ':' || s[16] != ':')
        return -1;

    t->year  = atoi(s);
    t->month = atoi(s + 5);
    t->date  = atoi(s + 8);

    if (t->month < 1 || t->month > 12) return -1;
    if (t->date  < 1 || t->date  > 31) return -1;

    if (string_to_hms(s + 11, t) < 0)
        return -1;

    t->day = compute_day_of_week(t->year, t->month, t->date);
    return 0;
}

const char* dst_to_string(dst_rule_t dst) {
    if(dst >= sizeof(DST_STR) / sizeof(DST_STR[0])) {
        return "INVALID";
    }
    return DST_STR[dst];
}

dst_rule_t string_to_dst(const char* string) {
    for(int i = 0; i < sizeof(DST_STR) / sizeof(DST_STR[0]); i++) {
        if(strcmp(string, DST_STR[i]) == 0) {
            return i;
        }
    }
    return DST_INVALID;
}