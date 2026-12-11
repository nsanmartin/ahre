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

#ifndef __UTILS_AHRE_H__
#define __UTILS_AHRE_H__

#include <ctype.h>
#include <stddef.h>
#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>
#include <unistd.h>
#include <limits.h>

#include "mem.h"
#include "error.h"

#define _1_ 1
#define UINT_TO_STR_BUFSZ 64
#define INT_TO_STR_BUFSZ    64

Err err_invalid_conversion(void);
Err err_overflow(void);
Err err_no_num_parsed(void);

#define isnull(StructWithPtr) (((StructWithPtr).ptr) == NULL)
Err         parse_uintmax_or_throw(const char** strptr, uintmax_t* num, int base);
Err         parse_uchar_or_throw(const char** strptr, unsigned char* num, int base);
Err         parse_size_t_or_throw(const char** strptr, size_t* num, int base) ;
Err         parse_intmax_or_throw(const char** strptr, intmax_t* num, int base);
Err         parse_int_or_throw(const char** strptr, int* num, int base);
Err         uint_to_base36_str(char* buf, size_t buf_sz, uintmax_t n, size_t len[_1_]);
Err         int_to_hex_str(intmax_t i, char* buf, size_t size , size_t len[_1_]);
const char* parse_l(const char* tk, long lptr[_1_]);
const char* parse_uintmax(const char* tk, uintmax_t umax[_1_]);
const char* parse_intmax(const char* tk, intmax_t imax[_1_]);

static inline bool   file_exists(const char* filename) { return !access(filename, F_OK); }
static inline size_t size_t_min(size_t x, size_t y) { return x <= y ? x : y; }
static inline size_t size_t_max(size_t x, size_t y) { return x >= y ? x : y; }

Err char_from_int(char c[1], int i);
Err int_from_intmax(int i[1], intmax_t imax);
Err int_from_size_t(int i[1], size_t sz);
Err size_t_from_intmax(size_t sz[1], intmax_t imax);
Err size_t_from_uintmax(size_t sz[1], uintmax_t umax);
Err uchar_from_uintmax(unsigned char uc[1], uintmax_t uimax);
Err uint_from_uintmax(unsigned ui[1], uintmax_t uimax);


Err size_t_add_int(size_t s, int i, size_t out[_1_], Err msg);


#define cast__(T) (T)

#define typeof_max__(X) _Generic((X),\
    int     : INT_MAX,\
    size_t  : SIZE_MAX,\
    unsigned: UINT_MAX\
)


#define _less_than_(AType, A, BType, B) \
    (  (typeof_max__(A) >= typeof_max__(B) && (A < (AType)B)) \
    || (typeof_max__(A) <  typeof_max__(B) && ((BType)A < (AType)B)) )


#define _less_than_eq_(AType, A, BType, B) \
    (  (typeof_max__(A) >= typeof_max__(B) && (A <= (AType)B)) \
    || (typeof_max__(A) <  typeof_max__(B) && ((BType)A <= (AType)B)) )


static inline bool _size_t_lt_int_(size_t s, int i) {
    return i > 0 && _less_than_(size_t, s, int, i);
}

static inline bool size_t_le_int(size_t s, int i) {
    return i > 0 && _less_than_eq_(size_t, s, int, i);
}

#define lt__(A,B) \
    _Generic((A),\
            size_t:_Generic((B),\
                int: _size_t_lt_int_ \
                )\
            )(A,B)

#define size_t_le(A,B) _Generic((B),\
    int: size_t_le_int \
)(A,B)


#define abs_int__(I) (1+(int)(1+I))





#define skip__(X)
#define GET_MACRO__(_1,_2,_3,NAME,...) NAME

static inline void set_flag(unsigned flags[_1_], unsigned mask, bool value) {
    if (value) *flags |= mask;
    else *flags &= ~mask;
}

#define lit_len__(Lit) (Lit == NULL ? 0 : sizeof(Lit)-1)

typedef const char const_char;
#define Hotl_Buf_T const_char
#include <hotl/buf.h>

#define Hotl_Arl_T size_t
#include <hotl/arl.h>

typedef const char* cstr_view;
#define Hotl_Arl_T cstr_view
#include <hotl/arl.h>

typedef const char* const_cstr;
static inline void const_cstr_free(const_cstr* p) { std_free((void*)*p); }
#define Hotl_Arl_T const_cstr
#define Hotl_Arl_T_Clean const_cstr_free
#include <hotl/arl.h>


#include "str.h"
#include "error.h"


typedef enum { http_get = 0, http_post = 1 } HttpMethod;


Err unsigned_to_str(uintmax_t ui, char* buf, size_t size , size_t len[_1_]);
Err int_to_str(intmax_t i, char* buf, size_t size , size_t len[_1_]);

static inline 
void str_reverse(char* s, size_t n) {
    if (n < 2) return;
    for (size_t l = 0, r = n-1; l < r; ++l, r--) {
        char tmp = s[l];
        s[l] = s[r];
        s[r] = tmp;
    }
}


/* for Type, Collection, Element ... */
#define foreach__(T,Col,It) \
    for (T* It = arlfn(T,begin)(Col) ; It < arlfn(T,end)(Col) ; ++It)


#endif
