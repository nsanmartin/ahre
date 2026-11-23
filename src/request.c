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

#include "request.h"
#include "session.h"
#include "generic.h"

#include <unistd.h>
#include <limits.h>
#include <stdlib.h>
#include <stdio.h>
#include <errno.h>


#define FILE_SCHEMA "file://"
#define HTTP_SCHEMA "http://"
#define HTTPS_SCHEMA "https://"


static Err _url_from_post_request_(Request r[_1_]);
static Err request_fill_cache_path(Request r[_1_]);
Err url_from_get_request(Request r[_1_]) ;


static Err
request_curl_init(Request r[_1_]) {
    try(w_curl_easy_init(request_curl_handle(r)));
    switch (r->method) {
        case http_post: return _url_from_post_request_(r);
        case http_get : return url_from_get_request(r);
        default: return err_internal("could not initialize htmldoc, unsupported http method");
    }
}



static Err _request_append_select_(DomNode node, Request r[_1_]) {
    StrView key = dom_node_attr_value(node, svl("name"));
    if (!key.len) return Ok;

    DomNode selected = (DomNode){0};
    DomNode it = dom_node_first_child(node);
    while (!isnull(it)) {
        if (dom_node_has_tag_option(it) && dom_node_has_attr(it, svl("selected")))
            selected = it;

        it = dom_node_next(it);
    }

    if (!isnull(selected)) {
        StrView value = dom_node_attr_value(selected, svl("value"));
        if (value.len) {
            try(request_query_append_key_value(r, key.items, key.len, value.items, value.len));
        }
    }
    return Ok;
}

static Err
_request_append_lexbor_name_value_attrs_if_both_(DomNode node, Request r[_1_]) {
    StrView value = dom_node_attr_value(node, svl("value"));
    if (!value.len || !value.items) return Ok;

    StrView name = dom_node_attr_value(node, svl("name"));
    if (!name.len || !name.items) return Ok;

    if (str_eq_case(svl("password"), name)) {
        if (request_method(r) != http_post) return "warn: only use post method to send a pasword";
        if (!request_is_https(r)) return "warn: passwords allowed only under https";
    }

    return request_query_append_key_value(
        r, (char*)name.items, name.len, (char*)value.items, value.len
    );
}


static Err
request_append_lexbor_checkbox_value_attr(Request r[1], DomNode node) {

    StrView name = dom_node_attr_value(node, svl("name"));
    if (!name.len || !name.items) return Ok;

    StrView value = dom_node_attr_value(node, svl("value"));
    if (!value.len || !value.items) value = svl("on");

    return request_query_append_key_value(r, (char*)name.items, name.len, (char*)value.items, value.len);
}




/* external linkage */


Err request_from_userln(Request r[_1_], UserLine userln[_1_], HttpMethod method, bool cache_req, CmdOut cout[_1_]) {
    user_line_skip_space(userln);
    StrView url;
    StrView params = (StrView){0};
    if (method == http_get) {
        try (user_line_pop_last_nonspace(userln, &url, cout)); // return err_fmt("expecting a url to get, not '%s'\n", user_line_remaining(userln));
        try(user_line_chop_and_skip_space(userln));
        return request_init_get(r, url, NULL, cache_req);
    } else if (method == http_post) {
        if (!user_line_pop_nonspace(userln, &url)) return "expecting a url to post";
        try(user_line_chop_and_skip_space(userln));
        try (user_line_pop_last_nonspace(userln, &params, cout));
        return request_init_post(r, url, NULL, params, cache_req);
    }
    fail_e("http method not supported");

}



Err request_to_file(Request r[_1_], UrlClient url_client[_1_], FILE* fp) {
    if (!fp) return "error: expectinf FILE* received NULL";
    Err     e  = Ok;
    CurlPtr curl;
    try(w_curl_easy_init(&curl));

    tryjmp(e,Clean, url_client_set_basic_options_to_handle(url_client, curl));
    tryjmp(e,Clean, w_curl_set_method_from_http_method(curl, request_method(r)));
    tryjmp(e,Clean, w_curl_set_url(curl, request_url(r)));

    if (
       curl_easy_setopt(curl, CURLOPT_HEADERDATA, NULL)
    || curl_easy_setopt(curl, CURLOPT_HEADERFUNCTION, skip_header_callback)
    || curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, fwrite)
    || curl_easy_setopt(curl, CURLOPT_WRITEDATA, fp)
    ) {e="error configuring curl write fn/data"; goto Clean;}
    str_reset(url_client_postdata(url_client));

    tryjmp(e,Clean, url_client_perform_with_cancel(url_client, curl, r));
