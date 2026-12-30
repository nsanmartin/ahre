bin_PROGRAMS = ahre

AM_CPPFLAGS = \
	-include $(top_builddir)/ahre-config.h \
	-I$(top_srcdir) \
	-I$(top_srcdir)/src \
	-I$(top_srcdir)/utests

AM_LDFLAGS = \
	$(AHRE_LDFLAGS) \
	$(SANITIZE_FLAGS)

AM_CFLAGS = \
	-O2 \
	-Wall \
	-Werror \
	$(AHRE_CFLAGS) \
	$(CURL_CFLAGS) \
	$(LEXBOR_CFLAGS) \
	$(SANITIZE_FLAGS)

AHRE_LIBS = \
	$(CURL_LIBS) \
	$(LEXBOR_LIBS)

if HAVE_QUICKJS_NG
AM_CFLAGS += $(QUICKJS_NG_CFLAGS)
AHRE_LIBS += $(QUICKJS_NG_LIBS)
endif

AHRE_LIBS += $(MATH_LIBS)

AHRE_COMMON_SOURCES = \
	src/bookmark.c \
	src/cmd.c \
	src/cmd-out.c \
	src/cmd-params.c \
	src/config.c \
	src/dom.c \
	src/draw.c \
	src/error.c \
	src/fetch-history.c \
	src/get-options.c \
	src/htmldoc.c \
	src/js-engine.c \
	src/mem.c \
	src/range-parse.c \
	src/readpass.c \
	src/re.c \
	src/reditline.c \
	src/request.c \
	src/session.c \
	src/session-conf.c \
	src/str.c \
	src/sys.c \
	src/tab-node.c \
	src/tabs.c \
	src/textbuf.c \
	src/url.c \
	src/url-client.c \
	src/user-input.c \
	src/user-interface.c \
	src/user-out.c \
	src/utils.c \
	src/wrapper-curl.c \
	src/wrapper-lexbor.c \
	src/wrapper-lexbor-curl.c

ahre_SOURCES = ahre.c $(AHRE_COMMON_SOURCES)
ahre_LDADD   = $(AHRE_LIBS)

check_PROGRAMS = \
	test_buf \
	test_cmd-params \
	test_ed_write \
	test_error \
	test_htmldoc \
	test_iconv \
	test_range \
	test_reditline \
	test_str \
	test_tab-node \
	test_tabs \
	test_url \
	test_user-input \
	test_utils

LDADD = $(AHRE_LIBS)

test_buf_SOURCES        = utests/test_buf.c
test_buf_LDADD          = \
	src/str.$(OBJEXT) src/sys.$(OBJEXT) src/cmd-out.$(OBJEXT) \
	$(AHRE_LIBS)

test_cmd_params_SOURCES = utests/test_cmd-params.c
test_cmd_params_LDADD   = \
	src/cmd-params.$(OBJEXT) src/str.$(OBJEXT) src/error.$(OBJEXT) \
	src/sys.$(OBJEXT) src/utils.$(OBJEXT) \
	$(AHRE_LIBS)

test_ed_write_SOURCES   = utests/test_ed_write.c
test_ed_write_LDADD     = \
	src/error.$(OBJEXT) src/str.$(OBJEXT) src/range-parse.$(OBJEXT) \
	src/utils.$(OBJEXT) src/config.$(OBJEXT) src/re.$(OBJEXT) \
	src/url-client.$(OBJEXT) src/draw.$(OBJEXT) \
	src/wrapper-lexbor-curl.$(OBJEXT) src/wrapper-lexbor.$(OBJEXT) \
	src/session.$(OBJEXT) src/htmldoc.$(OBJEXT) src/request.$(OBJEXT) \
	src/tab-node.$(OBJEXT) src/readpass.$(OBJEXT) src/reditline.$(OBJEXT) \
	src/user-interface.$(OBJEXT) src/user-out.$(OBJEXT) \
	src/user-input.$(OBJEXT) src/cmd-out.$(OBJEXT) \
	src/tabs.$(OBJEXT) src/bookmark.$(OBJEXT) src/js-engine.$(OBJEXT) \
	src/wrapper-curl.$(OBJEXT) src/fetch-history.$(OBJEXT) \
	src/session-conf.$(OBJEXT) src/url.$(OBJEXT) src/dom.$(OBJEXT) \
	src/cmd-params.$(OBJEXT) \
	$(AHRE_LIBS)

