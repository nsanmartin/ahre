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

#include "error.h"
#include "generic.h"
#include "htmldoc.h"
#include "url-client.h"
#include "str.h"



/* internal linkage */


static Err
_lexbor_parse_chunk_begin_(HtmlDoc htmldoc[_1_]) {
    lxb_html_document_t* lxbdoc = htmldoc_dom(htmldoc).ptr;
    if (LXB_STATUS_OK != lxb_html_document_parse_chunk_begin(lxbdoc)) 
        return "error: lex failed to init html document";
    textbuf_reset(htmldoc_sourcebuf(htmldoc));
    return Ok;
}


static Err
_lexbor_parse_chunk_end_(HtmlDoc htmldoc[_1_]) {
    lxb_html_document_t* lxbdoc = htmldoc_dom(htmldoc).ptr;
    lexbor_status_t lxb_status = lxb_html_document_parse_chunk_end(lxbdoc);
    if (LXB_STATUS_OK != lxb_status) 
        return err_fmt("error: lbx failed to parse html, status: %d", lxb_status);

    return textbuf_append_part(htmldoc_sourcebuf(htmldoc), "\0", 1);
}


static Err
url_client_set_write_fn_and_data_for_htmldoc(CurlPtr curl, HtmlDoc htmldoc[_1_]) {
    if (
       curl_easy_setopt(curl, CURLOPT_HEADERDATA, (HtmlDoc*)htmldoc)
    || curl_easy_setopt(curl, CURLOPT_HEADERFUNCTION, curl_header_callback)
    || curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, lexbor_parse_chunk_callback)
    || curl_easy_setopt(curl, CURLOPT_WRITEDATA, (HtmlDoc*)htmldoc)) {
        return "error configuring curl write fn/data";
    }
    return Ok;
}


Err
w_curl_set_url(CurlPtr curl, Url url[_1_]) {
    char* url_str = NULL;
    try( url_cstr_malloc(*url, &url_str));
    CURLcode code = curl_easy_setopt(curl, CURLOPT_URL, url_str);
    curl_free(url_str);
    if (CURLE_OK == code) return Ok;
    return err_fmt("error: curl failed to set url %s", curl_easy_strerror(code));

    // TODO: once this fix 
    // https://github.com/curl/curl/commit/5ffc73c78ec48f6ddf38c68ae7e8ff41f54801e6 
    // is available replace this implementation
    /* CURL* curlu = url_cu(htmldoc_url(htmldoc)); */
    /* CURLcode code = curl_easy_setopt(url_client->curl, CURLOPT_CURLU, curlu); */
    /* if (CURLE_OK == code) return Ok; */
    /* return err_fmt("error: curl failed to set urlL %s", curl_easy_strerror(code)); */
}


static Err _set_htmldoc_url_with_effective_url_(CurlPtr curl, HtmlDoc htmldoc[_1_]) {
    char* effective_url;
    try(w_curl_get_effective_url(curl, &effective_url));
    return url_set_url_or_fragment(htmldoc_url(htmldoc), effective_url);
}


static Err _fetch_tag_script_from_text_(lxb_dom_node_t node[_1_], ArlOf(Str) out[_1_]) {

    StrView data = dom_node_text_view((DomNode){.ptr=node});
    if (strview_skip_space_inplace(&data)) {
        Str* s = &(Str){0};
        try( str_append(s, &data));
        if (!arlfn(Str,append)(out,s)) {
            str_clean(s);
            return "error: append failure";
        }
    }
    return Ok;
}


static Err application_ldjson_script_node(lxb_dom_node_t node[_1_], ArlOf(Str) out[_1_]) {

    (void)node;
    Str* ptr = NULL;
    try(arl_append_zero(Str,out, ptr));
    try(str_append(ptr, svl("// aplication/ld+json script")));
    return Ok;
}


static Err _get_scripts_collection_(
    lxb_html_document_t   doc[_1_],
    lxb_dom_element_t     elem[_1_],
    lxb_dom_collection_t* arr_ptr[_1_]
) {
    *arr_ptr = lxb_dom_collection_make(&doc->dom_document, 32);
    if (*arr_ptr == NULL)
        return "error: lexbor failed to create Collection object";
    if (LXB_STATUS_OK !=
        lxb_dom_elements_by_tag_name(elem, *arr_ptr, (const lxb_char_t *) "script", 6))
        return  "error: lexbor failed to get scripts";
    return Ok;
}