Clean:
    curl_ptr_clean(&curl);
    return e;
}

Err
request_to_handle(
    Request     r[_1_],
    UrlClient   url_client[_1_],
    const char* path,
    FilePtr     fpp[_1_],
    Str         actual_path[_1_],
    CurlPtr     out[_1_]
) {
    *out = curl_easy_init();
    if (!out) return err_internal("curl_easy_init failure");
    try(url_client_set_basic_options_to_handle(url_client, *out));
    try(w_curl_set_method_from_http_method(*out, request_method(r)));
    try( w_curl_set_url(*out, request_url(r)));

    try(fopen_or_append_fopen(path, *request_url(r), &fpp->ptr, actual_path));
    try(w_curl_set_write_fn_and_data_for_download(*out, fpp->ptr));
    try( set_post_fields(r, *out));
    return Ok;
}


static Err
request_from_form_node__rec_(Request r[_1_], DomNode node, LipOf(DomNodePtr,bool) checkboxes[1]) {
    if (isnull(node)) return Ok;
    if (dom_node_has_tag_form(node)) { /* ignoring form nested inside another form */ //TODO: notify user?
       return Ok;
    }

    if (dom_node_has_tag_input(node)) {

        StrView type = dom_node_attr_value(node, svl("type"));
        if (str_eq_case(svl("submit"), type)) goto Continue_;
        if (str_eq_case(svl("radio"), type) && !dom_node_has_attr(node, svl("checked")))
            goto Continue_;
        if (str_eq_case(svl("checkbox"), type)) {
            bool* checked = lipfn(DomNodePtr,bool,get)(checkboxes, &node.ptr);
            if (!checked) fail_e("could not find input checkbox node in internal set");
            if (*checked) request_append_lexbor_checkbox_value_attr(r, node);
            goto Continue_;
        }
        return _request_append_lexbor_name_value_attrs_if_both_(node,r);
    } else if (dom_node_has_tag_select(node)) {
        return _request_append_select_(node, r);
    }

Continue_: ; // TCC requires this
    /* recursive case */
    DomNode it = dom_node_first_child(node);
    while (!isnull(it)) {
        try( request_from_form_node__rec_(r, it, checkboxes));

        it = dom_node_next(it);
    }
    return Ok;
}

Err request_from_form_node (Request r[_1_], DomNode form, Url* urlview, LipOf(DomNodePtr,bool) checkboxes[1]) {
    *r = (Request){.urlview=urlview};
    if (urlview) {
        bool is_https;
        try(url_is_https(*r->urlview, &is_https));
        request_set_https(r, is_https);
    }

    StrView action = dom_node_attr_value(form, svl("action"));
    StrView method = dom_node_attr_value(form, svl("method"));

    if (action.items && action.len) 
        try(str_append(request_urlstr(r), &action)); //TODO0: use actual url here?



    if (str_eq_case(svl("dialog"), method)) return "dialog method not supported yet on forms";
    else if (!method.len || str_eq_case(svl("get"), method))
        r->method = http_get;
    else if (str_eq_case(svl("post"), method))
        r->method = http_post;
    else return err_fmt("unsupported method '%s' in form", method.items);

    DomNode it = dom_node_first_child(form);
    while (!isnull(it)) {
        try( request_from_form_node__rec_(r, it, checkboxes));

        it = dom_node_next(it);
    }

    return request_curl_init(r);
}


static Err
_url_from_post_request_(Request r[_1_]) {
    try(url_init(request_url(r), r->urlview));

    Err err        = Ok;
    CURLU* cu      = url_cu(&r->url);
    StrView urlstr = sv(request_urlstr(r)); /* POST does not admit cached url */

    if (urlstr.len) {
        CURLUcode curl_code = curl_url_set(cu, CURLUPART_URL, urlstr.items, CURLU_DEFAULT_SCHEME);
        if (curl_code != CURLUE_OK) {
            err = err_fmt("warn: curl_url_set failed: %s\n", curl_url_strerror(curl_code));
            goto Clean_Url;
        }
    }
    
    return Ok;
Clean_Url:
    url_cleanup(request_url(r));
    return err;
}


