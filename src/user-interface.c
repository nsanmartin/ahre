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

#include <errno.h>
#include <stdlib.h>

#include "sys.h"
#include "error.h"
#include "bookmark.h"
#include "cmd.h"
#include "cmd-out.h"
#include "constants.h"
#include "mem.h"
#include "ranges.h"
#include "url.h"
#include "user-input.h"
#include "user-out.h"
#include "user-interface.h"
#include "utils.h"
#include "readpass.h"
#include "wrapper-lexbor-curl.h"
#include "range-parse.h"
#include "htmldoc.h"
#include "writer.h"
#include "generic.h"
#include "wrapper-lexbor-curl.h"


#define CMD_NO_PARAMS 0x1
#define CMD_CHAR 0x2
#define CMD_EMPTY 0x4
#define CMD_ANY 0x8

typedef Err nodeCmdCallback (CmdParams p[_1_], DomNode n);
typedef ArlOf(DomNode)* nodeCollectionCallback (HtmlDoc h[_1_]);


#define Hotl_LipMap_KT CurlPtr
#define Hotl_LipMap_VT Str
#include <hotl/lipmap.h>

/* internal linkage */

static Err
get_range_and_nodes(CmdParams p[_1_], Range r[_1_], ArlOf(DomNode)* collection[_1_], nodeCollectionCallback cb) {
    HtmlDocPtr* h;
    try(session_current_doc(p->s, &h));
    *collection = cb(h->ptr);
    try( basic_range_from_parse(&p->rp, 0, len__(*collection), r));
    if (r->end <= r->beg) return "error: bad range";
    return Ok;
}

static inline bool _char_cmd_match_(SessionCmd* cmd, CmdParams p[_1_]) {
    return cmd->flags & CMD_CHAR && cmd_params_match_char(p, cmd->name[0]);
}


static inline bool _empty_match_(SessionCmd* cmd, CmdParams p[_1_]) {
    return cmd->flags & CMD_EMPTY && cmd_params_cmd_end_skipping_space(p);
}

static inline bool _no_params_match_(SessionCmd* cmd, CmdParams p[_1_]) {
    return cmd->flags & CMD_NO_PARAMS && !cmd_params_cmd_end_skipping_space(p);
}

static inline bool _any_match_(SessionCmd* cmd) { return cmd->flags & CMD_ANY; }


static inline bool _name_match_(SessionCmd* cmd, CmdParams p[_1_]) {
    StrView word = cmd_params_word_view(p);
    if (word.len && cmd_match_prefix(word, cmd->name, cmd->match, p))  {
        cmd_params_skip(p, word.len);
        return true;
    }
    return false;
}

static bool _is_help_cmd_end_(CmdParams p[_1_]) {
    cmd_params_skip_space(p);
    if (user_line_match_char(cmd_params_user_line(p), '?')) {
        if (user_line_cmd_end(cmd_params_user_line(p))) return true;
        user_line_unskip(cmd_params_user_line(p), 1);
    }
    return false;
}


static Err run_cmd_help(SessionCmd cmd[_1_], CmdOut out[_1_]) {
#define RUN_CMD_DOC_TODO_MSG \
    "Not documented command.\n"\
    "TODO: document it.\n"
    if (!cmd->help && !cmd->subcmds) 
        try(msg__(out, svl(RUN_CMD_DOC_TODO_MSG)));
    if (cmd->help)
        try(msg__(out, (char*)cmd->help));
    if (cmd->subcmds) {
        msg__(out, svl("sub commands:\n"));
        for (SessionCmd* sub = cmd->subcmds; sub->name ; ++sub) {
            if (sub->flags & CMD_CHAR) {
                msg__(out, svl("  '"));
                msg_ln__(out, sub->name);
            } else if (sub->flags & CMD_EMPTY) {
                msg__(out, svl("  <empty>\n"));
            } else if (sub->flags & CMD_ANY) {
                msg__(out, svl("  <any> "));
                msg_ln__(out, (char*)sub->name);
            } else if (sub->name) {
                msg__(out, svl("  "));
                msg_ln__(out, (char*)sub->name);
            }
        }
    }
    return Ok;
}


static Err
run_cmd_for_dom_node_range(CmdParams p[_1_], Range r[_1_], ArlOf(DomNode) collection[_1_], nodeCmdCallback cb) {
    for_range(r, i) {
        DomNode* nodeptr = arlfn(DomNode, at)(collection, i);
        if (!nodeptr) return "invalid id\n";
        Err err = cb(p, *nodeptr);
        if (err) msg_ln__(cmd_params_cmd_out(p), err);
    }
    return Ok;
}


static Err run_cmd_for_indep_dom_node_range(CmdParams p[_1_], nodeCollectionCallback arlcb, nodeCmdCallback nodecb) {
    ArlOf(DomNode)* nodes;
    Range r;
    try(get_range_and_nodes(p, &r, &nodes, arlcb));
    return run_cmd_for_dom_node_range(p, &r, nodes, nodecb);
}


