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

#include "sys.h"
#include "bookmark.h"
#include "cmd.h"
#include "draw.h"
#include "range-parse.h"
#include "readpass.h"
#include "url.h"
#include "generic.h"
#include "htmldoc.h"


#define MsgLastLine EscCodePurple "%{- last line -}%" EscCodeReset


Err _get_image_by_ix(Session session[_1_], size_t ix, DomNode outnode[_1_]);


Err
dom_node_range_to_request_get_arl(
    Range          range[_1_],
    ArlOf(DomNode) ns[_1_],
    CmdParams      p[_1_],
    bool           cache_req,
    StrView        url_attr,
    ArlOf(Request) reqs[_1_]
) {
    HtmlDocPtr* d;
    try( session_current_doc(p->s, &d));
    for_range(range, i) {
        Request*r ;
        DomNode* nodeptr = arlfn(DomNode, at)(ns, i);
        if (!nodeptr) return err_fmt("error: unexpected invalid index (%ld) for node list", i);

        StrView url = dom_node_attr_value(*nodeptr, url_attr);

        try(arl_append_zero(Request,reqs,r));
        Err e = request_init_get(r, url, htmldoc_url(d->ptr), cache_req);
        if (e) {
            msg_ln__(p, e);
            request_clean(r);
            if (!reqs->len) return err_internal("arl empry after append");
            --reqs->len;//TODO: use arl_pop
        }
    }
    return Ok;
}


/* session commands */
static Err
cmd_fetch_request_(CmdParams p[_1_], HttpMethod method, bool cache_req) {
    Request r = (Request){0};
    Str     u = (Str){0};
    Err     e = Ok;

    tryjmp(e,Fail, request_from_userln(&r, cmd_params_user_line(p), method, cache_req, cmd_params_cmd_out(p)));

    tryjmp(e,Fail, session_fetch_request(p->s, &r, session_url_client(p->s), cmd_params_cmd_out(p)));
    str_clean(&u);
    return Ok;
Fail:
    str_clean(&u);
    request_clean(&r);
    return e;
}

Err cmd_get(CmdParams p[_1_]) { return cmd_fetch_request_(p, http_get, false); }
Err cmd_post(CmdParams p[_1_]) { return cmd_fetch_request_(p, http_post, false); }

Err cmd_cache(CmdParams p[_1_]) { return cmd_fetch_request_(p, http_get, true); }


Err cmd_set_session_winsz(CmdParams p[_1_]) {
    size_t nrows, ncols;
    try( ui_get_win_size(&nrows, &ncols));
    *session_nrows(p->s) = nrows;
    *session_ncols(p->s) = ncols;
    
    CmdOut* out = cmd_params_cmd_out(p);
    try( msg__(out, svl("win: nrows = "))); 
    try( cmd_out_msg_append_ui_as_base10(out, nrows));
    try( msg__(out, svl(", ncols = ")));
    try( cmd_out_msg_append_ui_as_base10(out, ncols));
    try( msg__(out, svl("\n")));
    return Ok;
}

Err cmd_set_session_ncols(CmdParams p[_1_]) {
    size_t ncols;
    try( cmd_params_parse_size_t_or_throw(p, &ncols, 10));
    cmd_params_skip_space(p);
    if (!cmd_params_cmd_end(p)) return "invalid argument";
    *session_ncols(p->s) = ncols;
    return Ok;
}

Err cmd_set_session_monochrome(CmdParams p[_1_]) {
    cmd_params_skip_space(p);
    char opt;
    try (cmd_params_pop_last_char(p, &opt));

    if (opt == '0') session_monochrome_set(p->s, false);
    else if (opt == '1') session_monochrome_set(p->s, true);
    else return "monochrome option should be '0' or '1'";
    msg_ln__(p, svl("session colors updated"));
    return Ok;
}

Err cmd_set_session_js(CmdParams p[_1_]) {
    cmd_params_skip_space(p);
    char opt;
    try (cmd_params_pop_last_char(p, &opt));
    if (opt == '0') session_js_set(p->s, false);
    else if (opt == '1') session_js_set(p->s, true);
    else return "js option should be '0' or '1'";
    msg_ln__(p, svl("js updated"));
    return Ok;
}