static Err
_url_fill_postfields_(Request r[_1_], CurlPtr curl, const char* fields[_1_], size_t len[_1_]) {
    ArlOf(Str)* ks = request_query_keys(r);
    ArlOf(Str)* vs = request_query_values(r);

    if ((len__(ks) || len__(vs)) && len__(request_fields(r)))
        return "error: request must have either postfiels or keys and values, not both";

    if (len__(request_fields(r))) {
        *fields = items__(request_fields(r));
        *len        = len__(request_fields(r));
        return Ok;
    }

    if (len__(ks) != len__(vs))
        return "error: key/value lists must have the same len";
    if (!len__(ks))
        return "submit request must have post fields";

    Str* kit = arlfn(Str,begin)(ks);
    Str* vit = arlfn(Str,begin)(vs);
    Err e = Ok;
    char* escaped = NULL;
    for ( ; kit != arlfn(Str,end)(ks) && vit != arlfn(Str,end)(vs) ; ++kit, ++vit) {

        int itlen;
        try(int_from(&itlen,len__(vit)));
        escaped = curl_easy_escape(curl, items__(vit), itlen);
        if (!escaped) return "error: curl_escape failure";
        tryjmp( e, Failure_Free_Escaped,
            str_append(request_fields(r), svl("&")));
        tryjmp(e, Failure_Free_Escaped,
            str_append(request_fields(r), kit));
        tryjmp(e, Failure_Free_Escaped,
            str_append(request_fields(r), svl("=")));
        tryjmp(e, Failure_Free_Escaped,
            str_append(request_fields(r), escaped));
        curl_free(escaped);
    }

    try(str_append(request_fields(r), svl("\0")));
    *fields = items__(request_fields(r)) + 1; /* ignore the first '&'! */
    *len        = len__(request_fields(r)) - 2; /* ignore first '&' and '\0' ! */
    return Ok;
Failure_Free_Escaped:
    curl_free(escaped);
    return e;
}


static Err
resolve_request_url_if_local(Request r[_1_]) {
    /* Str* url = request_urlstr(r); */
    StrView url = request_actual_url_strview(r);
    if (!url.len) return Ok;
    if (str_startswith(sv(url), svl(HTTP_SCHEMA))) return Ok;
    if (str_startswith(sv(url), svl(HTTPS_SCHEMA))) return Ok;
    if (str_startswith(sv(url), svl(FILE_SCHEMA))) {
        request_set_local(r, true);
        return Ok;
    }
    bool file_exists;
    Err  e        = Ok;
    Str  resolved = (Str){0};
    tryjmp(e,Clean, str_append(&resolved, svl(FILE_SCHEMA)));
    tryjmp(e,Clean, resolve_path(url.items, &file_exists, &resolved));
    if (file_exists) {
        str_swap(request_actual_urlstr(r), &resolved);
        str_clean(&resolved);
        resolved = (Str){0};
        request_set_local(r, true);
        return Ok;
    }
Clean:
    str_clean(&resolved);
    return e;
}


Err url_from_get_request(Request r[_1_]) {
    Url u              = (Url){0};
    Err e              = Ok;
    Str file           = (Str){0};
    StrView actual_url = request_actual_url_strview(r);

    try(url_init(&u, r->urlview));

    if (actual_url.len && !str_eq_case(svl("/"), actual_url)) {
        tryjmp(e,Fail, resolve_request_url_if_local(r));
        tryjmp(e,Fail, url_set_url_or_fragment(&u, request_actual_url_strview(r).items));
    }


    ArlOf(Str)* ks = request_query_keys(r);
    ArlOf(Str)* vs = request_query_values(r);
    if (len__(ks) != len__(vs)) {
        e = "error: key/value lists must have the same len";
        goto Fail;
    }

    Str* kit = arlfn(Str,begin)(ks);
    Str* vit = arlfn(Str,begin)(vs);
    for ( ; kit != arlfn(Str,end)(ks) && vit != arlfn(Str,end)(vs) ; ++kit, ++vit) {
        str_reset(request_fields(r));
        tryjmp(e, Fail, str_append(request_fields(r), kit));
        tryjmp(e, Fail, str_append(request_fields(r), svl("=")));
        tryjmp(e, Fail, str_append(request_fields(r), vit));
        tryjmp(e, Fail, str_append(request_fields(r), svl("\0")));
        CURLUcode curl_code = curl_url_set(
            url_cu(&u),
            CURLUPART_QUERY,
            items__(request_fields(r)),
            CURLU_APPENDQUERY | CURLU_URLENCODE
        );
        if (curl_code != CURLUE_OK) {
            e = err_fmt("warn: curl_url_set failed: %s\n", curl_url_strerror(curl_code));
            goto Fail;
        }
    }
    str_reset(request_fields(r));
    str_clean(&file);
    r->url = u;

    return e;
Fail:
    str_clean(&file);
    url_cleanup(&u);
    return e;
}