static Err run_cmd_for_htmldoc_single_input_node(CmdParams p[_1_], nodeCmdCallback cb) {
    ArlOf(DomNode)* inputs;
    Range r;
    try(get_range_and_nodes(p, &r, &inputs, htmldoc_inputs));
    if (range_len(&r) != 1) return "range must have len==1 for requested command";

    DomNode* n = arlfn(DomNode,at)(inputs,r.beg);
    if (!n) return "error: input id invalid";
    return cb(p, *n);
}


static Err run_cmd__(CmdParams p[_1_], SessionCmd cmdlist[]) {
    cmd_params_skip_space(p);
    for (SessionCmd* cmd = cmdlist; cmd->name ; ++cmd) {
        if (_any_match_(cmd)) return cmd->fn(p);
        if (_char_cmd_match_(cmd, p)) {
            if (_is_help_cmd_end_(p)) {
                try(cmd_params_cut_cmd(p));
                return run_cmd_help(cmd, cmd_params_cmd_out(p));
            }
            return cmd->fn(p);
        } else if (_name_match_(cmd, p)) {
            if (_is_help_cmd_end_(p)) {
                try(cmd_params_cut_cmd(p));
                return run_cmd_help(cmd, cmd_params_cmd_out(p));
            }
            if (_no_params_match_(cmd, p)) return  "unexpected cmd param";
            else return cmd->fn(p);
        } else if (_empty_match_(cmd, p)) return cmd->fn(p);
    }
    UserLine* ul = cmd_params_user_line(p);
    Err err = err_fmt("invalid command: %s", user_line_full(ul));
    user_line_exhaust(ul);
    return err;
}


static Err run_cmd_on_range__(CmdParams p[_1_], SessionCmd cmdlist[], int base) {
    cmd_params_skip_space(p);
    try(cmd_params_parse_range(p, base));
    return run_cmd__(p, cmdlist);
}


/* anchor commands */

#define CMD_ANCHOR_PRINT_DOC "Print anchor range info"
static Err cmd_anchor_print_range(CmdParams p[_1_]) {
    try(cmd_params_cut_cmd(p)); //"expecting end of cmd";
    return run_cmd_for_indep_dom_node_range(p, htmldoc_anchors, cmd_print_node);
}



static Err
cmd_anchor_open_range(CmdParams p[_1_], nodeCmdCallback cb) {
    Range r;
    ArlOf(DomNode)* anchors;
    try(get_range_and_nodes(p, &r, &anchors, htmldoc_anchors));

    try( run_cmd_for_dom_node_range(p, &r, anchors, cb));

    if (range_len(&r) == 1)
        try(tablist_set_currents_last_child_as_current(session_tablist(p->s)));

    return Ok;
}


static Err
cmd_anchor_asterisk_range(CmdParams p[_1_]) {
    return cmd_anchor_open_range(p, cmd_anchor_asterisk);
}

static Err
cmd_anchor_slash_range(CmdParams p[_1_]) {
    return cmd_anchor_open_range(p, cmd_anchor_slash);
}


static Err
request_arl_to_file(CmdParams p[_1_], StrView path, ArlOf(Request) rs[_1_]) {
    ArlOf(FilePtr)        fps       = (ArlOf(FilePtr)){0};
    ArlOf(CurlPtr)        handles   = (ArlOf(CurlPtr)){0};
    ArlOf(CurlMultiSgPtr) failed    = (ArlOf(CurlMultiSgPtr)){0};
    ArlOf(Str)            fnames    = (ArlOf(Str)){0};
    Err                   e         = Ok;

    LipOf(CurlPtr,Str) curl2file = (LipOf(CurlPtr,Str)){0};
    if (lipfn(CurlPtr,Str,init)(&curl2file, (LipInitArgs){.sz=4})) return err_internal("lip init failure");

    UrlClient* uc = session_url_client(p->s);
    foreach__(Request,rs,req) {
        FilePtr* fpp   = NULL;
        CurlPtr* cpp   = NULL;
        Str*     pathp = NULL;
        try(arl_append_zero(FilePtr,&fps,fpp));
        try(arl_append_zero(CurlPtr,&handles,cpp));
        try(arl_append_zero(Str,&fnames,pathp));
        Err msg = request_to_handle(req, uc, path.items, fpp, pathp, cpp);
        if (msg) {
            msg_ln__(p,msg);
            if (pathp) { str_clean(pathp); *pathp = (Str){0}; }
            if (cpp) { curl_ptr_clean(cpp); }
            if (fpp) { file_close(fpp->ptr); *fpp = (FilePtr){0}; };
            if (!fps.len || !fnames.len || !handles.len) {e=err_internal("arl appended but is empty"); goto Clean;}
            //TODO1: use pop
            --fps.len;
            --handles.len;
            --fnames.len;
        } else {
            if (lipfn(CurlPtr,Str,set)(&curl2file, cpp, pathp)) {
                e=err_internal("lit append failure");
                goto Clean;
            }
        }
    }

    CurlMuliPtr multi = url_client_multi(uc);
    foreach__(CurlPtr,&handles,cpp) { tryjmp(e,Clean,w_curl_multi_add_handle(multi, *cpp)); }

    e = w_curl_multi_perform_poll(multi, &failed);
    size_t failedcount = len__(&failed);
    if (failedcount) {
        foreach__(CurlMultiSgPtr,&failed,f) {
            Str* fname = lipfn(CurlPtr,Str,get)(&curl2file, &(*f)->easy_handle);
            if (!fname || !len__(fname)) {e=err_internal("lip miss unexpected");  goto Clean;}
            msg__(p, sv(fname));
            msg__(p, sv(" download failed: "));
            msg_ln__(p,  curl_easy_strerror((*f)->data.result));
            remove(fname->items);
        }
    }

    w_curl_multi_remove_handles(multi, &handles, cmd_params_cmd_out(p));

    size_t count = len__(&handles);
    msg_ui_b10__(p, count - failedcount);
    msg_ln__(p, " files saved.");
    if (failedcount) {
        msg_ui_b10__(p, failedcount);
        msg_ln__(p, " downloads failed.");
    }
Clean:
    foreach__(FilePtr,&fps,fpp) { file_close(fpp->ptr); }
    arlfn(CurlMultiSgPtr,clean)(&failed);
    arlfn(FilePtr,clean)(&fps);
    arlfn(CurlPtr,clean)(&handles);
    arlfn(Str,clean)(&fnames);
    lipfn(CurlPtr,Str,clean)(&curl2file);
    return e;
}


