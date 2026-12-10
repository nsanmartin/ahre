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

#include "escape-codes.h"
#include "reditline.h"
#include "session.h"
#include "user-input.h"
#include "utils.h"
#include "generic.h"
#include "range-parse.h"

Err fail_user_line_no_parse(void) {
    static char _user_line_no_parse[] = { "user line no parse" };
    return _user_line_no_parse;
}

typedef enum {
    keycmd_null                = 0x0,
    keycmd_dolar_sign          = '$',
    keycmd_left_parenthesis    = '(',
    keycmd_dot                 = '.',
    keycmd_colon               = ':',
    keycmd_lt                  = '<',
    keycmd_eq                  = '=',
    keycmd_left_square_bracket = '[',
    keycmd_left_curly_bracket  = '{',
    keycmd_pipe                = '|',
    keycmd_inverted_bar        = '\\',
    keycmd_prev_history        = KeyCtrl_P,
    keycmd_enter               = KeyEnter,
    keycmd_scroll_up,
    keycmd_scroll_down
} KeyCmd;

static bool _is_cmd_char_(unsigned char c) {
    return c == keycmd_dolar_sign
        || c == keycmd_left_parenthesis
        || c == keycmd_dot
        || c == keycmd_colon
        || c == keycmd_lt
        || c == keycmd_eq
        || c == keycmd_left_square_bracket
        || c == keycmd_left_curly_bracket
        || c == keycmd_pipe
        || c == keycmd_inverted_bar
        || c == keycmd_prev_history
        ;
}


static Err
user_line_char(UserLine ul[_1_], char out[_1_]) {
    if (user_line_is_exhausted(ul)) return "user_line is exhausted, cannot get char";
    *out = ul->line[ul->ix];
    return Ok;
}


static Err _ui_keystroke_ctrl_f_(Session s[_1_]) {
    TextBuf* tb;
    try( session_current_buf(s, &tb));
    size_t current_linenum;
    try( textbuf_get_current_line_number(tb, &current_linenum));
    size_t line = current_linenum + *session_nrows(s);
    if (line > textbuf_line_count(tb)) line = textbuf_line_count(tb);

    size_t off;
    try(textbuf_get_offset_of_line(tb, line, &off));
    *textbuf_current_offset(tb) = off;
    return Ok;
}

static Err _ui_keystroke_ctrl_b_(Session s[_1_]) {
    TextBuf* tb;
    try( session_current_buf(s, &tb));
    size_t line;
    try( textbuf_get_current_line_number(tb, &line));
    line = (line >  *session_nrows(s)) ? line - *session_nrows(s) : 1;
    size_t off;
    try(textbuf_get_offset_of_line(tb, line, &off));
    *textbuf_current_offset(tb) = off;
    return Ok;
}


static Err
_ui_vi_read_vi_mode_keys_(Session s[_1_], KeyCmd cmd[_1_]) {
    while (!*cmd) {
        int c = fgetc(stdin);
        switch(c) {
            case EOF: return "error: EOF reading input";
            case KeyCtrl_C: continue;
            case KeyEnter: *cmd = keycmd_enter; break;
            case KeyCtrl_F:
            case KeySpace: _ui_keystroke_ctrl_f_(s); *cmd = keycmd_scroll_up; break; 
            case KeyBackSpace:
            case KeyCtrl_B: _ui_keystroke_ctrl_b_(s); *cmd = keycmd_scroll_down; break; 
            case KeyCtrl_P: *cmd = keycmd_prev_history; break; 
            default:
                if (cast__(unsigned char)c < 0 || UCHAR_MAX < cast__(unsigned char)c) fail_e("fgetc overflow");
                if (_is_cmd_char_(cast__(unsigned char)c)) {
                    *cmd = (KeyCmd)c; break;
                } else continue;
        }
    }
    return Ok;
}

