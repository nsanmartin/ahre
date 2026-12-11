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

/* Text modifications such as colour, etc. */
#ifndef __AHRE_TEXTMOD_H__
#define __AHRE_TEXTMOD_H__

#include "escape-codes.h"

typedef enum {
    text_mod_blue,
    text_mod_green,
    text_mod_red,
    text_mod_yellow,
    text_mod_purple,
    text_mod_light_green,
    text_mod_bold,
    text_mod_italic,
    text_mod_underline,
    text_mod_reset,
    text_mod_last_entry
} TextMod;

#define Hotl_Arl_T TextMod
#include <hotl/arl.h>
typedef struct { size_t offset; TextMod tmod; } ModAt;

#define Hotl_Arl_T ModAt
//static inline void mods_at_clean(ModAt* ma) { arlfn(TextMod,clean)(&ma->mods); }
//#define TClean mods_at_clean
#include <hotl/arl.h>
typedef ArlOf(ModAt) TextBufMods;



static inline ModAt*
mods_at_find_greater_or_eq(TextBufMods* mods, ModAt it[_1_], size_t offset) {
    //TODO: use binsearch
    for (; it < arlfn(ModAt,end)(mods) ; ++it) {
        if (offset <= it->offset) return it;
    }
    return arlfn(ModAt,end)(mods);
}

static inline Err textmod_append(TextBufMods* mods, size_t offset, TextMod m) {
    if (!arlfn(ModAt, append)(mods, &(ModAt){.offset=offset,.tmod=m})) return "error: arl failure";
    return Ok;
}

static inline Err
textmod_append_left_displaced(TextBufMods mods[_1_], ModAt m, size_t displacement) {
    if (m.offset < displacement) return "error: bad text mod displacement";
    return textmod_append(mods, m.offset - displacement, m.tmod);
}

static inline TextMod esc_code_to_text_mod(EscCode code) { return (TextMod)code; }
static inline EscCode textmod_to_esc_code(TextMod tm) { return (EscCode)tm; }

static inline Err
textmod_concatenate(TextBufMods base[_1_], size_t offset, TextBufMods consumed[_1_]) {
    ModAt* begin = arlfn(ModAt, begin)(consumed);
    ModAt* end   = arlfn(ModAt, end)(consumed);
    for (ModAt* it = begin
        ; it != end
        ; ++it
    ) {
        ModAt displaced = (ModAt){.offset=it->offset + offset, .tmod=it->tmod};
        ModAt* appended = arlfn(ModAt,append)(base, &displaced);
        if (!appended) return "error: arl failure"; //TODO: clean space on error

    }
    return Ok;
}

#endif