static Err
cmd_anchor_save_range(CmdParams p[_1_]) {
    StrView path;
    try (cmd_params_pop_last_path(p, &path));
    ArlOf(DomNode)* anchors;
    Range r;
    try(get_range_and_nodes(p, &r, &anchors, htmldoc_anchors));
    if (range_len(&r) > 1 && !path_is_dir(path.items)) 
        return err_fmt("anchor ranges only can be saved to existing directoriesm not: %s\n", path.items);

    ArlOf(Request) rs = (ArlOf(Request)){0};
    Err            e  = Ok;
    tryjmp(e,Clean, dom_node_range_to_request_get_arl(&r, anchors, p, false, svl("href"), &rs));
    tryjmp(e,Clean, request_arl_to_file(p, path, &rs));
Clean:
    arlfn(Request,clean)(&rs);
    return e;
}


static SessionCmd _cmd_anchor_[] =
    { {.name="\"", .fn=cmd_anchor_print_range,    .help=CMD_ANCHOR_PRINT_DOC, .flags=CMD_CHAR}
    , {.name="",   .fn=cmd_anchor_asterisk_range, .help=NULL,                 .flags=CMD_EMPTY}
    , {.name="*",  .fn=cmd_anchor_asterisk_range, .help=NULL,                 .flags=CMD_CHAR}
    , {.name="/",  .fn=cmd_anchor_slash_range,    .help=NULL,                 .flags=CMD_CHAR}
    , {.name="save",.fn=cmd_anchor_save_range,    .help=NULL,                 .match=1}
    , {0}
    };

/* input commands ({) */

static Err cmd_input_info(CmdParams p[_1_]) { return run_cmd_for_indep_dom_node_range(p, htmldoc_inputs, cmd_print_node); }

static Err cmd_input_sharp(CmdParams p[_1_]) {
    return run_cmd_for_indep_dom_node_range(p, htmldoc_inputs, cmd_input_show_request); 
}


static Err cmd_input_submit(CmdParams p[_1_]) {
    ArlOf(DomNode)* nodes;
    Range r;
    try(get_range_and_nodes(p, &r, &nodes, htmldoc_inputs));
    try( run_cmd_for_dom_node_range(p, &r, nodes, cmd_input_default_node));

    if (range_len(&r) == 1) 
        try(tablist_set_currents_last_child_as_current(session_tablist(p->s)));

    return Ok;
}

#define CMD_INPUT_SET \
    "{= [VALUE]\n\n"\
    "If VALUE is given, sets the value of an input element.\n"\
    "If not, user's input is hidden (useful for passwords).\n"
static Err cmd_input_set(CmdParams p[_1_]) { 
    return run_cmd_for_indep_dom_node_range(p, htmldoc_inputs, cmd_input_set_node); 
}



#define CMD_INPUT_SAVE "{ID save [FILENAME].\n"
static Err cmd_input_save(CmdParams p[_1_]) { return run_cmd_for_htmldoc_single_input_node(p, cmd_input_save_node); }

static SessionCmd _cmd_input_[] =
    { {.name="\"", .fn=cmd_input_info,    .help=NULL,          .flags=CMD_CHAR}
    , {.name="",   .fn=cmd_input_submit,  .help=NULL,          .flags=CMD_EMPTY}
    , {.name="*",  .fn=cmd_input_submit,  .help=NULL,          .flags=CMD_CHAR}
    , {.name="#",  .fn=cmd_input_sharp ,  .help=NULL,          .flags=CMD_CHAR}
    , {.name="=",  .fn=cmd_input_set,     .help=CMD_INPUT_SET, .flags=CMD_CHAR}
    , {.name="save",.fn=cmd_input_save,.help=NULL,.match=1}
    , {0}
    };