static inline Err
_raw_reditline_(KeyCmd first, ArlOf(const_cstr) history[_1_], char* out[_1_]) {
    if (first < 0 || first > CHAR_MAX) fail_e("expecting a nonnegatve char from keyboard");
    char buf[] = { (char)first, '\0' };
    *out = reditline(NULL, buf, history);
    if (reditline_error(*out)) return *out;
    if (*out && redit_history_add(history, *out)) return "error: reditline_history failure";
    return Ok;
}


Err
ui_vi_mode_read_input(Session* s, const char* prompt, char* out[_1_]) {
    (void)prompt;
    
    Err err = Ok;
    struct termios prev_termios;
    try( switch_tty_to_raw_mode(&prev_termios));

    *out = NULL;

    while (!*out) {
        KeyCmd cmd = keycmd_null;
        while (!cmd)
            tryjmp(err, Reset_Termios, _ui_vi_read_vi_mode_keys_(s, &cmd));
        if (_is_cmd_char_(cast__(unsigned char)cmd))
            tryjmp(err, Reset_Termios, _raw_reditline_(cmd, session_input_history(s), out));
        else break;
    }
Reset_Termios:
    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &prev_termios) == -1) return "error: tcsetattr failure";
    if (!err && *out) { 
        fwrite("\n", 1, 1, stdout);
        fflush(stdout);
    }
    return err;
}


static StrView
_get_next_page_(size_t nrows, size_t ncols, StrView msg[_1_]) {
    const char*  beg       = msg->items;
    size_t       len = 0;

    while (msg->len > 0 && nrows) {
        StrView      line            = strview_split_line(msg);
        const size_t available_space = nrows * ncols;
        const size_t rows_in_line    = 1 + (line.len / ncols) - (bool)(line.len && line.len % ncols == 0);
        if (line.len <= available_space) {
            nrows -= rows_in_line;
            len   += line.len + 1;
        } else if (rows_in_line >= nrows) {
            const size_t rewind = line.len - available_space;
            if (beg + rewind > msg->items) {
                msg->len = 0;
                return svl("\nerror paginating msg, rewind too large! :(\n");
            }
            nrows       = 0;
            len        += available_space;
            msg->len   += rewind;
            msg->items -= rewind;
        } else {
            msg->len = 0;
            return svl("\nerror paginating msg :(\n");
        }
    }
        return sv(beg, len);
}


#define MSG_PREFIX_ "{msg}\n"
static StrView
_continue_msg_(size_t pages_len, size_t pagenum, size_t msg_len) {
    if (pages_len == 1 && !msg_len) return svl("{type q}");
    if (!msg_len && pagenum + 1 == pages_len) return svl("{type backspace or q}");
    if (!pagenum) return svl("{type space or q}");
    return svl("{type space, backspace or q}");
}

Err
ui_vi_flush_msg_read_input(Session* s, StrView msg) {
    if (!msg.len) return Ok;
    Err e = Ok;

    bool           loop    = true;
    bool           update  = true;
    size_t         pagenum = 0;
    ArlOf(StrView) ps      = (ArlOf(StrView)){0};
    StrView*       pp      = NULL;

    for (;loop;) {
        if (ps.len == pagenum) {
            StrView page = _get_next_page_(*session_nrows(s) - 1, *session_ncols(s), &msg);
            pp = arlfn(StrView,append)(&ps, &page);
        } else if (ps.len > pagenum) {
            pp = arlfn(StrView,at)(&ps, pagenum);
        } else {e=err_internal("invalid msg page"); goto Clean;}

        if (update) {
            tryjmp(e,Clean, lit_write__(EscCodeClsScr, stdout));
            tryjmp(e,Clean, lit_write__(MSG_PREFIX_, stdout));
            tryjmp(e,Clean, mem_fwrite(pp->items, pp->len, stdout));
            StrView continue_msg = _continue_msg_(ps.len, pagenum, msg.len);
            tryjmp(e,Clean, mem_fwrite(continue_msg.items, continue_msg.len,  stdout));
            if (fflush(stdout)) {e=err_fmt("error: fflush failure: %s", strerror(errno)); goto Clean;}
        }

        struct termios prev_termios;
        try( switch_tty_to_raw_mode(&prev_termios));

        int c = fgetc(stdin);
        switch(c) {
            case EOF:
            case KeyCtrl_C:
            case 'q':
                loop = false;
                break;
            case KeyCtrl_F:
            case KeySpace:
               if ((pagenum < ps.len && msg.len) || (pagenum + 1 < ps.len)) {
                   update = true;
                   ++pagenum;
               } else update = false;
                break;
            case KeyBackSpace:
            case KeyCtrl_B:
               if (pagenum) {
                   --pagenum;
                   update = true;
               } else update = false;
               break;
            default:
               update = false;
               break;
        }
        if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &prev_termios) == -1) return err_internal("tcsetattr failure");
    }
