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

/*
 * Header file t obe included only on .c files.
 * Here we define the more geenric fucntions
 */
#ifndef __GENERIC_AHRE_H__
#define __GENERIC_AHRE_H__

#if !AHRE_UTEST && __INCLUDE_LEVEL__ > 1
#error "AHRE: generic.h cannot be included in other header file"
#endif


#define arr_len(Arr) (sizeof(Arr)/sizeof(*(Arr)))


#define typeof_is_unsigned__(X) _Generic((X),\
    char:                   false,\
    int:                    false,\
    short int:              false,\
    long int:               false,\
    long long int:          false,\
    unsigned char:          true,\
    unsigned short int:     true,\
    unsigned int:           true,\
    unsigned long int:      true,\
    unsigned long long int: true\
)

#include <stddef.h>

#include "cmd-params.h"
#include "draw.h"
#include "utils.h"

/* cmd-params.h */
#define get_cmd_out_(P) _Generic((P),\
    CmdParams*: cmd_params_cmd_out,\
    CmdOut*   : cmd_out_id,\
    DrawCtx*  : draw_ctx_cmd_out\
)(P)

#define msg__(P,M)        cmd_out_msg_append(get_cmd_out_(P),M)
#define msg_ln__(P,M)     cmd_out_msg_append_ln(get_cmd_out_(P),M)
#define msg_ui_b10__(P,M) cmd_out_msg_append_ui_as_base10(get_cmd_out_(P),M)
#define msg_ui_b36__(P,M) cmd_out_msg_append_ui_as_base36(get_cmd_out_(P),M)
#define screen__(P,M)     cmd_out_std_append(get_cmd_out_(P),M)
#define screen_ln__(P,M)  cmd_out_std_append_ln(get_cmd_out_(P),M)



#define try_or_msg(ErrLval, Label, Expected, Out, Expr)  do{\
    Err ahre_err_=validate_err((Expr)); \
    if (ahre_err_== validate_err(Expected)) msg_ln__(get_cmd_out_(Out), ahre_err_);\
    else tryjmp(ErrLval, Label, ahre_err_); \
}while(0)

#define arl_append_zero(Type, Arl, Ptr) ((Ptr = arlfn(Type,append)(Arl,&(Type){0})) \
    ? Ok : err_fmt("error: arl_append failure ("__FILE__":%d)", __LINE__))


#define size_t_from(To, From) _Generic((From),\
    intmax_t:  size_t_from_intmax,\
    long long: size_t_from_intmax,\
    int:       size_t_from_intmax,\
    uintmax_t: size_t_from_uintmax\
)(To,From)


#define int_from(To, From) _Generic((From),\
    size_t:   int_from_size_t,\
    intmax_t: int_from_intmax \
)(To,From)


#define uint_from(To, From) _Generic((From),\
    uintmax_t: uint_from_uintmax \
)(To,From)

#define uchar_from(To, From) _Generic((From),\
    uintmax_t: uchar_from_uintmax \
)(To,From)

#endif