Err cmd_set_session_forms(CmdParams p[_1_]) {
    cmd_params_skip_space(p);
    char opt;
    try (cmd_params_pop_last_char(p, &opt));
    if (opt != '0' && opt != '1') return "set forms option should be '0' or '1'";
    session_conf_show_forms_set(session_conf(p->s), opt == '1');
    return Ok;
}


Err cmd_set_session_bookmark(CmdParams p[_1_]) {
    cmd_params_skip_space(p);
    Str bookmark_fname = (Str){0};
    StrView path;
    try (cmd_params_pop_last_path(p, &path));
    try(resolve_bookmarks_file(path.items, &bookmark_fname));
    str_clean(session_bookmarks_fname(p->s));
    *session_bookmarks_fname(p->s) = bookmark_fname;
    return Ok;
}

Err cmd_set_session_input(CmdParams p[_1_]) {
    cmd_params_skip_space(p);
    UserInterface ui;
    StrView opt;
    try (cmd_params_pop_last_alpha(p, &opt));

    if (cmd_match_prefix(opt, "fgets", 1, p))         ui = ui_fgets();
    else if (cmd_match_prefix(opt, "isocline", 1, p)) ui = ui_isocline();
    else if (cmd_match_prefix(opt, "visual", 1, p))   ui = ui_vi_mode();
    else return "input option should be 'getline', 'isocline' or 'visual'";

    ui_switch(session_ui(p->s), &ui);
    return Ok;
}


/* curl commands */

Err
cmd_curl_version(CmdParams p[_1_]) {
    char* version = curl_version();
    return msg__(cmd_params_cmd_out(p), version);
}


/* doc commands */

Err
cmd_doc_draw(CmdParams p[_1_]) { return session_doc_draw(p->s, cmd_params_cmd_out(p)); }

Err
cmd_doc_js(CmdParams p[_1_]) { return session_doc_js(p->s, cmd_params_cmd_out(p)); }

Err
cmd_doc_console(CmdParams p[_1_]) {
    UserLine* ul = cmd_params_user_line(p); 
    const char* js = user_line_remaining(ul);
    user_line_skip_all(ul); //TODO0: how should we skip this command?
    return session_doc_console(p->s, js, cmd_params_cmd_out(p));
}


/* tabs commands */

#define assert_range_was_not_set(CpPtr) do{\
    if (range_was_set(&(CpPtr)->rp)) return err_fmt("%s does not accept range", __func__); \
} while(0)

Err
cmd_tabs_info(CmdParams p[_1_]) {
    TabList* f = session_tablist(p->s);
    if (!range_was_set(&p->rp)) return tablist_info_tree(f, cmd_params_cmd_out(p));


    // We need to copy p->rp to the local stack to supress a false positive 
    // warning by gcc, it is a known issue: https://gcc.gnu.org/bugzilla/show_bug.cgi?id=105689
    // It is better this than removing the warning from the build.
    RangeParse rp = p->rp;
    Range r       = (Range){0};
    try( tablist_range_from_parsed_range(session_tablist(p->s), &rp, &r));

    StrView subcmd;
    if (cmd_params_pop_alpha(p, &subcmd)) {
        try(cmd_params_cut_cmd(p));
        return tablist_dump_range(p);
    }

    try(cmd_params_cut_cmd(p));
    if (range_len(&r) == 1) return tablist_move_to_node_ix(f, r.beg);
    return tablist_info_titles_range(p);
}


Err
cmd_tabs_back(CmdParams p[_1_]) {
    assert_range_was_not_set(p);
    try(cmd_params_cut_cmd(p));
    TabList* f = session_tablist(p->s);
    return tablist_back(f);
}


/* HtmlDoc commands */
/*
 * These commands require a valid document, the caller should check this condition before
 */

Err cmd_doc_info(CmdParams p[_1_]) {
    try(cmd_params_cut_cmd(p));
    HtmlDocPtr* d;
    try( session_current_doc(p->s, &d));
    return htmldoc_print_info(d->ptr, cmd_params_cmd_out(p));
}


Err cmd_doc_bookmark_add(CmdParams p[_1_]) {
    return bookmark_add_to_section(p->s, cmd_params_user_line(p), session_url_client(p->s), cmd_params_cmd_out(p));
}

