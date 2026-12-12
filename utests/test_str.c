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

#include "../src/str.h"


static int
test_mem_cmp_same_pointer(void) {
    /* shortcut path: m1 == m2 -> 0 */
    const char* s = "hello";
    utest_assert(mem_cmp(s, 5, s, 5) == 0, fail);

    char arr[] = "abc";
    utest_assert(mem_cmp(arr, 3, arr, 3) == 0, fail);

    return 0;
fail:
    return 1;
}


static int
test_mem_cmp_equal_content(void) {
    /* distinct buffers, same content -> content-comparison path */
    char a[] = "hello";
    char b[] = "hello";
    utest_assert(mem_cmp(a, 5, b, 5) == 0, fail);

    utest_assert(mem_cmp("hello", 5, "hello", 5) == 0, fail);
    utest_assert(mem_cmp("", 0, "", 0) == 0, fail);

    /* case-insensitive (strncasecmp semantics) */
    utest_assert(mem_cmp("HELLO", 5, "hello", 5) < 0, fail);
    utest_assert(mem_cmp("HeLLo", 5, "hEllO", 5) < 0, fail);
    utest_assert(mem_cmp("A", 1, "a", 1) < 0, fail);
    utest_assert(mem_cmp_case("HELLO", 5, "hello", 5) == 0, fail);
    utest_assert(mem_cmp_case("HeLLo", 5, "hEllO", 5) == 0, fail);
    utest_assert(mem_cmp_case("A", 1, "a", 1) == 0, fail);

    /* case-insensitive prefix, different lengths */
    utest_assert(mem_cmp("ABCD", 4, "abc", 3) < 0, fail);
    utest_assert(mem_cmp("abc", 3, "ABCD", 4) > 0, fail);
    utest_assert(mem_cmp_case("ABCD", 4, "abc", 3) > 0, fail);
    utest_assert(mem_cmp_case("abc", 3, "ABCD", 4) < 0, fail);

    return 0;
fail:
    return 1;
}


static int
test_mem_cmp_same_length_diff_content(void) {
    /* first is lexicographically smaller */
    utest_assert(mem_cmp("abc", 3, "abd", 3) < 0, fail);
    utest_assert(mem_cmp("abc", 3, "xbc", 3) < 0, fail);
    utest_assert(mem_cmp("ABC", 3, "abd", 3) < 0, fail);

    /* first is lexicographically larger */
    utest_assert(mem_cmp("abd", 3, "abc", 3) > 0, fail);
    utest_assert(mem_cmp("xbc", 3, "abc", 3) > 0, fail);
    utest_assert(mem_cmp("ABD", 3, "abc", 3) < 0, fail);
    utest_assert(mem_cmp_case("ABD", 3, "abc", 3) > 0, fail);

    /* single differing byte at the tail */
    utest_assert(mem_cmp("abcd", 4, "abce", 4) < 0, fail);
    utest_assert(mem_cmp("abce", 4, "abcd", 4) > 0, fail);

    return 0;
fail:
    return 1;
}


static int
test_mem_cmp_different_lengths(void) {
    /* case-insensitive prefix matches; first longer -> exactly 1 */
    utest_assert(mem_cmp("abcd", 4, "abc", 3) == 1, fail);
    utest_assert(mem_cmp("abcdef", 6, "abc", 3) == 1, fail);
    utest_assert(mem_cmp("ABC", 3, "ab", 2) < 0, fail);
    utest_assert(mem_cmp_case("ABC", 3, "ab", 2) > 0, fail);

    /* prefix matches; first shorter -> exactly -1 */
    utest_assert(mem_cmp("abc", 3, "abcd", 4) == -1, fail);
    utest_assert(mem_cmp("abc", 3, "abcdef", 6) == -1, fail);
    utest_assert(mem_cmp("ab", 2, "ABC", 3) > 0, fail);
    utest_assert(mem_cmp_case("ab", 2, "ABC", 3) < 0, fail);

    /* empty vs non-empty */
    utest_assert(mem_cmp("", 0, "a", 1) == -1, fail);
    utest_assert(mem_cmp("a", 1, "", 0) == 1, fail);

    /* content differs within min(l1,l2): content result wins over length */
    utest_assert(mem_cmp("abd", 3, "abcd", 4) > 0, fail);
    utest_assert(mem_cmp("abc", 3, "abd", 4) < 0, fail);

    return 0;
fail:
    return 1;
}


static int
test_mem_cmp_antisymmetry(void) {
    /* sign(cmp(a,b)) must be the opposite of sign(cmp(b,a)).
     * strncasecmp's exact magnitude is implementation-defined, so we
     * only compare signs, not raw values. */
    struct {
        const char* a;
        size_t      la;
        const char* b;
        size_t      lb;
    } pairs[] = {
        { "abc",   3, "abd",   3 },
        { "abcd",  4, "abc",   3 },
        { "abc",   3, "abcd",  4 },
        { "",      0, "a",     1 },
        { "a",     1, "",      0 },
        { "HELLO", 5, "hello", 5 },
        { "xyz",   3, "abc",   3 },
        { "AbC",   3, "aBd",   3 },
    };

    for (size_t i = 0; i < sizeof(pairs)/sizeof(pairs[0]); ++i) {
        int fwd = mem_cmp(pairs[i].a, pairs[i].la, pairs[i].b, pairs[i].lb);
        int rev = mem_cmp(pairs[i].b, pairs[i].lb, pairs[i].a, pairs[i].la);
        utest_assert((fwd == 0 && rev == 0)
                  || (fwd <  0 && rev >  0)
                  || (fwd >  0 && rev <  0), fail);
    }

    return 0;
fail:
    return 1;
}


static int
test_str_cmp_0(void) {
    Str* s = NULL;
    Str* t = NULL;

    utest_assert(str_cmp(s, t) == 0, fail);

    s = &(Str){.items="", .len=0};
    utest_assert(str_cmp(s, t) == 0, fail);

    t = &(Str){.items="", .len=0};
    utest_assert(str_cmp(s, t) == 0, fail);

    s = NULL;
    utest_assert(str_cmp(s, t) == 0, fail);

    t = &(Str){.items="foo", .len=3};
    utest_assert(str_cmp(s, t) < 0, fail);

    s = &(Str){.items="bar", .len=3};
    utest_assert(str_cmp(s, t) < 0, fail);

    t = &(Str){.items="a", .len=1};
    utest_assert(str_cmp(s, t) > 0, fail);

    return 0;
fail:
    return 1;
}


static int
test_djb2_k33_case(void) {
    utest_assert(djb2_k33_case("DIV", 3) == djb2_k33_case("div", 3), fail);
    utest_assert(djb2_k33_case("DiV", 3) == djb2_k33_case("dIv", 3), fail);
    utest_assert(djb2_k33_case("a",   1) == djb2_k33_case("A",   1), fail);
    /* a fresh equivalent key must land in the same bucket */
    utest_assert((djb2_k33_case("SECTION", 7) % 64) ==
                 (djb2_k33_case("section", 7) % 64), fail);
    return 0;
fail:
    return 1;
}


int main(void) {
    print_running_test(__FILE__);
    int errors
        = test_mem_cmp_same_pointer()
        + test_mem_cmp_equal_content()
        + test_mem_cmp_same_length_diff_content()
        + test_mem_cmp_different_lengths()
        + test_mem_cmp_antisymmetry()
        + test_str_cmp_0()
        + test_djb2_k33_case()
        ;
    print_test_result(errors);
}
