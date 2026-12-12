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

/**
 * Str struct is a const char* ptr and a size_t len.
 *
 * + Functions applied to a Str* are `str_.+`,
 * + functions applied to a [const] *   char* are `cstr_.+` (unless the
 *   `str[^_]+`such as strcmp, etc),
 * + functions applied to a [const] char* and a size_t len are `men_.+`
 *   (following examples such as memset, memchr, etc)
 *
 */

#ifndef AHRE_STR_H__
#define AHRE_STR_H__

#include "mem.h"

#include <ctype.h>
#include <errno.h>
#include <time.h>
#include <strings.h>
#include <stdint.h>

#include "error.h"

#define Hotl_Buf_T char
#include <hotl/buf.h>

typedef BufOf(char) Str;
typedef Str* StrPtr;

size_t djb2_k33_case(const char* str, size_t len);

int mem_cmp(const char* m1, size_t l1, const char* m2, size_t l2);
int mem_cmp_case(const char* m1, size_t l1, const char* m2, size_t l2);

static inline int str_cmp(const Str* x, const Str* y) {
    if (x == y) return 0;
    if (x == NULL || y == NULL) {
        if (x) {
            if (!x->items || !x->len) return 0;
            return 1;
        }
        if (y) {
            if (!y->items || !y->len) return 0;
            return -1;
        }
    }
    return mem_cmp(x->items, x->len, y->items, y->len);
}
#define Hotl_Arl_T Str
#define Hotl_Arl_T_Clean buffn(char,clean)
#define Hotl_Arl_T_Cmp str_cmp
#include <hotl/arl.h>


#define Hotl_Arl_T char
#include <hotl/arl.h>


#define Hotl_Arl_T ArlOf(Str)
#define Hotl_Arl_T_Clean arlfn(Str,clean)
#include <hotl/arl.h>


typedef struct {
	const char* items;
	size_t      len;
} StrView;

#define Hotl_Arl_T StrView
#include <hotl/arl.h>

typedef StrView (*StrViewProvider)(void);


#define _1__ 1

/* char fn */
static inline bool is_visible(char c) { return !isspace(c); }


/* mem fns */

Err         mem_fwrite(const char* mem, size_t len, FILE* stream);
bool        mem_eq_case(const char* m1, size_t l1, const char* m2, size_t l2);
bool        mem_is_all_space(const char* data, size_t len);
bool        mem_skip_space_inplace(const char* data[_1__], size_t len[_1__]);
char*       mem_is_whitespace(char* s, size_t len);
const char* mem_to_dup_str(const char* data, size_t len);
size_t      mem_count_ocurrencies(char* data, size_t len, char c);
int         memstr_cmp(const char* mem, size_t len, const char* cstr);
Err         mem_convert_to_utf8(
    const char* inbuf,
    const size_t inlen,
    const char* charset,
    const char* outbuf[_1__],
    size_t outlen[_1__]
);
size_t mem_count_utf8(const char* s, size_t len);

#define lit_write__(Lit, Stream) mem_fwrite(Lit,lit_len__(Lit), Stream)


/* cstr fns */

StrView     cstr_split_word(const char* s[_1__]);
bool        cstr_mem_eq_case(const char* cstr, const char* mem, size_t len);
bool        cstr_starts_with(const char* s, const char* t);
bool        str_startswith(StrView s, StrView v);
bool        str_endswith(StrView s, StrView v);
const char* cstr_cat_dup(const char* s, const char* t);
const char* cstr_mem_cat_dup(const char* s, const char* t, size_t tlen);
//TODO1: replace all space functions by uspace (unicode) space functions
const char* cstr_next_space(const char* l);
const char* cstr_skip_space(const char* s);
const char* cstr_trim_space(char* s);
const char* csubword_match(const char* s, const char* cmd, size_t len);
void        cstr_replace_char_inplace(char* s, char from, char to);


/* strview fns */