Err cmd_input_save_node(CmdParams p[_1_], DomNode node) {
    if (!dom_node_attr_has_value(node, svl("type"), svl("submit")))
        return "warn: save command only applicable to submit inputs\n";

    StrView path;
    try (cmd_params_pop_last_path(p, &path));
    HtmlDocPtr* htmldoc;
    try( session_current_doc(p->s, &htmldoc));
    LipOf(DomNodePtr,bool)* checkboxes = htmldoc_checked_boxes(htmldoc->ptr);
    DomNode form = dom_node_find_parent_form(node);
    if (isnull(form)) return "expected form, not found";
    Err e = Ok;

    ArlOf(Request) rs = (ArlOf(Request)){0};
    Request* r;
    try(arl_append_zero(Request,&rs,r));
    tryjmp(e,Clean, request_from_form_node(r, form, htmldoc_url(htmldoc->ptr), checkboxes));
    tryjmp(e,Clean, request_arl_to_file(p, path, &rs));

Clean:
    arlfn(Request,clean)(&rs);
    return e;
}

/* set session comands */


#define CMD_SESSION_SET_BOOKMARKS \
    "Set the default bookmarks file, so that commands that use the default\n"\
    "bookmarks file use this as target (such as '.+SECTION', 'bookmarks show').\n"\
    "To simply show a different bookmarks file than the default and navigate to\n"\
    "its links you can just 'get FILENAME' to open it.\n"

#define CMD_SESSION_INPUT \
    "Sets the 'input mode'.\nModes avalable are:\n" \
    "    fgets\n" \
    "    visual\n" 
#define CMD_SESSION_JS \
    "Enable or disable js engine for session.\n" \
    "1 enables it, 0 disables it.\n"
static SessionCmd _cmd_session_set_[] = 
    { {.name="bookmark",     .match=1, .fn=cmd_set_session_bookmark,   .help=CMD_SESSION_SET_BOOKMARKS}
    , {.name="forms",        .match=1, .fn=cmd_set_session_forms,      .help=NULL}
    , {.name="input",        .match=1, .fn=cmd_set_session_input,      .help=CMD_SESSION_INPUT}
    , {.name="js",           .match=1, .fn=cmd_set_session_js,         .help=CMD_SESSION_JS}
    , {.name="monochrome",   .match=1, .fn=cmd_set_session_monochrome, .help=NULL}
    , {.name="ncols",        .match=1, .fn=cmd_set_session_ncols,      .help=NULL}
    , {.name="winsz",        .match=1, .fn=cmd_set_session_winsz,      .help=NULL}
    , {0}
    };

/* set commands */
#define SESSION_SET_DOC "Sets a session conf\n"
static Err cmd_session_set(CmdParams p[_1_]) { return run_cmd__(p, _cmd_session_set_); }


/* tab commands (|) */


static SessionCmd _cmd_tabs_[] =
    { {.name="_",    .fn=cmd_tabs_back,      .help=NULL, .flags=CMD_CHAR}
    , {.name="",     .fn=cmd_tabs_info,      .help=NULL, .flags=CMD_ANY}
    , {0}
};


static Err cmd_doc_scripts_list(CmdParams p[_1_]) {
    HtmlDocPtr* h;
    try(session_current_doc(p->s, &h));
    size_t head_scripts_count = len__(htmldoc_head_scripts(h->ptr));
    size_t body_scripts_count = len__(htmldoc_body_scripts(h->ptr));

    CmdOut* out = cmd_params_cmd_out(p);
    try(msg__(out, svl("head script count: ")));
    try(cmd_out_msg_append_ui_as_base10(out, head_scripts_count));
    try(msg__(out, svl("\nbody script count: ")));
    try(cmd_out_msg_append_ui_as_base10(out, body_scripts_count));
    try(msg__(out, svl("\n")));
    return Ok;
}


#define CMD_SCRIPTS_LOCAL \
    "Load script frfom local file using current documnt's javascript runtime.\n"
static Err cmd_doc_scripts_local(CmdParams p[_1_]) {
    HtmlDocPtr* h;
    try(session_current_doc(p->s, &h));
    CmdOut* out = cmd_params_cmd_out(p);
    StrView path;
    try (cmd_params_pop_last_path(p, &path));

    if (path_is_dir(path.items)) {
        ArlOf(Str) fnames = (ArlOf(Str)){0};
        Err err = Ok;
        tryjmp(err, Clean_Fnames, append_fnames_from_dir(path.items, &fnames));
        foreach__(Str, &fnames, filename) {
            Err js_eval_err = htmldoc_eval_js_file(h->ptr, p->s, filename->items, out);
            if (is_js_eval_err(js_eval_err)) {
                tryjmp(err,Clean_Fnames, msg_ln__(out, sv(js_eval_err)));
            }
            else tryjmp(err, Clean_Fnames, js_eval_err);
        }

Clean_Fnames:
        arlfn(Str,clean)(&fnames);
        return err;
    }
    return htmldoc_eval_js_file(h->ptr, p->s, path.items, out);
}