Clean:
    arlfn(StrView,clean)(&ps);
    return e;
}

Err wait_for_char(char c) {
    struct termios prev_termios;
    try( switch_tty_to_raw_mode(&prev_termios));
    int cin;
    while ((c != (cin = fgetc(stdin))))
        ;
    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &prev_termios) == -1) return err_internal("tcsetattr failure");
    return Ok;
}


void
user_line_skip_space(UserLine ul[_1_]) {
    if (user_line_is_exhausted(ul)) return;
    const char* beg = user_line_remaining(ul);
    const char* end = cstr_skip_space(beg);
    user_line_skip(ul, cast__(size_t)(end-beg));
}

bool
user_line_check_char(UserLine ul[_1_], char c) {
    return !user_line_is_exhausted(ul) && ul->line[ul->ix] == c;
}

bool
user_line_match_char(UserLine ul[_1_], char c) {
    if (user_line_is_exhausted(ul) || ul->line[ul->ix] != c) return false;
    ++ul->ix;
    return true;
}

static bool
user_line_match_chop_char(UserLine ul[_1_], char c, size_t endix[_1_]) {
    if (user_line_is_exhausted(ul) || ul->line[ul->ix] != c) return false;
    ul->line[ul->ix] = '\0';
    *endix           = ul->ix;
    ++ul->ix;
    return true;
}


Err
user_line_match_last_char(UserLine ul[_1_], char c, CmdOut cout[_1_]) {
    const size_t ix = ul->ix;
    if (user_line_match_char(ul, c)) {
        Err err = user_line_cut_cmd(ul, cout);
        if (!err) return Ok;
        ul->ix = ix;
        return err;
    }
    return fail_user_line_no_parse();
}

void user_line_skip(UserLine ul[_1_], size_t n) {
    size_t movement = min_size_t(n, user_line_len(ul) - ul->ix);
    ul->ix += movement;
}

void user_line_unskip(UserLine ul[_1_], size_t n) {
    if (n > ul->ix) ul->ix = 0;
    else ul->ix -= n;
}

Err
user_line_parse_size_t_or_throw(UserLine ln[_1_], size_t* num, int base) {
    const char* cstr = user_line_remaining(ln);
    try( parse_size_t_or_throw(&cstr, num, base));
    user_line_skip(ln, cast__(size_t)(cstr - user_line_remaining(ln)));
    return Ok;
}

bool user_line_pop_char(UserLine ln[_1_], char out[_1_]) {
   if (user_line_cmd_end(ln)) return false; 
   Err err = user_line_char(ln, out);
   if (err) return false; /* only error here would be line exhausted */
   user_line_skip(ln, 1);
   return true;
}

typedef StrView (*StrViewSplitter)(StrView s[_1_]);

static bool
user_line_pop_strview(UserLine ln[_1_], StrViewSplitter split, StrView out[_1_]) {
   if (user_line_cmd_end(ln)) return false; 
   StrView remview = user_line_remaining_view(ln);
   *out = split(&remview);
   user_line_skip(ln, out->len);
   return out->len != 0;
}

bool
user_line_pop_nonspace(UserLine ln[_1_], StrView out[_1_]) {
    return user_line_pop_strview(ln, strview_split_word, out);
}