Err         strview_join_lines_to_str(StrView view, Str out[_1__]);
StrView     strview_from_arl_of_char(const ArlOf(char) a[_1__]);
StrView     strview_from_cstr(const char* s);
StrView     strview_from_mem(const char* s, size_t len);
StrView     strview_from_mem_trim(const char* s, size_t len);
StrView     strview_from_str(const Str s);
StrView     strview_from_str_ptr(const Str s[_1__]);
StrView     strview_from_strview_ptr(const StrView s[_1__]);
StrView     strview_id(const StrView v);
StrView     strview_split_line(StrView text[_1__]);
StrView     strview_split_word(StrView s[_1__]);
StrView     strview_split_alpha(StrView s[_1__]);
StrView     strview_split_digits(StrView s[_1__]);
StrView     strview_split_alnum(StrView s[_1__]);
StrView     strview_rsplit(StrView s[_1__], char c);
StrView     strview_split(StrView s[_1__], char c);
StrView     strview_split_utf8_word(StrView s[_1__]);
StrView     strview_split_alpha(StrView s[_1__]);
bool        strview_is_empty(const StrView s[_1__]);
bool        strview_skip_space_inplace(StrView s[_1__]);
bool        strview_trim_space_inplace(StrView s[_1__]);
const char* strview_beg(const StrView s[_1__]);
const char* strview_end(const StrView s[_1__]);
size_t      strview_len(const StrView s[_1__]);
void        strview_trim_space_in_place(StrView s[_1__]);
void        strview_trim_space_left(StrView s[_1__]);
size_t      strview_trim_left_utf8_space(StrView s[_1__]);
size_t      strview_trim_right_utf8_space(StrView s[_1__]);
size_t      strview_trim_utf8_space(StrView s[_1__]);
static inline
size_t      strview_count_utf8(StrView s) { return mem_count_utf8(s.items, s.len); }

#define svl(LitStr) _Generic((LitStr), char*: strview_from_mem(LitStr, (sizeof(LitStr)-1)))

#define strview_from__(P) _Generic((P),\
    Str                : strview_from_str,\
    Str*               : strview_from_str_ptr,\
    StrView            : strview_id,\
    StrView*           : strview_from_strview_ptr,\
    ArlOf(char)*       : strview_from_arl_of_char,\
    char*              : strview_from_cstr,\
    const Str*         : strview_from_str_ptr,\
    const StrView*     : strview_from_strview_ptr,\
    const ArlOf(char)* : strview_from_arl_of_char,\
    const char*        : strview_from_cstr\
)(P)

#define sv(...) \
    GET_MACRO__(NULL,__VA_ARGS__,strview_from_mem,strview_from__,skip__)(__VA_ARGS__)


/* str fns */

Err    null_terminated_str_from_mem(const char* mem, size_t len, Str out[_1__]);
Err    str_append_datetime_now(Str [_1__]);
Err    str_append_timespec(Str out[_1__], struct timespec ts[_1__]);
Err    str_append_ui_as_base10(Str buf[_1__], uintmax_t ui);
Err    str_append_ui_as_base36(Str buf[_1__], uintmax_t ui);
Err str_append_file(Str s[1], const char* filename);
Err    str_replace_char_inplace(Str s[_1__], char from, char to);
bool   str_contains(Str s[_1__], char c);
bool   str_startswith_mem(StrView s, const char* mem, size_t len);
size_t str_append_flip(const char* mem, size_t size, size_t nmemb, Str out[_1__]) ;
void   str_trim_space(StrView* l);


#define str_clean buffn(char,clean)
#define str_reset buffn(char,reset)
#define str_at buffn(char,at)


/* returns true on error */
bool str_append_strview__(Str b[_1__], const StrView v);
bool str_append_strview_2_(Str s[_1__], const StrView t, const StrView u);

#define str_append(S,P) (\
    (str_append_strview__(S,sv(P))\
    ? err_fmt("error: str_append failure ("__FILE__":%d)", __LINE__) : Ok))

#define str_append_z str_append

#define str_append_ln(S,P) (\
    (str_append_strview_2_(S,sv(P),svl("\n"))\
    ? err_fmt("error: str_append_z failure ("__FILE__":%d)", __LINE__) : Ok))

#define str_append_2(S,P,Q) (\
    (str_append_strview_2_(S,sv(P),sv(Q))\
    ? err_fmt("error: str_append_z failure ("__FILE__":%d)", __LINE__) : Ok))

int strview_strview_cmp (StrView* s, StrView* t);
int strview_strview_cmp_case (StrView* s, StrView* t);
bool strview_strview_eq (StrView s, StrView t);
#define str_eq(S, T) strview_strview_eq (sv(S), sv(T))
bool strview_strview_eq_case (StrView s, StrView t);
#define str_eq_case(S, T) strview_strview_eq_case(sv(S), sv(T))

void str_swap(Str s[_1__], Str t[_1__]);
Err urlstr_to_path_append(StrView url, Str out[_1__]);
bool str_match_last(Str s[_1__], char c);
#endif