static Err
cmd_doc_scripts_save_single_file(HtmlDoc h[1], const char* filename, Range r[_1_], CmdOut out[1]) {
    Err     e  = Ok;
    FilePtr fp = (FilePtr){0};
    Writer  w;
    try(file_open(filename, "w", &fp.ptr));
    tryjmp(e, Clean, file_writer_init(&w, fp.ptr));
    tryjmp(e, Clean, htmldoc_script_write_all(h, r, &w));
Clean: ; // TCC requires this
    Err e1 = file_close(fp.ptr);
    if (!e1) e = msg__(out, svl("script(s) saved\n"));
    else e = e1;
    return e;
}

static Err
cmd_doc_scripts_save(CmdParams p[_1_]) {
    Err e = Ok;
    HtmlDocPtr* h;
    try(session_current_doc(p->s, &h));
    Range r;
    try(htmldoc_scripts_range_from_parsed_range(h->ptr, &p->rp, &r));
    StrView path;
    try (cmd_params_pop_last_path(p, &path)); // "expecting a path where to write the scripts";
    if (!path_is_dir(path.items))
        return cmd_doc_scripts_save_single_file(h->ptr, path.items, &r, cmd_params_cmd_out(p));

    Str script_filename = (Str){0};
    for (size_t it = r.beg; it < r.end; ++it) {
        FILE* fp = NULL;
        Writer w;
        tryjmp(e,Clean, str_append(&script_filename, path));
        tryjmp(e,Clean, str_append(&script_filename, svl("/script-")));
        tryjmp(e,Clean, str_append_ui_as_base10(&script_filename, it));
        tryjmp(e,Clean, str_append(&script_filename, svl(".js")));

        tryjmp(e,Clean, file_open(script_filename.items, "w", &fp));
        tryjmp(e,Clean, file_writer_init(&w, fp));
        tryjmp(e,Clean, htmldoc_script_write(h->ptr, it, &w));
        tryjmp(e, Clean, msg__(cmd_params_cmd_out(p), svl("script(s) saved\n")));
Clean:
        str_reset(&script_filename);
        if (fp) { file_close(fp); fp = NULL; }
        if (e) break;
    }
    str_clean(&script_filename);
    return e;
}


#define CMD_SCRIPTS_FETCH \
    "Fetch scripts for current document.\n" \
    "Useful while debugging when document wan initially fetched with javascript disabled.\n"\
    "If scripts were alredy fetched, it does nothing."
static Err cmd_doc_scripts_fetch(CmdParams p[_1_]) {
    if (!range_parse_is_none(&p->rp)) return "cmd doc scripts fetch does not allow range. ";
    HtmlDocPtr* h;
    try(session_current_doc(p->s, &h));
    if (len__(htmldoc_head_scripts(h->ptr)) + len__(htmldoc_body_scripts(h->ptr)))
        return "warn: htmldoc must have no scripts before fetching them";
    CurlPtr easy;
    try(w_curl_easy_init(&easy));
    Err e = htmldoc_fetch_scripts(h->ptr, session_url_client(p->s), easy, cmd_params_cmd_out(p));
    curl_ptr_clean(&easy);
    return e;
}




static Err cmd_doc_scripts_msg(CmdParams p[_1_]) {
    try(cmd_params_cut_cmd(p));
    HtmlDocPtr* h;
    try(session_current_doc(p->s, &h));
    Writer w;
    try(msg_writer_init(&w, cmd_out_msg(cmd_params_cmd_out(p))));
    Range r;
    try(htmldoc_scripts_range_from_parsed_range(h->ptr, &p->rp, &r));
    return htmldoc_script_write_all(h->ptr, &r, &w);
}


/* doc scripts commands */
static SessionCmd _cmd_doc_scripts_[] =
    { {.name="",     .fn=cmd_doc_scripts_msg,  .help=NULL, .flags=CMD_EMPTY}
    , {.name="'",    .fn=cmd_doc_scripts_list, .help=NULL, .flags=CMD_CHAR}
    , {.name="\"",   .fn=cmd_doc_scripts_msg,  .help=NULL, .flags=CMD_CHAR}
    , {.name="fetch",.fn=cmd_doc_scripts_fetch,.help=CMD_SCRIPTS_FETCH, .match=1}
    //TODO0 move, not range cmd
    , {.name="local",.fn=cmd_doc_scripts_local,.help=CMD_SCRIPTS_LOCAL, .match=1}
    , {.name="save", .fn=cmd_doc_scripts_save, .help=NULL, .match=1}
    , {0}
};


#define CMD_CURL_SET "Set a curl option.\n"\
    "TODO: enumerate all available options.\n"