static Err
request_fill_cache_path(Request r[_1_]) {
    try( str_append(    request_cache_url(r), svl(FILE_SCHEMA)));
    try( str_append_cwd(request_cache_url(r)));

    if (!str_match_last(request_cache_url(r), '/'))
        try( str_append(request_cache_url(r), svl("/")));


    r->cache_path_off = len__(request_cache_url(r));
    try( urlstr_to_cache_path_append(sv(request_urlstr(r)), request_cache_url(r)));

    bool is_reg_or_lnk;
    try( path_is_reg_or_lnk(items__(request_cache_url(r)) + lit_len__(FILE_SCHEMA), &is_reg_or_lnk));
    request_set_cache_miss(r, !is_reg_or_lnk);
    return Ok;
}

static Err
request_init(
    Request r[_1_], HttpMethod method, StrView urlstr, Url* urlview, bool cache_req, StrView params
) {
    if (params.len && method != http_post) return "only POST method allow params";

    *r = (Request) { .method=method, .urlview=urlview };
    request_set_cache_req(r, cache_req);

    if (urlstr.len) try(str_append(request_urlstr(r), urlstr));
    if (str_startswith(sv(r->urlstr), svl("http://"))) request_set_https(r, false);
    else if (str_startswith(sv(r->urlstr), svl("https://"))) request_set_https(r, true);
    else if (r->urlview) {
        bool is_https;
        try(url_is_https(*r->urlview, &is_https));
        request_set_https(r, is_https);
    } else request_set_https(r, true); //curl's default is https

    if (cache_req && len__(request_urlstr(r)))
        try( request_fill_cache_path(r));

    if (r->method == http_post && params.len) try(str_append(&r->fields, params));

    return request_curl_init(r);
}


Err
request_init_get(Request r[_1_], StrView urlstr, Url* urlview, bool cache_req) {
    return request_init(r, http_get, urlstr, urlview, cache_req, svl(""));
}

Err
request_init_post(Request r[_1_], StrView urlstr, Url* urlview, StrView params, bool cache_req) {
    return request_init(r, http_post, urlstr, urlview, cache_req, params);
}

Err
request_from_cli_params(Request r[_1_], HttpMethod method, StrView urlstr, StrView fields) {
    *r = (Request) { .method=method, };
    try(str_append(request_urlstr(r), urlstr));
    try(str_append(request_fields(r), fields));
    if (str_startswith(sv(r->urlstr), svl("https://"))) request_set_https(r, true);
    return request_curl_init(r);
}


Err
request_query_append_key_value(Request r[_1_], const char*k, size_t klen, const char* v, size_t vlen) {
    Str* key   = NULL;
    Str* value = NULL;
    try(arl_append_zero(Str,request_query_keys(r),key));
    try(arl_append_zero(Str,request_query_values(r),value));
    try(str_append(key, sv(k, klen)));
    try(str_append(value, sv(v, vlen)));
    return Ok;
}


Err
set_post_fields(Request r[_1_], CurlPtr curl) {
    if (r->method != http_post) return Ok;
    const char* fields;
    size_t      len;
    try (_url_fill_postfields_(r, curl, &fields, &len));

    if (!len) return err_internal("unexpected empty fields");

    CURLcode code;
    code = curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE, len);
    if (CURLE_OK != code) return err_internal("curl fields size set failure");

    code = curl_easy_setopt(curl, CURLOPT_POSTFIELDS, fields);
    if (CURLE_OK != code) return err_internal("curl fields set failure");
    return Ok;
}


