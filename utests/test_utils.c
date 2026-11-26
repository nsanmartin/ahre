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

#include <utests.h>

#include <errno.h>
#include <inttypes.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "../src/utils.h"


static int
test_parse_uintmax_rejects_negative(void) {
    uintmax_t v = 0;
    const char* end = parse_uintmax("-1", &v);
    utest_assert(end == NULL, fail);
    return 0;
fail:
    return 1;
}


static int
test_parse_uintmax_or_throw_clears_or_ignores_stale_errno(void) {
    errno         = ERANGE;
    uintmax_t num = 0;
    const char* s = "1";
    Err err = parse_uintmax_or_throw(&s, &num, 10);
    utest_assert(err == Ok, fail);
    utest_assert(num == 1, fail);
    return 0;
fail:
    return 1;
}


static int
test_parse_intmax_clears_or_ignores_stale_errno(void) {
    char buf[64];
    snprintf(buf, sizeof buf, "%ld", LONG_MAX);

    errno           = ERANGE;
    intmax_t l      = 0;
    const char* end = parse_intmax(buf, &l);
    utest_assert(end != NULL, fail);
    utest_assert(l == LONG_MAX, fail);
    return 0;
fail:
    return 1;
}


static int
test_parse_uintmax_clears_or_ignores_stale_errno(void) {
    char buf[64];
    snprintf(buf, sizeof buf, "%llu", (unsigned long long)ULLONG_MAX);

    errno = ERANGE;
    uintmax_t v = 0;
    const char* end = parse_uintmax(buf, &v);
    utest_assert(end != NULL, fail);
    utest_assert(v == (uintmax_t)ULLONG_MAX, fail);
    return 0;
fail:
    return 1;
}


static int
test_unsigned_to_str_exact_size(void) {
    char buf[8];
    size_t len = 0;
    Err err = unsigned_to_str(123, buf, 3, &len);
    utest_assert(err != Ok, fail);

    err = unsigned_to_str(123, buf, 4, &len);
    utest_assert(err == Ok, fail);
    return 0;
fail:
    return 1;
}


static int
test_int_to_str_exact_size(void) {
    char buf[8];
    size_t len = 0;
    Err err = int_to_str(123, buf, 3, &len);
    utest_assert(err != Ok, fail);
    return 0;
fail:
    return 1;
}


static int
test_int_to_hex_str_exact_size(void) {
    char buf[8];
    size_t len = 0;
    Err err = int_to_hex_str(0x123, buf, 3, &len);
    utest_assert(err != Ok, fail);
    return 0;
fail:
    return 1;
}


static int
test_parse_uintmax_rejects_negative_with_leading_space(void) {
    uintmax_t v     = 0;
    const char* end = parse_uintmax(" -1", &v);
    utest_assert(end == NULL, fail);

    end = parse_uintmax("\t-1", &v);
    utest_assert(end == NULL, fail);
    return 0;
fail:
    return 1;
}


static int
test_parse_uchar_or_throw(void) {
    unsigned char c       = 0;
    const char* str_num_0 = "-1";
    Err err               = parse_uchar_or_throw(&str_num_0, &c, 10);
    utest_assert(err != Ok, fail);

    const char* str_num_1 = "270";
    err                   = parse_uchar_or_throw(&str_num_1, &c, 10);
    utest_assert(err != Ok, fail);

    const char* str_num_2 = "70";
    err                   = parse_uchar_or_throw(&str_num_2, &c, 10);
    utest_assert(err == Ok, fail);
    utest_assert(c == 70, fail);

    return 0;
fail:
    return 1;
}

int
main(void) {
    print_running_test(__FILE__);
    int errors
        = test_parse_uintmax_rejects_negative()
        + test_parse_uintmax_or_throw_clears_or_ignores_stale_errno()
        + test_parse_intmax_clears_or_ignores_stale_errno()
        + test_parse_uintmax_clears_or_ignores_stale_errno()
        + test_unsigned_to_str_exact_size()
        + test_int_to_str_exact_size()
        + test_int_to_hex_str_exact_size()
        + test_parse_uintmax_rejects_negative_with_leading_space()
        + test_parse_uchar_or_throw()
        ;
    print_test_result(errors);
}