Err cmd_curl_set(CmdParams p[_1_]);
static SessionCmd _cmd_curl_[] =
    { [0]={.name="version", .match=1, .fn=cmd_curl_version, .help=CMD_CURL_VERSION_DOC}
    , [1]={.name="set",     .match=1, .fn=cmd_curl_set,     .help=CMD_CURL_SET}
    , [2]={0}
    };


#define CMD_CURL_DOC "Curl commands.\n"
static Err cmd_curl(CmdParams p[_1_]) { return run_cmd__(p, _cmd_curl_); }

/* doc commands */

#define CMD_SCRIPTS \
    "Doc's scripts cmd (only if js is enabled)\n" \
    "It accepts range (like in $%p), but is range of the scripts in the document, no lines.\n"
static inline Err cmd_scripts(CmdParams p[_1_]) {
    return run_cmd_on_range__(p, _cmd_doc_scripts_, 10);
}

#define CMD_DOC_FETCH \
    "Fetchs the current document.\n"
static inline Err cmd_doc_fetch(CmdParams p[_1_]) { return cmd_fetch(p->s, cmd_params_cmd_out(p)); }


#define CMD_DOC_PARSE \
    "(Re)parses the current document.\n"
static inline Err cmd_doc_parse(CmdParams p[_1_]) { return cmd_parse(p->s, cmd_params_cmd_out(p)); }



static SessionCmd _cmd_doc_[] =
    { {.name="",        .fn=cmd_doc_info,              .help=CMD_DOC_INFO_DOC,     .flags=CMD_EMPTY}
    , {.name="+",       .fn=cmd_doc_bookmark_add,      .help=CMD_DOC_BOOKMARK_ADD, .flags=CMD_CHAR}
    , {.name="\"",      .fn=cmd_doc_info,              .help=CMD_DOC_INFO_DOC,     .flags=CMD_CHAR}
    , {.name="console", .match=3, .fn=cmd_doc_console, .help=CMD_DOC_CONSOLE}
    , {.name="cookies", .match=3, .fn=cmd_doc_print_cookies, .help=NULL}
    , {.name="draw",    .match=1, .fn=cmd_doc_draw,    .help=CMD_DOC_DRAW}
    , {.name="fetch",   .match=1, .fn=cmd_doc_fetch,   .help=CMD_DOC_FETCH}
    , {.name="js",      .match=1, .fn=cmd_doc_js,      .help=CMD_DOC_JS}
    , {.name="parse",   .match=1, .fn=cmd_doc_parse,   .help=CMD_DOC_PARSE}
    , {.name="save",    .match=1, .fn=cmd_doc_save,    .help=CMD_DOC_SAVE}
    , {0}
};

/* texbuf commands */

static SessionCmd _cmd_textbuf_[] =
    { {.name="",      .fn=cmd_textbuf_print,             .help=NULL,             .flags=CMD_EMPTY}
    , {.name="\"",    .fn=cmd_textbuf_info,              .help=CMD_DOC_INFO_DOC, .flags=CMD_CHAR}
    , {.name="g",     .match=1, .fn=cmd_textbuf_global,  .help=NULL}
    , {.name="n",     .match=1, .fn=cmd_textbuf_print_n, .help=NULL, .flags=CMD_NO_PARAMS}
    , {.name="print", .match=1, .fn=cmd_textbuf_print,   .help=NULL, .flags=CMD_NO_PARAMS}
    , {.name="save",  .match=1, .fn=cmd_textbuf_write,   .help=NULL }
    , {0}
};

/* image commands (() */


static Err
cmd_image_info(CmdParams p[_1_]) {
    ArlOf(DomNode)* images;
    Range r;
    try(get_range_and_nodes(p, &r, &images, htmldoc_imgs));
    return run_cmd_for_dom_node_range(p, &r, images, cmd_image_print);
}

static Err cmd_image_save_range(CmdParams p[_1_]) {
    StrView path;
    try (cmd_params_pop_last_path(p, &path)); // "expecting a path where to write";
    ArlOf(DomNode)* images;
    Range r;
    try(get_range_and_nodes(p, &r, &images, htmldoc_imgs));
    if (range_len(&r) > 1 && !path_is_dir(path.items)) 
        return err_fmt("image ranges only can be saved to existing directories, not: %s\n", path.items);

    ArlOf(Request) rs = (ArlOf(Request)){0};
    Err            e  = Ok;
    tryjmp(e,Clean, dom_node_range_to_request_get_arl(&r, images, p, false, svl("src"), &rs));
    tryjmp(e,Clean, request_arl_to_file(p, path, &rs));
Clean:
    arlfn(Request,clean)(&rs);
    return Ok;
}

static SessionCmd _cmd_image_[] =
    { {.name="\"",   .fn=cmd_image_info,       .help=NULL, .flags=CMD_CHAR}
    , {.name="save", .fn=cmd_image_save_range, .help=NULL, .match=1}
    , {0}
    };