bool
user_line_pop_alpha(UserLine ln[_1_], StrView out[_1_]) {
    return user_line_pop_strview(ln, strview_split_alpha, out); 
}

bool user_line_pop_digits(UserLine ln[_1_], StrView out[_1_]) {
    return user_line_pop_strview(ln, strview_split_digits, out); 
}

bool user_line_pop_alnum(UserLine ln[_1_], StrView out[_1_]) {
    return user_line_pop_strview(ln, strview_split_alnum, out); 
}

StrView user_line_word_view(UserLine ul[_1_]) {
   if (user_line_cmd_end(ul)) return (StrView){0}; 
   StrView remview = user_line_remaining_view(ul);
   return strview_split_alpha(&remview);
}


Err user_line_pop_last_char(UserLine ln[_1_], char out[_1_], CmdOut cout[_1_]) {
    if (user_line_pop_char(ln, out)) {
        Err err = user_line_cut_cmd(ln, cout);
        if (err == fail_user_line_no_parse()) user_line_unskip(ln, 1);
        else if (err) return err;
        else return Ok;
    }
    return fail_user_line_no_parse();
}

static Err
user_line_pop_last_strview(UserLine ln[_1_], StrViewSplitter split, StrView out[_1_], CmdOut cout[_1_]) {

    size_t ix = ln->ix;
    if (user_line_pop_strview(ln, split, out)) {
        Err err = user_line_cut_cmd(ln, cout);
        if (!err) return Ok;
        ln->ix = ix;
        return err;
    }
    return fail_user_line_no_parse();
}

Err user_line_pop_last_nonspace(UserLine ln[_1_], StrView out[_1_], CmdOut cout[_1_]) {
    return user_line_pop_last_strview(ln, strview_split_word, out, cout);
}
Err user_line_pop_last_alpha(UserLine ln[_1_], StrView out[_1_], CmdOut cout[_1_]) {
    return user_line_pop_last_strview(ln, strview_split_alpha, out, cout);
}

Err user_line_pop_last_digits(UserLine ln[_1_], StrView out[_1_], CmdOut cout[_1_]) {
    return user_line_pop_last_strview(ln, strview_split_digits, out,  cout);
}

Err user_line_pop_last_alnum(UserLine ln[_1_], StrView out[_1_], CmdOut cout[_1_]) {
    return user_line_pop_last_strview(ln, strview_split_alnum, out, cout);
}

bool user_line_pop_pattern(UserLine ul[_1_], StrView pattern[_1_]) {
    user_line_skip_space(ul);
    if (user_line_cmd_end(ul)) return false;
    const char delim = '/';
    if (!user_line_match_char(ul, delim)) return false;
    const char* beg = user_line_remaining(ul);
    const char* end = strchr(beg, delim);
    if (!end) { 
        *pattern = (StrView){.items = beg, .len = user_line_remaining_len(ul)};
        user_line_skip_all(ul);
    } else {
        size_t len = cast__(size_t)(end-beg);
        *pattern = (StrView){.items = beg, .len = len};
        *(char*)end = '\0';
        user_line_skip(ul, len + 1);
    }

    return true;
}


bool user_line_pop_rest(UserLine ul[_1_], StrView rest[_1_]) {
    if (user_line_cmd_end(ul)) return false;
    * rest = user_line_remaining_view(ul); 

    /* const char* remaining = user_line_remaining(userln); */
    char* othercmds            = (char*)strchr(rest->items, ';');
    if (othercmds) {
        /* user_line_remaining(ul) = othercmds + 1; */
        user_line_skip(ul, 1 + cast__(size_t)(othercmds - rest->items));
        othercmds[0] = '\0';
        rest->len = cast__(size_t)(othercmds - rest->items);
    } else user_line_skip_all(ul);
    return true;
}


static bool user_line_cut_cmd_no_redirect(UserLine ul[_1_]) {
    user_line_skip_space(ul);
    if (user_line_is_exhausted(ul)) return true;
    size_t endix;
    if (user_line_match_chop_char(ul, ';', &endix)) {
        return true;
    }
    return false;
}


