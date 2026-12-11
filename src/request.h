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

#ifndef REQUEST_AHRE_H__
#define REQUEST_AHRE_H__

#include "url.h"
#include "sys.h"

typedef struct {
    HttpMethod method;
    CurlPtr    curl_handle;
    Url*       urlview;
    Url        url;
    Str        urlstr;
    Str        cache_path;
    size_t     cache_path_off;
    ArlOf(Str) keys;
    ArlOf(Str) values;
    Str        fields; /* used for post fields and quey */
    unsigned   flags;
#define REQUEST_LOCAL         0x1
#define REQUEST_HTTPS         0x2
#define REQUEST_CACHE         0x4
#define REQUEST_CACHE_MISS    0x8
} Request;

bool request_is_local(const Request r[_1_]);
void request_set_local(Request r[_1_], bool value);
bool request_is_https(const Request r[_1_]);
void request_set_https(Request r[_1_], bool value);
bool request_is_cache_req(const Request r[_1_]);
void request_set_cache_req(Request r[_1_], bool value);
bool request_is_cache_miss(const Request r[_1_]);
void request_set_cache_miss(Request r[_1_], bool value);

static inline HttpMethod request_method(Request r[_1_]) { return r->method; }
static inline Str* request_urlstr(Request r[_1_]) { return &r->urlstr; }
static inline Str* request_cache_url(Request r[_1_]) { return &r->cache_path; }
static inline Url* request_url(Request r[_1_]) { return &r->url; }
static inline Str* request_fields(Request r[_1_]) { return &r->fields; }
static inline ArlOf(Str)* request_query_keys(Request r[_1_]) { return &r->keys; }
static inline ArlOf(Str)* request_query_values(Request r[_1_]) { return &r->values; }
static inline CurlPtr* request_curl_handle(Request r[_1_]) { return &r->curl_handle; }
static inline void request_clean(Request r[_1_]) {
    str_clean(request_urlstr(r));
    str_clean(request_cache_url(r));
    str_clean(request_fields(r));
    arlfn(Str,clean)(request_query_keys(r));
    arlfn(Str,clean)(request_query_values(r));
    url_cleanup(request_url(r));
    curl_ptr_clean(request_curl_handle(r));
}

StrView request_actual_url_strview(Request r[_1_]);
StrView request_cache_path(Request r[_1_]);
#define Hotl_Arl_T Request
#define Hotl_Arl_T_Clean request_clean
#include <hotl/arl.h>

Err request_to_file(Request r[_1_], UrlClient url_client[_1_], FILE* fp);
Err request_query_append_key_value(Request r[_1_], const char*k, size_t klen, const char* v, size_t vlen);

/* ctors */
Err request_from_cli_params(Request r[_1_], HttpMethod method, StrView urlstr, StrView fields);
Err request_from_form_node (Request r[_1_], DomNode form, Url* urlview, LipOf(DomNodePtr,bool) checkbokes[1]);
Err request_from_userln(Request r[_1_], UserLine userln[_1_], HttpMethod method, bool cache_req, CmdOut cout[_1_]);
Err request_init_get(Request r[_1_], StrView urlstr, Url* urlview, bool cache_req);
Err request_init_post(Request r[_1_], StrView urlstr, Url* urlview, StrView params, bool cache_req);
/* ctors **/

Err request_to_handle(
    Request     r[_1_],
    UrlClient   url_client[_1_],
    const char* path,
    FilePtr     fpp[_1_],
    Str         actual_path[_1_],
    CurlPtr     out[_1_]
);
Err url_client_perform_with_cancel(UrlClient uc[_1_], CurlPtr easy, Request req[_1_]);
Err set_post_fields(Request r[_1_], CurlPtr curl);
Err request_show(Request r[1], CmdOut out[1]);
bool request_is_local_dir(const Request r[1]);
Str* request_actual_urlstr(Request r[_1_]);
#endif