#define CMD_BOOKMARKS_LIST_SECTIONS_DOC \
    "List the sections in curent file, asuming it is a bookmarks file.\n"\
    "This command is not very useful and once we implement the 'g' option for\n"\
    "search regex will be removed (and we'll use simply ':g/^#' while visiting a\n"\
    "bookmarks file).\n"
static SessionCmd _cmd_bookmarks_[] =
    { {.name="\"",   .fn=cmd_bookmarks_list_sections, .help=CMD_BOOKMARKS_LIST_SECTIONS_DOC, .flags=CMD_CHAR}
    , {.name="",     .fn=cmd_bookmarks_show,          .help=NULL, .flags=CMD_EMPTY}
    , {.name="show", .fn=cmd_bookmarks_show,          .help=NULL, .match=1}
    , {0}
    };

#define CMD_BOOKMARKS_DOC \
    "Bookmarks\n"\
    "A bookmarks doc is any one that has the structure of w3m bookmark.html\n"\
    "(that is stored in $HOME/.w3m by w3m).\n"\
    "ahre uses as default bookmarks file $XDG_CONFIG_HOME/bookmark.html (or \n"\
    "$HOME/.config/ahre if not defined).\n\n"
static Err cmd_bookmarks(CmdParams p[_1_]) { return run_cmd__(p, _cmd_bookmarks_); }


#define CMD_ECHO_DOC "Prints in the message area the received parameters.\n"
static Err cmd_echo (CmdParams p[_1_]) { 
    if (!p->s) fail_e("NO SESSION!");
    StrView msg;
    if (!cmd_params_pop_rest(p, &msg)) fail_e("expecting a mesage ot echo");

    return msg_ln__(cmd_params_cmd_out(p), msg.items);
}

#define CMD_ANCHOR_DOC \
    "[ LINK_ID [SUB_COMMAND]\n\n"\
    "'[' commands are applied to the links present in the document.\n"
static Err cmd_anchor(CmdParams p[_1_]) { return run_cmd_on_range__(p, _cmd_anchor_, 36); }

#define CMD_HELP_DOC \
    "Ahre has char commands and word commands.\n" \
    "Word commands can be called with a substring, as long as there is no ambiguity.\n"\
    "Type SUB_COMMAND ? to get help for help in a sub command:\n\n"
static Err cmd_help(CmdParams p[_1_]);



#define CMD_QUIT_DOC "Quits ahre.\n"
static Err cmd_quit (CmdParams p[_1_]) { session_quit_set(p->s); return Ok;}


#define CMD_TABS_DOC "ahre tabs are tres of the visited urls.\n"
Err cmd_tabs(CmdParams p[_1_]) { return run_cmd_on_range__(p, _cmd_tabs_, 36); }

#define CMD_DOC_DOC "'.' command: commands related to the current document\n"
Err cmd_doc(CmdParams p[_1_]) { return run_cmd__(p, _cmd_doc_); }

static Err cmd_textbuf(CmdParams p[_1_]) {
    try( session_current_buf(p->s, &p->tb));
    return run_cmd_on_range__(p, _cmd_textbuf_, 10);
}

static Err cmd_sourcebuf(CmdParams p[_1_]) {
    try( session_current_src(p->s, &p->tb));
    return run_cmd_on_range__(p, _cmd_textbuf_, 10);
}


#define CMD_INPUT_DOC \
    "{ LINK_ID [SUB_COMMAND]\n\n"\
    "'{' commands are applied to the input elements present in the document.\n"
static Err cmd_input(CmdParams p[_1_]) { return run_cmd_on_range__(p, _cmd_input_, 36); }


static Err cmd_form_print(CmdParams p[_1_]) {
    /* p->ln = cstr_skip_space(p->ln); */
    /* const char* endptr; */
    /* try(parse_range(p->ln, &p->rp, &endptr, 36)); */
    /* p->ln = cstr_skip_space(endptr); */
    try(cmd_params_parse_range(p, 36));
    return run_cmd_for_indep_dom_node_range(p, htmldoc_forms, cmd_print_node);
}


#define CMD_IMAGE_DOC \
    "( LINK_ID [SUB_COMMAND]\n\n"\
    "'(' commands are applied to the images present in the document.\n"
Err cmd_image(CmdParams p[_1_]) { return run_cmd_on_range__(p, _cmd_image_, 36); }


