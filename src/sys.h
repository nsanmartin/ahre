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

#ifndef AHRE_SYS_H__
#define AHRE_SYS_H__

#include "error.h"
#include "utils.h"
#include <signal.h>

typedef struct { FILE* ptr; } FilePtr;
#define Hotl_Arl_T FilePtr
#include <hotl/arl.h>

Err resolve_path(const char *path, bool* file_exists, Str out[_1_]);

#define file_write_or_close(Mem, Len, Fp) _file_write_or_close_(Mem, Len, Fp, __FILE__)
#define file_write(Mem, Len, Fp) _file_write_(Mem, Len, Fp, __FILE__)
#define file_write_lit_sep(Mem, Len, LitSep, Fp) \
    _file_write_sep_(Mem, Len, LitSep, lit_len__(LitSep), Fp, __FILE__)

#define file_write_int_lit_sep(Int, LitSep, Fp) \
    _file_write_int_sep_(Int, LitSep, lit_len__(LitSep), Fp, __FILE__)

Err _file_write_int_sep_(intmax_t i, const char* sep, size_t seplen, FILE* fp, const char* caller);

Err _file_write_or_close_(const char* mem, size_t len, FILE* fp, const char* caller);
Err file_open(const char* filename, const char* mode, FILE* fpp[_1_]);
Err _file_write_(const char* mem, size_t len, FILE* fp, const char* caller);
Err file_close(FILE* fp);
Err _file_write_sep_(
    const char* mem, size_t len, const char* sep, size_t seplen, FILE* fp, const char* caller
);
Err file_read(FilePtr fp[1], char* mem, size_t len, size_t read[1]);
Err expand_path(const char *path, Str out[_1_]);
bool path_is_dir(const char* path);
struct sigaction get_interrupt_action(void);
void unset_interrupt_flag(void);
bool interrupt_flag(void);
Err append_fnames_from_dir(const char* dir_path, ArlOf(Str) fnames[1]);
Err file_write_flush_strview(FilePtr fp, StrView s);
Err mkdir_p(StrView dirname);
Err open_dir_append_files(const char* path, ArlOf(Str) out[_1_]);
Err str_append_cwd(Str out[_1_]);
Err path_is_reg_or_lnk(const char* path, bool out[_1_]);
#endif