Err cmd_doc_print_cookies(CmdParams p[_1_]) {
    HtmlDocPtr* d;
    try( session_current_doc(p->s, &d));

    ArlOf(Str) cookies = (ArlOf(Str)){0};
    Err e = Ok;
    tryjmp(e,Clean, htmldoc_get_cookies(d->ptr, &cookies));

    if (!cookies.len) tryjmp(e, Clean, msg_ln__(p, svl("no cookies for document")));
    else foreach__(Str,&cookies, it) tryjmp(e, Clean, msg_ln__(p, it));
Clean:
    arlfn(Str,clean)(&cookies);
    return e;
}

Err
cmd_doc_save(CmdParams p[_1_]) {
    try(cmd_params_cut_cmd(p));

    HtmlDocPtr* d;
    try( session_current_doc(p->s, &d));

    Err err  = Ok;
    Str path = (Str){0};
    tryjmp(err,Clean, htmldoc_append_cache_path(d->ptr, &path));

    tryjmp(err,Clean, htmldoc_save_to_path_p(d->ptr, sv(path)));

Clean:
    str_clean(&path);
    return err;
}


/*
 * cmd_fetch replaces current_doc with refetched one
 */
Err
cmd_fetch(Session session[_1_], CmdOut* out) {
    HtmlDocPtr* htmldoc;
    try( session_current_doc(session, &htmldoc));

    HtmlDocPtr newdoc;
    /* we reuse the request, but the Url is duplicated on fetch. We could
     * instead try to not duplicate it in this specific case, but this is
     * easier because the rest of the fetchs need to duplicate. */
    try(htmldoc_ptr_init_move_request(
        &newdoc,
        htmldoc_request(htmldoc->ptr),
        session_url_client(session),
        session,
        out
    ));
    htmldoc_destroy(htmldoc->ptr);
    htmldoc->ptr = newdoc.ptr;
    return Ok;
}


Err cmd_parse(Session session[_1_], CmdOut* out) {
    HtmlDocPtr* d;
    try( session_current_doc(session, &d));
    try( htmldoc_reparse_source(d->ptr));
    return session_htmldoc_redraw(d->ptr, session, out);
}


/* TextBuf commands */

Err cmd_textbuf_info(CmdParams p[_1_]) {
    try (cmd_params_assert_no_range(p));
    try (cmd_params_cut_cmd(p));
    return textbuf_print_info(p->tb, cmd_params_cmd_out(p));
}

Err cmd_textbuf_print(CmdParams p[_1_]) {
    Range rng;
    try (textbuf_range_from_parsed_range(p->tb, &p->rp, &rng));
    try (cmd_params_cut_cmd(p));
    return session_write_screen_range_mod(p->s, p->tb, &rng, cmd_params_cmd_out(p));
}


Err cmd_textbuf_print_n(CmdParams p[_1_]) {
    Range rng;
    try (textbuf_range_from_parsed_range(p->tb, &p->rp, &rng));
    try (cmd_params_cut_cmd(p));
    return  _textbuf_print_n_(p->tb, &rng, cmd_params_cmd_out(p));
}


Err cmd_textbuf_write(CmdParams p[_1_]) {
//TODO: allow >/>> modes
    cmd_params_skip_space(p);
    StrView filename;
    try (cmd_params_pop_last_path(p, &filename));
    if (range_parse_is_none(&p->rp)) {
        try( textbuf_to_file(p->tb, filename.items, "w"));
        return msg__(cmd_params_cmd_out(p), svl("file written."));
    }
    Range rng;
    try (textbuf_range_from_parsed_range(p->tb, &p->rp, &rng));
    return _cmd_textbuf_write_impl(p->tb, &rng, filename.items, cmd_params_cmd_out(p));
}


//TODO: apply mods to text
Err _textbuf_print_n_(TextBuf textbuf[_1_], Range range[_1_], CmdOut* out) {
    try(validate_range_for_buffer(textbuf, range));
    StrView line;
    for (size_t linum = range->beg; linum <= range->end; ++linum) {
        if (!textbuf_get_line(textbuf, linum, &line)) return "error: invalid linum";
        try( cmd_out_std_append_ui_as_base10(out, linum));
        try( screen__(out, svl("\t")));
        if (line.len) try( screen__(out, line));
        else try( screen__(out, svl("\n")));
    }

    if (textbuf_line_count(textbuf) == range->end) try( screen__(out, svl("\n")));
    return Ok;
}