bool
request_is_local(const Request r[_1_]) { return r->flags & REQUEST_LOCAL; }

void
request_set_local(Request r[_1_], bool value) { set_flag(&r->flags, REQUEST_LOCAL, value); }

bool
request_is_https(const Request r[_1_]) { return r->flags & REQUEST_HTTPS; }

void
request_set_https(Request r[_1_], bool value) { set_flag(&r->flags, REQUEST_HTTPS, value); }

bool
request_is_cache_req(const Request r[_1_]) { return r->flags & REQUEST_CACHE; }

void
request_set_cache_req(Request r[_1_], bool value) { set_flag(&r->flags, REQUEST_CACHE, value); }

bool
request_is_cache_miss(const Request r[_1_]) { return r->flags & REQUEST_CACHE_MISS; }

void
request_set_cache_miss(Request r[_1_], bool value) { set_flag(&r->flags, REQUEST_CACHE_MISS, value); }


Err request_show(Request r[1], CmdOut out[1]) {
#define REQ_SHOW_MET    "method: "
#define REQ_SHOW_URLSTR "urlstr: "
#define REQ_SHOW_FIELDS "fields: "
#define REQ_SHOW_K_V    "ks/vs : "
#define REQ_SHOW_NULL   "(null)"
    switch (r->method) {
        case http_get: try(msg_ln__(out, svl(REQ_SHOW_MET "GET"))); break;
        case http_post: try(msg_ln__(out, svl(REQ_SHOW_MET "POST"))); break;
        default: fail_e("invalid method in request");
    }

    try(msg__(out, REQ_SHOW_URLSTR));
    if (len__(request_urlstr(r))) try(msg_ln__(out, request_urlstr(r)));
    else try(msg_ln__(out, REQ_SHOW_NULL));
   
    try(msg__(out, REQ_SHOW_FIELDS));
    if (len__(request_fields(r))) try(msg_ln__(out, request_fields(r)));
    else try(msg_ln__(out, REQ_SHOW_NULL));

    try(msg__(out, REQ_SHOW_K_V));
    ArlOf(Str)* keys   = request_query_keys(r);
    ArlOf(Str)* values = request_query_values(r);
    if (len__(keys) != len__(values)) fail_e("request with different  keys/values lengths");
    if (len__(keys)) {
        Str* k = arlfn(Str,begin)(keys);
        Str* v = arlfn(Str,begin)(values);
        for (;k < arlfn(Str,end)(keys) && v < arlfn(Str,end)(values); ++k, ++v) {
            try(msg__(out, "\n    \""));
            if (len__(k)) try(msg__(out, k));
            else try(msg__(out, REQ_SHOW_NULL));
            try(msg__(out, "\"=\""));
            if (str_eq_case(k, svl("password"))) try(msg__(out, len__(v) ? svl("********") : svl("________")));
            else {
                if (len__(v)) try(msg__(out, v));
                else try(msg__(out, REQ_SHOW_NULL));
            }
            try(msg__(out, "\""));
        }
        try(msg__(out, "\n"));
    } else try(msg_ln__(out, REQ_SHOW_NULL));

    return Ok;
}

bool request_is_local_dir(const Request req[1]) {
    StrView urlstr = sv(request_actual_urlstr((Request*)req));
    StrView fileschema = sv("file://");
    return request_is_local(req) && str_startswith(urlstr, fileschema) && path_is_dir(urlstr.items + fileschema.len);
}


StrView
request_actual_url_strview(Request r[_1_]) {
    return (!request_is_cache_req(r) || request_is_cache_miss(r))
        ? sv(request_urlstr(r))
        : sv(request_cache_url(r));
}

Str*
request_actual_urlstr(Request r[_1_]) {
    return (!request_is_cache_req(r) || request_is_cache_miss(r))
        ? request_urlstr(r)
        : request_cache_url(r);
}

StrView
request_cache_path(Request r[_1_]) {
    const size_t off = r->cache_path_off;
    if (off >= len__(request_cache_url(r)))
        return (StrView){0};
    return (StrView){
        .items=items__(request_cache_url(r)) + off,
        .len=len__(request_cache_url(r)) - off
    };
}
