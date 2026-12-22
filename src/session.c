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

#include <sys/stat.h>
#include <fcntl.h>

#include "sys.h"
#include "generic.h"
#include "session.h"
#include "user-interface.h"
#include "reditline.h"
#include "draw.h"


Err
session_current_doc(Session session[_1_], HtmlDocPtr* out[_1_]) {
    return tablist_current_doc(session_tablist(session), out);
}


Err session_current_buf(Session session[_1_], TextBuf* out[_1_]) {
    HtmlDocPtr* d;
    try( session_current_doc(session, &d));
    *out = htmldoc_textbuf(d->ptr);
    return Ok;
}

Err session_current_src(Session session[_1_], TextBuf* out[_1_]) {
    HtmlDocPtr* d;
    try( session_current_doc(session, &d));
    *out = htmldoc_sourcebuf(d->ptr);
    return Ok;
}


Err session_init(Session s[_1_], SessionConf sconf[_1_]) {
    *s = (Session) {
        .conf         = *sconf
    };

    try( session_conf_set_paths(session_conf(s)));
    try( url_client_init(
            session_url_client(s),
            session_cookies_fname(s),
            sv(USER_AGENT_USED_),
            0u
    ));
    try( str_append_datetime_now(session_dt_now_str(s)));

    return Ok;
}


void session_destroy(Session* session) {
    session_cleanup(session);
    std_free(session);
}

/* * */

static size_t
_next_text_end_(TextBufMods mods[_1_], ModAt it[_1_], size_t off, size_t line_end) {
    return (it < arlfn(ModAt,end)(mods)
               && off <= it->offset
               && it->offset < line_end)
        ? it->offset
        : line_end;
}


static Err write_range_mod(
    CmdOut  cmd_out[_1_],
    bool    monochrome,
    TextBuf textbuf[_1_],
    Range   range[_1_]
) {
    try(validate_range_for_buffer(textbuf, range));
    StrView line;
    ModAt* it = arlfn(ModAt,begin)(textbuf_mods(textbuf));
    for (size_t linum = range->beg; linum <= range->end; ++linum) {
        if (!textbuf_get_line(textbuf, linum, &line)) return "error: invalid linum";
        if (!line.len || !line.items || !*line.items) continue;

        /* the line offset within the textbuf */
        size_t line_off_beg;
        try(size_t_from(&line_off_beg, line.items - textbuf_items(textbuf)));
        size_t line_off_end = line_off_beg + line.len;

        it = mods_at_find_greater_or_eq(textbuf_mods(textbuf), it, line_off_beg);

        if (it >= arlfn(ModAt,end)(textbuf_mods(textbuf)) || line_off_end < it->offset) {
            try( screen__(cmd_out, &line));
            continue;
        }

        for (size_t off = line_off_beg; off < line_off_end;) {
            size_t next = _next_text_end_(textbuf_mods(textbuf), it, off, line_off_end);

            if (off < next)
                try( screen__(cmd_out, sv(textbuf_items(textbuf) + off, next - off)));

            off = next;
            while (it < arlfn(ModAt,end)(textbuf_mods(textbuf)) && next == it->offset) {
                StrView code_str;
                try( esc_code_to_str(textmod_to_esc_code(it->tmod), &code_str));
                try( screen__(cmd_out, &code_str));
                ++it;
            }
        }
    }

    if (!monochrome)
        try( screen__(cmd_out, svl(EscCodeReset)));
    if (line.len && line.items[line.len-1] != '\n') 
        try( screen__(cmd_out, svl("\n")));
    return Ok;
}


Err session_write_screen_range_mod(
    Session s[_1_], TextBuf textbuf[_1_], Range range[_1_], CmdOut cmd_out[_1_]
) {
    return write_range_mod(cmd_out, session_monochrome(s), textbuf, range);
}