static Err _split_remote_local_(
    lxb_dom_collection_t* elems, 
    ArlOf(Str)            scripts[_1_],
    ArlOf(Str)            urls[_1_],
    CmdOut                cmd_out[_1_]
) {
    for (size_t i = 0; i < lxb_dom_collection_length(elems); i++) {
        Err e = Ok;
        lxb_dom_element_t* element = lxb_dom_collection_element(elems, i);
        if (!element) return "error: lexbor collection failed to retrieve element";
        lxb_dom_node_t*   node = lxb_dom_interface_node(element);

        StrView type = dom_node_attr_value((DomNode){.ptr=node}, svl("type"));
        StrView src = dom_node_attr_value((DomNode){.ptr=node}, svl("src"));
        if (str_eq_case(type, sv("application/ld+json"))) {
            //TODO1: isntead of this, attach metadata to script and decide not to evaluate it
            try(application_ldjson_script_node(node, scripts));
        } else if (src.len) {
            Str* url = &(Str){0};
            try( str_append_z(url, &src));
            //TODO1: manage error
            arlfn(Str, append)(urls, url);
        } else { /* a local script */
            for(lxb_dom_node_t* it = node->first_child; it ; it = it->next) {
                e = _fetch_tag_script_from_text_(it, scripts);
               if (e || it == node->last_child) break;
               else try(
                   msg__(cmd_out,  svl("script elem with more than one child??]n")));
               //Q? can script elem have mode that one (text) child?
            }
        }

        if (e) try(msg__(cmd_out, e));
    }
    return Ok;
}


static Err
get_failed_indexes(ArlOf(CurlPtr) easies[_1_], ArlOf(CurlMultiSgPtr) failed[_1_], ArlOf(size_t) indexes[_1_]) {
    CurlPtr* first_easy = arlfn(CurlPtr,begin)(easies);
    foreach__(CurlMultiSgPtr, failed, f) {
        foreach__(CurlPtr, easies, easy) {
            if ((*f)->easy_handle == *easy) {
                size_t ix;
                try(size_t_from(&ix, easy - first_easy));
                if(!arlfn(size_t, append)(indexes, &ix)) return "error: arl append failure";
                break;
            }
        }
    }
    return Ok;
}

static Err
clear_scripts_that_failed_to_download(
    ArlOf(CurlMultiSgPtr)* failed,
    ArlOf(CurlPtr)*        easies,
    HtmlDoc                htmldoc[_1_],
    CmdOut                 cmd_out[_1_]
) {
    const size_t n = len__(failed);
    if (!n) return Ok;

    msg__(cmd_out, err_fmt("warn: %d script%s could not be downloaded\n", n, (n>1?"s":"")));
    ArlOf(size_t)* indexes = &(ArlOf(size_t)){0};
    Err e = get_failed_indexes(easies, failed, indexes);
    if (!e) {
        foreach__(size_t, indexes, ix) {
            Str* script; /* url_client_multi_add_handles pushed the empty buffers for all scripts
             * so I can assume indexes will match.  **/
            e = htmldoc_script_at(htmldoc, *ix, &script);
            if (e) break;
            str_reset(script);
        }
    }
    arlfn(size_t, clean)(indexes);
    return e;
}