Err _cmd_textbuf_write_impl(TextBuf textbuf[_1_], Range r[_1_], const char* rest, CmdOut* out) {
    FILE* fp;
    try(file_open(rest, "w", &fp));

    for (size_t linum = r->beg; linum <= r->end; ++linum) {
        StrView line;
        if (!textbuf_get_line(textbuf, linum, &line)) {
            file_close(fp);//TODO: do not ignore error
            return "error: invalid linum";
        }
        try(file_write_or_close(line.items, line.len, fp));
    }
    try(file_close(fp));
    return msg__(out, svl("file written. "));
}




Err cmd_textbuf_global(CmdParams p[_1_]) {
    ArlOf(size_t) lines = (ArlOf(size_t)){0};
    Err err = Ok;

    if (!p->tb) return err_internal("expecting textbuf set at this point");
    StrView pattern;
    if (!cmd_params_pop_pattern(p, &pattern)) return "Could not read pattern"; 
    try(cmd_params_cut_cmd(p));

    tryjmp(err,Clean, textbuf_get_lines_matching_regex(p->tb, pattern, &lines));

    StrView line;
    foreach__(size_t,&lines,linenum) {
        if (!textbuf_get_line(p->tb, *linenum, &line)) {err=err_internal("expecting matched line");goto Clean;}
        if (!line.len || !line.items || !*line.items) {err=err_internal("expecting matched nonempty line");goto Clean;}
        msg__(cmd_params_cmd_out(p), line);
    }

Clean:
    arlfn(size_t,clean)(&lines);
    return err;
}

/* input commands */


Err
_cmd_form_print(CmdParams p[_1_], size_t ix) {
    HtmlDocPtr* d;
    try( session_current_doc(p->s, &d));
    return _cmd_lexbor_node_print_(htmldoc_forms(d->ptr), ix, cmd_params_cmd_out(p));
}


static
Err cmd_select_elem_show_options(DomNode lbn[_1_], CmdOut out [_1_]) {
    if (isnull(*lbn)) return "error: expecting lexbor node, not NULL";

    DomNode it = dom_node_first_child(*lbn);
    while (!isnull(it)) {
        if (dom_node_tag(it) == HTML_TAG_OPTION) {

            if (dom_node_has_attr(it, svl("selected"))) msg__(out, svl(" *\t"));
            else msg__(out, svl("\t"));

            msg__(out, svl(" | value: ")); 
            StrView value = dom_node_attr_value(it, svl("value"));
            if (value.len) msg_ln__(out, value);
            else msg__(out, svl("\"\"\n")); 

        }

        it = dom_node_next(it);
    }

    return Ok;
}

static Err
cmd_toggle_checkbox(Session session[_1_], DomNode n, UserLine line[_1_], CmdOut cout [_1_]) {

    try (user_line_cut_cmd(line, cout));

    HtmlDocPtr* d;
    try( session_current_doc(session, &d));

    bool* checked = lipfn(DomNodePtr,bool,get)(htmldoc_checked_boxes(d->ptr), &n.ptr);
    if (!checked) fail_e("could not find input checkbox node in internal set");
    *checked = !*checked;
    return session_doc_draw(session, cout);
}



static Err
cmd_change_radio(Session session[_1_], DomNode n, UserLine line[_1_], CmdOut cout [_1_]) {
    try (user_line_cut_cmd(line, cout));
    try( mark_radio_button(n));
    return session_doc_draw(session, cout);
}

static Err _show_request_(
    TabNode t[_1_],
    DomNode  input_node,
    CmdOut* out
) {
    TabNode* tab_node;
    HtmlDocPtr* d;
    try( tab_node_current_node(t, &tab_node));
    try( tab_node_current_doc(t, &d));

    DomNode form = dom_node_find_parent_form(input_node);
    if (isnull(form)) { return "expected form, not found"; }

    Request r = (Request){0};
    Err e     = Ok;
    tryjmp(e,Clean, request_from_form_node(&r, form, htmldoc_url(d->ptr), htmldoc_checked_boxes(d->ptr)));
    tryjmp(e,Clean, request_show(&r, out));

Clean:
    request_clean(&r);
    return e;
}