static Err session_write_fetch_history(Session s[_1_]) {
    int   fd;
    FILE* fp                  = NULL;
    Str   fetch_history_fname = (Str){0};
    Err   e                   = Ok;

    try(session_fetch_history_fname_append(s, &fetch_history_fname));

    if (-1 != (fd = open(fetch_history_fname.items, O_WRONLY | O_CREAT | O_EXCL, 0666))) {
        ssize_t nbytes = write(fd, FETCH_HISTORY_HEADER, lit_len__(FETCH_HISTORY_HEADER));
        const int write_errno = errno;
        close(fd);
        if(nbytes == -1) {
            e=err_fmt("error: could not write fetch history header: %s", strerror(write_errno));
            goto Clean;
        }
    } else if (errno == ENOENT) {
        e=err_fmt("error: could not write fetch history header: %s", strerror(errno));
        goto Clean;
    }


    try(file_open(fetch_history_fname.items, "a", &fp));
    ArlOf(FetchHistoryEntry)* history = session_fetch_history(s);
    for (FetchHistoryEntry* it = arlfn(FetchHistoryEntry,begin)(history)
        ; it != arlfn(FetchHistoryEntry,end)(history)
        ; ++it
    ) {
        tryjmp(e, Clean, fetch_history_write_to_file(it, fp));
    }
Clean:
    str_clean(&fetch_history_fname);
    file_close(fp);
    return e;
}


Err session_write_input_history(Session s[_1_]) {
    Str   input_history_fname = (Str){0};
    FILE* fp                  = NULL;
    Err   e                   = Ok;


    tryjmp(e, Clean, session_input_history_fname_append(s, &input_history_fname));
    tryjmp(e, Clean, file_open(input_history_fname.items, "a", &fp));
    ArlOf(const_cstr)* history = session_input_history(s);
    Str* dt = session_dt_now_str(s);
    tryjmp(e, Clean, file_write_or_close(items__(dt), len__(dt), fp));
    tryjmp(e, Clean, file_write_or_close("\n", 1, fp));
    for (const_cstr* it = arlfn(const_cstr,begin)(history)
        ; it != arlfn(const_cstr,end)(history)
        ; ++it
    ) {
        tryjmp(e, Clean, file_write(*it, strlen(*it), fp));
        tryjmp(e, Clean, file_write("\n", 1, fp));
    }

Clean:
    file_close(fp);
    str_clean(&input_history_fname);
    return e;
}


Err session_close(Session s[_1_]) {
    SessionConf* sconf = session_conf(s);
    if (!session_conf_save_history(sconf)) return Ok;
    if (sconf->input_history_fname.len) try(session_write_input_history(s));
    if (sconf->fetch_history_fname.len) try(session_write_fetch_history(s));
    return Ok;
}

void
session_set_verbose(Session s[_1_], bool value) {
    url_client_set_verbose(session_url_client(s), value);
}



Err session_htmldoc_redraw(HtmlDoc htmldoc[_1_], Session s[_1_], CmdOut cmd_out[_1_]) {
    htmldoc_reset_draw(htmldoc);
    unsigned flags = draw_ctx_flags_from_session(s);
    return htmldoc_draw_with_flags(htmldoc, s, flags, cmd_out);
}

Err
session_doc_draw(Session session[_1_], CmdOut cmd_out[_1_]) {
    HtmlDocPtr* htmldoc;
    try( session_current_doc(session, &htmldoc));
    return session_htmldoc_redraw(htmldoc->ptr, session, cmd_out);
}


Err
session_doc_js(Session session[_1_], CmdOut* out) {
    HtmlDocPtr* htmldoc;
    try( session_current_doc(session, &htmldoc));
    return htmldoc_switch_js(htmldoc->ptr, session, out);
}


Err
session_doc_console(Session session[_1_], const char* line, CmdOut* out) {
    HtmlDocPtr* htmldoc;
    try( session_current_doc(session, &htmldoc));
    return htmldoc_console(htmldoc->ptr, session, line, out);
}


Err
session_fetch_history_fname_append(Session s[_1_], Str out[_1_]) {
    return str_append(out, session_conf(s)->fetch_history_fname);
}