Err
htmldoc_fetch_scripts(HtmlDoc htmldoc[_1_], UrlClient url_client[_1_], CurlPtr easy, CmdOut cmd_out[_1_]) {
    Err e = Ok;
    //TODO!: evaluate scripts in order

    lxb_html_document_t*  doc          = htmldoc_dom(htmldoc).ptr;
    lxb_dom_collection_t* head_scripts = NULL;
    lxb_dom_collection_t* body_scripts = NULL;

    if (len__(htmldoc_head_scripts(htmldoc)) + len__(htmldoc_body_scripts(htmldoc)))
        return "error: htmldoc must have no scripts before fetching them";

    ArlOf(Str)*            head_urls = &(ArlOf(Str)){0};
    ArlOf(Str)*            body_urls = &(ArlOf(Str)){0};
    ArlOf(CurlPtr)*        easies    = &(ArlOf(CurlPtr)){0};
    ArlOf(CurlUrlPtr)*     curlus    = &(ArlOf(CurlUrlPtr)){0};
    CURLM*                 multi     = url_client_multi(url_client);
    CURLU*                 curlu     = url_cu(htmldoc_url(htmldoc));
    ArlOf(CurlMultiSgPtr)* failed    = &(ArlOf(CurlMultiSgPtr)){0};

    try(_get_scripts_collection_(doc, lxb_dom_interface_element(doc->head), &head_scripts));
    tryjmp(e, Clean, _get_scripts_collection_(doc, lxb_dom_interface_element(doc->body), &body_scripts));
    if (lxb_dom_collection_length(head_scripts) + lxb_dom_collection_length(body_scripts) == 0)
        goto Clean;
    tryjmp(e, Clean, _split_remote_local_(head_scripts, htmldoc_head_scripts(htmldoc), head_urls, cmd_out));
    tryjmp(e, Clean, _split_remote_local_(body_scripts, htmldoc_body_scripts(htmldoc), body_urls, cmd_out));

    if (len__(head_urls) + len__(body_urls) == 0) {
        if (len__(htmldoc_head_scripts(htmldoc)) + len__(htmldoc_body_scripts(htmldoc)))
            try(msg__(cmd_out, svl("no remote scripts, all local.\n")));
        else
            try(msg__(cmd_out, svl("no remote nor local scripts.\n")));
        goto Clean;
    }

    e = url_client_multi_add_handles(url_client, curlu, head_urls, htmldoc_head_scripts(htmldoc), easies, curlus, cmd_out);
    if (e) {
        try(msg__(cmd_out, svl("could not add head handles: ")));
        try(msg_ln__(cmd_out, e));
    }
    e = url_client_multi_add_handles(url_client, curlu, body_urls, htmldoc_body_scripts(htmldoc), easies, curlus, cmd_out);
    if (e) {
        try(msg__(cmd_out, svl("could not add head handles: ")));
        try(msg__(cmd_out, e));
    }

    tryjmp(e,Clean, w_curl_multi_perform_poll(multi, failed));
    tryjmp(e,CleanMulti, clear_scripts_that_failed_to_download(failed, easies, htmldoc, cmd_out));
    if (!e) {
        try(msg_ln__(cmd_out, err_fmt("%d scripts downloaded.", len__(easies)-len__(failed))));
        if (len__(failed))
            try(msg_ln__(cmd_out, err_fmt(" %d failed to download.", len__(easies)-len__(failed), len__(failed))));
    }
    tryjmp(e,CleanMulti, for_htmldoc_size_download_append(easies, cmd_out, easy, htmldoc_curlinfo_sz_download(htmldoc)));

CleanMulti:
    w_curl_multi_remove_handles(multi, easies, cmd_out);
Clean:
    arlfn(CurlPtr,clean)(easies);
    arlfn(CurlMultiSgPtr,clean)(failed);
    arlfn(CurlUrlPtr,clean)(curlus);
    arlfn(Str,clean)(head_urls);
    arlfn(Str,clean)(body_urls);
    lxb_dom_collection_destroy(body_scripts, true);
    lxb_dom_collection_destroy(head_scripts, true);
    return e;
}


Err curl_lexbor_fetch_document(
    UrlClient         url_client[_1_],
    HtmlDoc           htmldoc[_1_],
    bool              fetch_scripts,
    CmdOut            out[_1_],
    FetchHistoryEntry histentry[_1_],
    CurlPtr           easy
);
Err curl_lexbor_fetch_document(
    UrlClient         url_client[_1_],
    HtmlDoc           htmldoc[_1_],
    bool              fetch_scripts,
    CmdOut            cmd_out[_1_],
    FetchHistoryEntry histentry[_1_],
    CurlPtr           easy
) {
    try( set_post_fields(htmldoc_request(htmldoc), easy));
    try( url_client_set_basic_options_to_handle(url_client, easy));
    try( url_client_set_write_fn_and_data_for_htmldoc(easy, htmldoc));
    try( _lexbor_parse_chunk_begin_(htmldoc));
    try(w_curl_set_method_from_http_method(easy, htmldoc_method(htmldoc)));
    try(w_curl_set_url(easy, htmldoc_url(htmldoc)));

    try( fetch_history_entry_init(histentry));
    Err err = url_client_perform_with_cancel(url_client, easy, htmldoc_request(htmldoc));
    str_reset(url_client_postdata(url_client));
    try(err);
    try(fetch_history_entry_update_curl(histentry, easy, cmd_out));

    if (histentry->size_download_t < 0)
        try(msg__(cmd_out, svl("CURLINFO_SIZE_DOWNLOAD_T is negative")));
    else try(size_t_from(htmldoc_curlinfo_sz_download(htmldoc), histentry->size_download_t));;

    try( _lexbor_parse_chunk_end_(htmldoc));
    try( _set_htmldoc_url_with_effective_url_(easy, htmldoc));
    try( htmldoc_convert_sourcebuf_to_utf8(htmldoc));
    if (fetch_scripts)
        try(htmldoc_fetch_scripts(htmldoc, url_client, easy, cmd_out));
    return textbuf_append_line_indexes(htmldoc_sourcebuf(htmldoc));
}