Err
cmd_input_show_request(CmdParams p[_1_], DomNode node) {
    if ((dom_node_tag(node) == HTML_TAG_INPUT  && dom_node_attr_has_value(node, svl("type"), svl("submit"))) 
    ||  (dom_node_tag(node) == HTML_TAG_BUTTON && (dom_node_attr_has_value(node, svl("type"), svl("submit"))
                                                  || !dom_node_has_attr(node, svl("type"))))
    ) {
        TabNode* tab;
        try( tablist_current_tab(session_tablist(p->s), &tab));
        return _show_request_(tab, node, cmd_params_cmd_out(p));
    }

    return "cannot show request of node, should be an submit input or a submit (or non typed) button";
}


Err
cmd_input_default_node(CmdParams p[_1_], DomNode node) {
    TabNode* tab;
    try( tablist_current_tab(session_tablist(p->s), &tab));
    UrlClient* url_client = session_url_client(p->s);

    if (cmd_params_match_char(p, '=')) {
        try(cmd_input_set_node(p, node));
        try(cmd_params_cut_cmd(p));
        return tab_node_tree_append_submit_input_node(tab, node, url_client, p->s, cmd_params_cmd_out(p));
    }

    try(cmd_params_cut_cmd(p));

    if (dom_node_tag(node) == HTML_TAG_INPUT) {

        if (dom_node_attr_has_value(node, svl("type"), svl("submit"))) 
            return tab_node_tree_append_submit_input_node(tab, node, url_client, p->s, cmd_params_cmd_out(p));

        else if (dom_node_attr_has_value(node, svl("type"), svl("checkbox"))) 
            return cmd_toggle_checkbox(p->s, node, cmd_params_user_line(p), cmd_params_cmd_out(p));

        else if (dom_node_attr_has_value(node, svl("type"), svl("radio"))) 
            return cmd_change_radio(p->s, node, cmd_params_user_line(p), cmd_params_cmd_out(p));
    } else if (dom_node_tag(node) == HTML_TAG_BUTTON
               && (dom_node_attr_has_value(node, svl("type"), svl("submit")) || !dom_node_has_attr(node, svl("type")))) {

        return tab_node_tree_append_submit_input_node(tab, node, url_client, p->s, cmd_params_cmd_out(p));

    } else if (dom_node_tag(node) == HTML_TAG_SELECT)
        return cmd_select_elem_show_options(&node, cmd_params_cmd_out(p));


    return "invalid input node for command";
}


static Err
_get_dom_node_at_(ArlOf(DomNode) node_arl[_1_], size_t ix, DomNode outnode[_1_]) {
    DomNode* nodeptr = arlfn(DomNode, at)(node_arl, ix);
    if (!nodeptr) return "input element number invalid";
    *outnode = *nodeptr;
    return Ok;
}


static Err
_cmd_input_text_set_(Session session[_1_], DomNode n[_1_], const char* line, CmdOut cout[_1_]) {
    Err err = Ok;
    if (!*line) {
        ArlOf(char) masked = (ArlOf(char)){0};
        err = readpass_term(&masked, true);
        ok_then(err, dom_node_set_attr(*n, svl("value"), sv(&masked)));
        arlfn(char, clean)(&masked);
    } else {
        if (*line == ' ' || *line == '=') ++line;
        size_t len = strlen(line);
        if (len && line[len-1] == '\n') --len;
        err = dom_node_set_attr(*n, svl("value"), sv(line, len));
    }
    ok_then(err, session_doc_draw(session, cout));
    return err;
}