test_error_SOURCES      = utests/test_error.c
test_error_LDADD        = \
	src/utils.$(OBJEXT) src/str.$(OBJEXT) src/sys.$(OBJEXT) \
	$(AHRE_LIBS)

test_htmldoc_SOURCES    = utests/test_htmldoc.c
test_htmldoc_LDADD      = \
	src/str.$(OBJEXT) src/error.$(OBJEXT) src/sys.$(OBJEXT) \
	src/utils.$(OBJEXT) src/request.$(OBJEXT) src/session.$(OBJEXT) \
	src/textbuf.$(OBJEXT) src/url-client.$(OBJEXT) src/cmd-out.$(OBJEXT) \
	src/dom.$(OBJEXT) src/js-engine.$(OBJEXT) src/re.$(OBJEXT) \
	src/reditline.$(OBJEXT) src/tab-node.$(OBJEXT) src/tabs.$(OBJEXT) \
	src/url.$(OBJEXT) src/user-input.$(OBJEXT) src/wrapper-curl.$(OBJEXT) \
	src/wrapper-lexbor-curl.$(OBJEXT) src/fetch-history.$(OBJEXT) \
	src/wrapper-lexbor.$(OBJEXT) src/range-parse.$(OBJEXT) \
	src/cmd-params.$(OBJEXT) src/session-conf.$(OBJEXT) \
	src/config.$(OBJEXT) \
	$(AHRE_LIBS)

test_iconv_SOURCES      = utests/test_iconv.c
test_iconv_LDADD        = \
	src/error.$(OBJEXT) src/utils.$(OBJEXT) src/sys.$(OBJEXT) \
	$(AHRE_LIBS)

test_range_SOURCES      = utests/test_range.c
test_range_LDADD        = \
	src/session.$(OBJEXT) src/textbuf.$(OBJEXT) src/url-client.$(OBJEXT) \
	src/htmldoc.$(OBJEXT) src/str.$(OBJEXT) src/draw.$(OBJEXT) \
	src/wrapper-lexbor.$(OBJEXT) src/wrapper-lexbor-curl.$(OBJEXT) \
	src/error.$(OBJEXT) src/utils.$(OBJEXT) src/tab-node.$(OBJEXT) \
	src/request.$(OBJEXT) src/readpass.$(OBJEXT) src/reditline.$(OBJEXT) \
	src/user-interface.$(OBJEXT) src/fetch-history.$(OBJEXT) \
	src/user-input.$(OBJEXT) src/user-out.$(OBJEXT) \
	src/cmd-out.$(OBJEXT) src/tabs.$(OBJEXT) src/bookmark.$(OBJEXT) \
	src/cmd.$(OBJEXT) src/url.$(OBJEXT) src/js-engine.$(OBJEXT) \
	src/wrapper-curl.$(OBJEXT) src/sys.$(OBJEXT) src/config.$(OBJEXT) \
	src/session-conf.$(OBJEXT) src/dom.$(OBJEXT) \
	src/cmd-params.$(OBJEXT) \
	$(AHRE_LIBS)

test_reditline_SOURCES  = utests/test_reditline.c
test_reditline_LDADD    =

test_str_SOURCES        = utests/test_str.c
test_str_LDADD          = \
	src/error.$(OBJEXT) src/sys.$(OBJEXT) src/utils.$(OBJEXT) \
	src/str.$(OBJEXT) \
	$(AHRE_LIBS)

test_tab_node_SOURCES   = utests/test_tab-node.c
test_tab_node_LDADD     = \
	src/cmd-out.$(OBJEXT) src/cmd-params.$(OBJEXT) src/dom.$(OBJEXT) \
	src/error.$(OBJEXT) src/fetch-history.$(OBJEXT) src/htmldoc.$(OBJEXT) \
	src/js-engine.$(OBJEXT) src/range-parse.$(OBJEXT) \
	src/reditline.$(OBJEXT) src/request.$(OBJEXT) src/re.$(OBJEXT) \
	src/session.$(OBJEXT) src/str.$(OBJEXT) src/sys.$(OBJEXT) \
	src/textbuf.$(OBJEXT) src/tab-node.$(OBJEXT) \
	src/url-client.$(OBJEXT) src/url.$(OBJEXT) src/config.$(OBJEXT) \
	src/user-input.$(OBJEXT) src/utils.$(OBJEXT) \
	src/wrapper-curl.$(OBJEXT) src/tabs.$(OBJEXT) \
	src/wrapper-lexbor-curl.$(OBJEXT) src/wrapper-lexbor.$(OBJEXT) \
	src/session-conf.$(OBJEXT) \
	$(AHRE_LIBS)