#define CMD_HELP_IX 0
static SessionCmd _session_cmd_[] =
    { [CMD_HELP_IX]={.name="?",    .fn=cmd_help,        .help=CMD_HELP_DOC,      .flags=CMD_CHAR,      .subcmds=_session_cmd_               }
    , [ 1]={.name="bookmarks",     .fn=cmd_bookmarks,   .help=CMD_BOOKMARKS_DOC,                       .subcmds=_cmd_bookmarks_,   .match=1 }
    , [ 2]={.name="cache",         .fn=cmd_cache,       .help=CMD_CACHE_DOC,                                                       .match=2 }
    , [ 3]={.name="curl",          .fn=cmd_curl,        .help=CMD_CURL_DOC,                            .subcmds=_cmd_curl_,        .match=2 }
    , [ 4]={.name="echo",          .fn=cmd_echo,        .help=CMD_ECHO_DOC,                                                        .match=1 }
    , [ 5]={.name="get",           .fn=cmd_get,         .help=CMD_GET_DOC,                                                         .match=1 }
    , [ 6]={.name="post",          .fn=cmd_post,        .help=CMD_POST_DOC,                                                        .match=1 }
    , [ 7]={.name="quit",          .fn=cmd_quit,        .help=CMD_QUIT_DOC,      .flags=CMD_NO_PARAMS,                             .match=1 }
    , [ 8]={.name="set",           .fn=cmd_session_set, .help=SESSION_SET_DOC,                         .subcmds=_cmd_session_set_, .match=1 }
    , [ 9]={.name="$",             .fn=cmd_scripts,     .help=CMD_SCRIPTS,       .flags=CMD_CHAR                                            }
    , [10]={.name="|",             .fn=cmd_tabs,        .help=CMD_TABS_DOC,      .flags=CMD_CHAR,      .subcmds=_cmd_tabs_                  }
    , [11]={.name=".",             .fn=cmd_doc,         .help=CMD_DOC_DOC,       .flags=CMD_CHAR,      .subcmds=_cmd_doc_                   }
    , [12]={.name=":",             .fn=cmd_textbuf,     .help=NULL,              .flags=CMD_CHAR,      .subcmds=_cmd_textbuf_               }
    , [13]={.name="<",             .fn=cmd_sourcebuf,   .help=NULL,              .flags=CMD_CHAR,      .subcmds=_cmd_textbuf_               }
    , [14]={.name=FORM_OPEN_STR,   .fn=cmd_form_print,  .help=NULL,              .flags=CMD_CHAR                                            }
    , [15]={.name=ANCHOR_OPEN_STR, .fn=cmd_anchor,      .help=CMD_ANCHOR_DOC,    .flags=CMD_CHAR,      .subcmds=_cmd_anchor_                }
    , [16]={.name=INPUT_OPEN_STR,  .fn=cmd_input,       .help=CMD_INPUT_DOC,     .flags=CMD_CHAR,      .subcmds=_cmd_input_                 }
    , [17]={.name=IMAGE_OPEN_STR,  .fn=cmd_image,       .help=CMD_IMAGE_DOC,     .flags=CMD_CHAR,      .subcmds=_cmd_image_                 }
    , [18]={0}
    };

static Err cmd_help(CmdParams p[_1_]) {
    try(cmd_params_cut_cmd(p));
    return run_cmd_help(&_session_cmd_[CMD_HELP_IX], cmd_params_cmd_out(p));
}

/* commands section end */
/************************/


Err process_line(Session session[_1_], UserLine line[_1_], CmdOut cout[_1_]) {
    if (!line) { session_quit_set(session); return "no input received, exiting"; }
    user_line_skip_space(line);
    user_line_match_char(line, '\\');
    if (user_line_cmd_end(line)) {
        user_line_skip(line, 1);
        return Ok;
    }

    CmdParams p = (CmdParams){.s=session,.ln=*line,.out=cout};
    Err err = run_cmd__(&p, _session_cmd_);
    *line = p.ln;
    return err;
}

Err process_line_line_mode(Session* s, UserLine line[_1_], CmdOut cout[_1_]) {
    if (!s) return "error: no session :./";
    size_t logged_fetch_history = len__(session_fetch_history(s));
    try (process_line(s, line, cout));

    FetchHistoryEntry* last_entry = NULL;
    while ((last_entry = arlfn(FetchHistoryEntry,at)(session_fetch_history(s), logged_fetch_history))) {
        ++logged_fetch_history;
        try(cmd_out_std_append_ui_as_base10(cout, cast__(size_t)last_entry->size_download_t));
        if (last_entry->effective_url.len) {
            try(cmd_out_std_append(cout, sv("\t")));
            try(cmd_out_std_append_ln(cout, sv(last_entry->effective_url)));
        } else try(cmd_out_std_append(cout, sv("\n")));

    }

    return Ok;
}

Err process_line_vi_mode(Session* s, UserLine line[_1_], CmdOut cout[_1_]) {
    if (!s) return "error: no session :./";
    return process_line(s, line, cout);
}

#include <sys/ioctl.h>

Err ui_get_win_size(size_t nrows[_1_], size_t ncols[_1_]) {
    *nrows = 24;
    *ncols = 80;
    struct winsize w;
    const int rv = ioctl(STDOUT_FILENO, TIOCGWINSZ, &w);
    const int ioctl_errno = errno;
    if (rv < 0) {
        if (ioctl_errno != ENOTTY) return err_fmt("error: ioctl failure: %s", strerror(ioctl_errno));
    } else if ( w.ws_row != 0 &&  w.ws_col != 0) {
        *nrows = w.ws_row;
        *ncols = w.ws_col;
    }
    return Ok;
}