static Err
_cmd_input_select_set_(Session session[_1_], DomNode n[_1_], const char* line, CmdOut cmd_out[_1_]) {
    ArlOf(DomNode)* matches = &(ArlOf(DomNode)){0};
    Err e = Ok;

    DomNode it = dom_node_first_child(*n);
    while (!isnull(it)) {
        if (dom_node_type(it) == DOM_NODE_TYPE_ELEMENT && dom_node_tag(it) == HTML_TAG_OPTION) {
            StrView value = dom_node_attr_value(it, svl("value"));
            size_t linelen = strlen(line);
            if (linelen <= value.len && value.items && !strncmp(line, value.items, linelen)) {
                if (!arlfn(DomNode, append)(matches, &it)) {
                    e = "error: arl append failure";
                    goto Clean_Matches;
                }
            }

            tryjmp(e, Clean_Matches, dom_node_remove_attr(it, svl("selected")));
        }

        it = dom_node_next(it);
    }

    if (len__(matches) == 0) e = "no matches";
    else if (len__(matches) == 1) {
        e = Ok;
        DomNode* selected = arlfn(DomNode,at)(matches,0);
        if (!selected) return "error: arlfn failure";
        e = dom_node_set_attr(*selected, svl("selected"), svl(""));
        ok_then(e, session_doc_draw(session, cmd_out));
    } else e = "amiguous input";

Clean_Matches:
    arlfn(DomNode, clean)(matches);
    return e;
}


Err
cmd_input_info_node(CmdParams p[_1_], DomNode n) {
    Str* buf = &(Str){0};
    Err err = dom_node_to_str(n, buf);
    ok_then(err,  msg__(cmd_params_cmd_out(p), buf));
    str_clean(buf);
    return err;
}


Err cmd_input_set_node(CmdParams p[_1_], DomNode node) {
    Session* session = p->s;
    UserLine* ul     = cmd_params_user_line(p);
    const char* ln   = user_line_remaining(ul);
    user_line_skip_all(ul);
    StrView type = dom_node_attr_value(node, svl("type"));

    if (dom_node_tag(node) == HTML_TAG_SELECT)
        return _cmd_input_select_set_(session, &node, ln, cmd_params_cmd_out(p));
    else if (html_input_type_is_text_like(type) || str_eq_case(type, svl("password")))
        return _cmd_input_text_set_(session, &node, ln, cmd_params_cmd_out(p));

    return "input set not supported for element";
}



/* image commands */

Err _get_image_by_ix(Session session[_1_], size_t ix, DomNode outnode[_1_]) {
    HtmlDocPtr* htmldoc;
    try( session_current_doc(session, &htmldoc));
    ArlOf(DomNode)* images = htmldoc_imgs(htmldoc->ptr);
    DomNode* nodeptr = arlfn(DomNode, at)(images, ix);
    if (!nodeptr) return "image number invalid";
    *outnode = *nodeptr;
    return Ok;
}

Err cmd_image_print(CmdParams p[_1_], DomNode node) {
    Str* buf = &(Str){0};
    Err err = dom_node_to_str(node, buf);
    ok_then(err, msg__(cmd_params_cmd_out(p), buf));
    str_clean(buf);
    return err;
}


/* anchor commands */

static Err
cmd_anchor_open(CmdParams p[_1_], DomNode node, bool cache_req) {
    if (!p->s) return "error: expecting a session";
    TabNode* current_tab;
    try( tablist_current_tab(session_tablist(p->s), &current_tab));

    if(current_tab) {
        return tab_node_tree_append_ahref_from_node(
            current_tab , node, session_url_client(p->s), p->s, cache_req, cmd_params_cmd_out(p)
        );
    }
    
    return "error: where is the href if current tree is empty?";
}



Err
cmd_anchor_asterisk(CmdParams p[_1_], DomNode node) { return cmd_anchor_open(p, node, false); }

Err
cmd_anchor_slash(CmdParams p[_1_], DomNode node) { return cmd_anchor_open(p, node, true); }


Err cmd_print_node(CmdParams p[_1_], DomNode node) {
    Str* buf = &(Str){0};
    Err err = dom_node_to_str(node, buf);
    ok_then(err,  msg__(cmd_params_cmd_out(p), buf));
    str_clean(buf);
    return err;
}

Err _cmd_lexbor_node_print_(ArlOf(DomNode) node_arl[_1_], size_t ix, CmdOut out[_1_]) {
    DomNode node;
    try( _get_dom_node_at_(node_arl, ix, &node));
    Str* buf = &(Str){0};
    Err err = dom_node_to_str(node, buf);

    ok_then(err,  msg__(out, buf));
    str_clean(buf);
    return err;
}

Err
run_cmd_for_tablist_range(CmdParams p[_1_], TabList tl[_1_], tabnodeCmdCallback cb) {
    (void)p;(void)tl;(void)cb;
    return Ok;
}

