/* Copyright (C) 2026 Nicolas San Martin

This file is part of ahre.

ahre is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License as published by the Free
Software Foundation; either version 3, or (at your option) any later
version.

ahre is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with ahre; see the file LICENSE or see
<https://www.gnu.org/licenses/>.  */

#include <errno.h>
#include <inttypes.h>

#include "utils.h"
#include "generic.h"

Err _err_invalid_conversion_ = "error: invalid conversion";
Err err_invalid_conversion(void) { return _err_invalid_conversion_; }

Err _err_overflow_ = "error: overflow";
Err err_overflow(void) { return _err_overflow_; }

Err _err_no_nun_parsed_ = "warn: no number was parsed";
Err err_no_num_parsed(void) { return _err_no_nun_parsed_; }

const char _base36digits[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";

/* Returnes buffer holds the number in base 36. Not null terminated. */
Err uint_to_base36_str(char* buf, size_t buf_sz, uintmax_t n, size_t len[_1_]) {
    if (buf_sz == 0) return "error: not enough size to convert num to base36 str.";
    *len = 0;
    do {
        *buf++ = _base36digits[n % 36];
        n /= 36;
        --buf_sz;
        ++*len;
    } while (n != 0 && buf_sz);

    if (!buf_sz && n) return "error: not enough size to convert num to base36 str.";
    str_reverse(buf - *len, *len);

    return Ok;
}



Err
unsigned_to_str(uintmax_t ui, char* buf, size_t size , size_t len[_1_]) {
    int printlen = snprintf(buf, size, "%lu", ui);
    if (printlen < 0) return "error: snprintf returned 0";
    if (size_t_le(size, printlen)) return "error: number too large for string buffer";
    try(size_t_from(len, printlen));
    return Ok;
}


Err
int_to_str(intmax_t i, char* buf, size_t size , size_t len[_1_]) {
    int printlen = snprintf(buf, size, "%ld", i);
    if (printlen < 0) return "error: snprintf returned 0";
    if (size_t_le(size, printlen)) return "error: number too large for string buffer";
    try(size_t_from(len, printlen));
    return Ok;
}


Err
int_to_hex_str(intmax_t i, char* buf, size_t size , size_t len[_1_]) {
    int printlen = snprintf(buf, size, "%lx", i);
    if (printlen < 0) return "error: snprintf returned 0";
    if (size_t_le(size, printlen)) return "error: number too large for string buffer";
    try(size_t_from(len, printlen));
    return Ok;
}

const char*
parse_uintmax(const char* tk, uintmax_t umax[_1_]) {
    if (!tk || !*tk) { return NULL; }
    tk = cstr_skip_space(tk);
    if (*tk == '-') return NULL;
    char* endptr = 0x0;
    errno = 0;
    *umax = strtoumax(tk, &endptr, 10);
    if (ERANGE == errno) { return NULL; }
    return endptr == tk ? NULL: endptr;
}


const char*
parse_intmax(const char* tk, intmax_t imax[_1_]) {
    if (!tk || !*tk) { return NULL; }
    char* endptr = 0x0;
    errno = 0;
    *imax = strtol(tk, &endptr, 10);
    if (ERANGE == errno) { return NULL; }
    return endptr == tk ? NULL: endptr;
}

const char*
parse_l(const char* tk, long lptr[_1_]) {
    intmax_t imax;
    const char* endptr = parse_intmax(tk, &imax);
    if (!endptr) return NULL;
    if (imax > LONG_MAX) return NULL;
    *lptr = cast__(long)imax;
    return endptr;
}


Err
parse_uintmax_or_throw(const char** strptr, uintmax_t* num, int base) {
    if (!strptr || !*strptr) return "error: unexpected NULL ptr";
    const char* str = cstr_skip_space(*strptr);
    if (!*str) return "warn: number not given";
    char* endptr = NULL;
    errno = 0;
    *num = strtoumax(str, &endptr, base);
    if (errno == ERANGE)
        return "warn: number out of range";
    if (str == endptr)
        return err_no_num_parsed();
    *strptr = endptr;
    return Ok;
}


Err
parse_size_t_or_throw(const char** strptr, size_t* num, int base) {
    uintmax_t umax;
    try(parse_uintmax_or_throw(strptr, &umax, base));
    try(size_t_from(num, umax));
    return Ok;
}


Err
parse_uchar_or_throw(const char** strptr, unsigned char* num, int base) {
    uintmax_t umax;
    try(parse_uintmax_or_throw(strptr, &umax, base));
    try(uchar_from(num, umax));
    return Ok;
}

Err
parse_intmax_or_throw(const char** strptr, intmax_t* num, int base) {
    if (!strptr || !*strptr) return "error: unexpected NULL ptr";
    const char* str = cstr_skip_space(*strptr);
    if (!*str) return "warn: number not given";
    char* endptr = NULL;
    errno = 0;
    *num = strtoimax(str, &endptr, base);
    if (errno == ERANGE)
        return "warn: number out of range";
    if (str == endptr)
        return err_no_num_parsed();
    *strptr = endptr;
    return Ok;
}


Err
parse_int_or_throw(const char** strptr, int* num, int base) {
    intmax_t imax;
    try( parse_intmax_or_throw(strptr, &imax, base));
    try( int_from(num, imax));
    return Ok;

}


Err
char_from_int(char c[1], int i) {
    if (i < CHAR_MIN || CHAR_MAX < i) return err_invalid_conversion();
    *c = cast__(char)i;
    return Ok;
}



Err
size_t_from_intmax(size_t sz[1], intmax_t imax)
{
    if (imax < 0) return err_invalid_conversion();
    else if (imax > 0 && (uintmax_t)imax > SIZE_MAX) return err_invalid_conversion();
    *sz = cast__(size_t)imax;
    return Ok;
}

Err
size_t_from_uintmax(size_t sz[1], uintmax_t umax)
{
    if (umax > SIZE_MAX) return err_invalid_conversion();
    *sz = cast__(size_t)umax;
    return Ok;
}


Err
int_from_intmax(int i[1], intmax_t imax)
{
    if (imax < INT_MIN || INT_MAX < imax) return err_invalid_conversion();
    *i = cast__(int)imax;
    return Ok;
}


Err
int_from_size_t(int i[1], size_t sz)
{
    if (sz > INT_MAX) return err_invalid_conversion();
    *i = cast__(int)sz;
    return Ok;
}


Err
uint_from_uintmax(unsigned ui[1], uintmax_t uimax)
{
    if (uimax > UINT_MAX) return err_invalid_conversion();
    *ui = cast__(unsigned)uimax;
    return Ok;
}


Err
uchar_from_uintmax(unsigned char uc[1], uintmax_t uimax)
{
    if (uimax > UCHAR_MAX) return err_invalid_conversion();
    *uc = cast__(unsigned char)uimax;
    return Ok;
}


Err
size_t_add_int(size_t s, int i, size_t out[_1_], Err msg) {
    if (i >= 0) {
        size_t ui = cast__(size_t)i;
        if (s > SIZE_MAX - ui)
            return msg;

        *out = s + ui;
        return Ok;
    }

    size_t neg = cast__(size_t)(0u - (unsigned int)i);
    if (s < neg) 
        return msg;

    *out = s - neg;
    return Ok;
}

