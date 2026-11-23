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

Err _err_invalid_conversion_ = "error: invalid conversion";
Err err_invalid_conversion(void) { return _err_invalid_conversion_; }

Err _err_overflow_ = "error: overflow";
Err err_overflow(void) { return _err_overflow_; }


const char _base36digits[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";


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

Err int_to_hex_str(intmax_t i, char* buf, size_t size , size_t len[_1_]) {
    int printlen = snprintf(buf, size, "%lx", i);
    if (printlen < 0) return "error: snprintf returned 0";
    if (lt__(size, printlen)) return "error: number too large for string buffer";
    *len = cast__(size_t)printlen;
    return Ok;
}

const char* parse_uintmax(const char* tk, uintmax_t* ullp) {
    if (!tk || !*tk) { return NULL; }
    char* endptr = 0x0;
    *ullp = strtoull(tk, &endptr, 10);
    if (ERANGE == errno && ULLONG_MAX == *ullp) { return NULL; }
    return endptr == tk ? NULL: endptr;
}


const char* parse_l(const char* tk, long lptr[_1_]) {
    if (!tk || !*tk) { return NULL; }
    char* endptr = 0x0;
    *lptr = strtol(tk, &endptr, 10);
    if (ERANGE == errno && (LONG_MAX == *lptr || LONG_MIN == *lptr)) { return NULL; }
    return endptr == tk ? NULL: endptr;
}


Err parse_size_t_or_throw(const char** strptr, size_t* num, int base) {
    if (!strptr || !*strptr) return "error: unexpected NULL ptr";
    const char* str = cstr_skip_space(*strptr);
    if (!*str) return "number not given";
    if (!isalnum(*str)) return "number must consist in alnum chars";
    char* endptr = NULL;
    *num = strtoull(str, &endptr, base);
    if (errno == ERANGE)
        return "warn: number out of range";
    if (str== endptr)
        return "warn: number could not be parsed";
    if (*num > SIZE_MAX) 
        return "warn: number out of range (exceeds size max)";
    *strptr = endptr;
    return Ok;
}


Err parse_intmax_err(const char* tk, intmax_t imax[_1_], const char* endptr[_1_]) {
    if (!tk) return "error parsing ll: NULL received";
    if (!*tk) return "error parsing ll: \"\\0\" received";
    errno = 0;
    *imax = strtoimax(tk, (char**)endptr, 10);
    if (ERANGE == errno && (INTMAX_MAX == *imax || INTMAX_MIN == *imax))
       return err_fmt("error: %s", strerror(errno));
    return Ok;
}


Err parse_size_t_err(const char* tk, size_t out[_1_], const char* endptr[_1_], int base) {
    if (!tk) return "error parsing size_t: NULL received";
    if (!*tk) return "error parsing size_t: \"\\0\" received";
    errno = 0;
    long long unsigned llu = strtoull(tk, (char**)endptr, base);
    if (ERANGE == errno) return err_fmt("error: %s", strerror(errno));
    if (llu > SIZE_MAX) return "error: size_t too small for num";
    *out = (size_t)llu;
    return Ok;
}

Err
char_from_int(char c[1], int i) {
    if (i < CHAR_MIN || CHAR_MAX < i) return err_invalid_conversion();
    *c = (char)i;
    return Ok;
}



Err
size_t_from_intmax(size_t sz[1], intmax_t imax)
{
    if (imax < 0) return err_invalid_conversion();
    else if (imax > 0 && (uintmax_t)imax > SIZE_MAX) return err_invalid_conversion();
    *sz = (size_t)imax;
    return Ok;
}


Err
int_from_intmax(int i[1], intmax_t imax)
{
    if (imax < INT_MIN || INT_MAX < imax) return err_invalid_conversion();
    *i = (int)imax;
    return Ok;
}


Err
int_from_size_t(int i[1], size_t sz)
{
    if (sz > INT_MAX) return err_invalid_conversion();
    *i = (int)sz;
    return Ok;
}


Err
uint_from_uintmax(unsigned ui[1], uintmax_t uimax)
{
    if (uimax > UINT_MAX) return err_invalid_conversion();
    *ui = (unsigned)uimax;
    return Ok;
}


