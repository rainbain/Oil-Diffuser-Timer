/**
 * @file libc.c
 * @brief Oil diffuser LIBC
 *
 * I did not want to use libc for space,
 * So I have implementations of the libc functions here.
 *
 * @author Samuel Fitzsimons (rainbain)
 * @date 2025
 * @license GPLv2 (see LICENSE file)
 */

#include <stddef.h>
#include <stdint.h>

void *memset(void *s, int c, size_t n) {
    uint8_t* start = (uint8_t*)s;
    uint8_t* end = start + n;

    while(end > start) {
        *start++ = c;
    }

    return s;
}

void * memcpy ( void * d, const void * s, size_t num ) {
    uint8_t* start = (uint8_t*)d;
    const uint8_t* source = (uint8_t*)s;
    uint8_t* end = start + num;

    while(end > start) {
        *start++ = *source++;
    }

    return d;
}

char* strcpy(char* destination, const char* source) {
    char* dest_ptr = destination;

    while (*source != '\0') {
        *dest_ptr++ = *source++;
    }
    
    *dest_ptr = '\0';  // Null-terminate the destination string

    return destination;
}

size_t strlen ( const char * str ) {
    const char *s = str;
    while (*s != '\0') {
        s++;
    }
    return s - str;  // Number of characters before the null terminator
}

int strcmp(const char *a, const char *b)
{
    while (*a && (*a == *b)) {
        a++;
        b++;
    }
    return (unsigned char)*a - (unsigned char)*b;
}

char *itoa(int value, char *buf, int base)
{
    char *p = buf;
    int negative = 0;

    if (value == 0) {
        *p++ = '0';
        *p = '\0';
        return buf;
    }

    if (value < 0) {
        negative = 1;
        value = -value;
    }

    /* Generate digits in reverse order */
    while (value > 0) {
        *p++ = '0' + (value % 10);
        value /= 10;
    }

    if (negative)
        *p++ = '-';

    *p = '\0';

    /* Reverse string */
    for (char *a = buf, *b = p - 1; a < b; a++, b--) {
        char tmp = *a;
        *a = *b;
        *b = tmp;
    }

    return buf;
}

int atoi(const char *nptr)
{
    int sign = 1;
    int result = 0;

    /* Skip leading whitespace */
    while (*nptr == ' ' || *nptr == '\t' || *nptr == '\n' ||
           *nptr == '\r' || *nptr == '\f' || *nptr == '\v') {
        nptr++;
    }

    /* Optional sign */
    if (*nptr == '-') {
        sign = -1;
        nptr++;
    } else if (*nptr == '+') {
        nptr++;
    }

    /* Convert digits */
    while (*nptr >= '0' && *nptr <= '9') {
        result = result * 10 + (*nptr - '0');
        nptr++;
    }

    return sign * result;
}