test_tabs_SOURCES       = utests/test_tabs.c
test_tabs_LDADD         = \
	src/cmd-out.$(OBJEXT) src/cmd-params.$(OBJEXT) src/dom.$(OBJEXT) \
	src/error.$(OBJEXT) src/fetch-history.$(OBJEXT) src/htmldoc.$(OBJEXT) \
	src/js-engine.$(OBJEXT) src/range-parse.$(OBJEXT) \
	src/reditline.$(OBJEXT) src/request.$(OBJEXT) src/re.$(OBJEXT) \
	src/session.$(OBJEXT) src/str.$(OBJEXT) src/sys.$(OBJEXT) \
	src/textbuf.$(OBJEXT) src/tabs.$(OBJEXT) src/url-client.$(OBJEXT) \
	src/url.$(OBJEXT) src/config.$(OBJEXT) src/user-input.$(OBJEXT) \
	src/utils.$(OBJEXT) src/wrapper-curl.$(OBJEXT) \
	src/wrapper-lexbor-curl.$(OBJEXT) src/wrapper-lexbor.$(OBJEXT) \
	src/session-conf.$(OBJEXT) src/tab-node.$(OBJEXT) \
	$(AHRE_LIBS)

test_url_SOURCES        = utests/test_url.c
test_url_LDADD          = \
	src/config.$(OBJEXT) src/re.$(OBJEXT) src/utils.$(OBJEXT) \
	src/range-parse.$(OBJEXT) src/session.$(OBJEXT) \
	src/session-conf.$(OBJEXT) src/draw.$(OBJEXT) src/tabs.$(OBJEXT) \
	src/textbuf.$(OBJEXT) src/reditline.$(OBJEXT) src/cmd-out.$(OBJEXT) \
	src/wrapper-lexbor.$(OBJEXT) src/wrapper-curl.$(OBJEXT) \
	src/user-input.$(OBJEXT) src/js-engine.$(OBJEXT) src/dom.$(OBJEXT) \
	src/sys.$(OBJEXT) src/cmd-params.$(OBJEXT) \
	$(AHRE_LIBS)

test_user_input_SOURCES = utests/test_user-input.c
test_user_input_LDADD   = \
	src/cmd-params.$(OBJEXT) src/str.$(OBJEXT) src/error.$(OBJEXT) \
	src/sys.$(OBJEXT) src/utils.$(OBJEXT) src/session.$(OBJEXT) \
	src/tabs.$(OBJEXT) src/session-conf.$(OBJEXT) src/reditline.$(OBJEXT) \
	src/range-parse.$(OBJEXT) src/htmldoc.$(OBJEXT) src/dom.$(OBJEXT) \
	src/wrapper-lexbor-curl.$(OBJEXT) src/fetch-history.$(OBJEXT) \
	src/url-client.$(OBJEXT) src/wrapper-curl.$(OBJEXT) \
	src/url.$(OBJEXT) src/request.$(OBJEXT) src/wrapper-lexbor.$(OBJEXT) \
	src/textbuf.$(OBJEXT) src/re.$(OBJEXT) src/js-engine.$(OBJEXT) \
	src/draw.$(OBJEXT) src/cmd-out.$(OBJEXT) src/config.$(OBJEXT) \
	src/tab-node.$(OBJEXT) \
	$(AHRE_LIBS)

test_utils_SOURCES      = utests/test_utils.c
test_utils_LDADD        = \
	src/error.$(OBJEXT) src/sys.$(OBJEXT) src/utils.$(OBJEXT) \
	src/str.$(OBJEXT) \
	$(AHRE_LIBS)

SUBDIRS = hotl

TESTS = $(check_PROGRAMS)
EXTRA_DIST = README.md LICENSE src/*.h utests/utests.h doc/*.*

install:
	$(MAKE) $(AM_MAKEFLAGS) install-am

uninstall:
	$(MAKE) $(AM_MAKEFLAGS) uninstall-am