/* check whether al remainig data befor EOF or ';' is only space and splits 
 * whatever is following that */
static Err
parse_output_redirect(UserLine ul[_1_], CmdOut cout[_1_]) {
    StrView sink;
    StrView src            = (StrView){0};
    StrView src_param      = (StrView){0};
    CmdOutSinkTag sink_tag = 0;

    if (!user_line_pop_alpha(ul, &sink)) return "expecting sink";
    user_line_skip_space(ul);

    if (str_startswith(svl("std"), sink)) {
        sink_tag = CMD_OUT_SCREEN;
    } else if (str_startswith(svl("msg"), sink)) {
        sink_tag = CMD_OUT_WARN;
    } else if (str_startswith(svl("file"), sink)) {
        if(!user_line_pop_nonspace(ul, &src_param)) return "expecting file name";
        user_line_skip_space(ul);
        if (!user_line_cmd_end_no_redirect(ul) && !user_line_check_char(ul,'<'))
            return "expecting end of redirect cmd";
        sink_tag = CMD_OUT_FILE;
    } else if (str_startswith(svl("shell"), sink)) {
        if(!user_line_pop_rest(ul, &src_param)) return "expecting system command";
        user_line_skip_space(ul);
        if (!user_line_cmd_end_no_redirect(ul) && !user_line_check_char(ul,'<'))
            return "expecting end of redirect cmd";
        sink_tag = CMD_OUT_SHELL;
    } else {
        return "expecting msg | std | file <fname> | pipe <cmd...>";
    }


    if (user_line_cut_cmd_no_redirect(ul)) {
        /* by default we redirect both sources */
        try(cmd_out_sink_set(&cout->std_sink, sink_tag, &src_param));
        try(cmd_out_sink_set(&cout->msg_sink, sink_tag, &src_param));
        return Ok;
    }

    if (user_line_match_char(ul, '<')) {
        user_line_skip_space(ul);
        if (!user_line_pop_alpha(ul, &src)) return "expecting a source";
        if (! user_line_cut_cmd_no_redirect(ul)) return "expecting end of redirect cmd";

        if (str_startswith(svl("std"), src)) {
            return cmd_out_sink_set(&cout->std_sink, sink_tag, &src_param);
        } else if (str_startswith(svl("msg"), src)) {
            return cmd_out_sink_set(&cout->msg_sink, sink_tag, &src_param);
        }
    }

    return fail_user_line_no_parse();
}

Err user_line_cut_cmd(UserLine ul[_1_], CmdOut cout[_1_]) {
    size_t ix = ul->ix;
    user_line_skip_space(ul);
    if (user_line_cut_cmd_no_redirect(ul)) return Ok;
    size_t endix;
    if (user_line_match_chop_char(ul, '>', &endix)) {
        user_line_skip_space(ul);
        Err err = parse_output_redirect(ul, cout);
        if (err) {
            ul->line[endix] = '>';
            ul->ix          = ix;
        }
        return err;
    }
    return fail_user_line_no_parse();
}


bool user_line_cmd_end_skipping_space(UserLine ul[_1_]) {
    user_line_skip_space(ul);
    return user_line_cmd_end(ul);
}

Err
user_line_parse_range(UserLine ln[_1_], int base, RangeParse out[_1_]) {
    StrView remaining = user_line_remaining_view(ln);
    const char* endptr = NULL;
    try( parse_range(remaining.items, out, &endptr,  base));
    user_line_skip(ln, cast__(size_t)(endptr - remaining.items));
    user_line_skip_space(ln);
    return Ok;
}

Err
user_line_chop_and_skip_space(UserLine ln[_1_]) {
    if (user_line_is_exhausted(ln)) return Ok;
    char ch;
    try( user_line_char(ln, &ch));
    if (!isspace(ch)) fail_e("expecting space to chop user line");
    char* chop = (char*)user_line_remaining(ln);
    *chop = '\0';
    ++ln->ix;
    user_line_skip_space(ln);
    return Ok;
}
