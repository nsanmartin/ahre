# Copyright (C) 2026 Nicolas San Martin
#
# Copying and distribution of this file, with or without modification,
# are permitted in any medium without royalty provided the copyright
# notice and this notice are preserved.  This file is offered as-is,
# without any warranty.


run_tests: run_test_ed_write run_test_range run_test_buf run_test_error run_test_iconv \
	run_test_url run_test_cmd-params run_test_user-input run_test_reditline \
	run_test_htmldoc run_test_str run_test_utils run_test_tab-node run_test_tabs

tests: test_ed_write test_range test_buf test_error test_iconv test_url \
	test_cmd-params test_user-input test_reditline test_htmldoc test_str test_utils \
	test_tab-node test_tabs


include ../src/Makefile

AHRE_UTESTS=$(REPO_DIR)/utests
SANITIZE_FLAGS:= -fsanitize=leak,undefined,null,bounds,pointer-overflow
# ,address # raises strinop-overflow false positive in gcc

ifneq ($(findstring clang,$(CC)),)
	SANITIZE_FLAGS+=-fsanitize=address
else ifneq ($(filter cc gcc,$(notdir $(CC))),)
else ifneq ($(findstring tcc,$(CC)),)
endif

run_test_ed_write: test_ed_write
	../build/test_ed_write

run_test_range: test_range
	../build/test_range

run_test_buf: test_buf
	../build/test_buf

run_test_error: test_error
	../build/test_error

run_test_iconv: test_iconv
	../build/test_iconv

run_test_url: test_url
	../build/test_url

run_test_cmd-params: test_cmd-params
	../build/test_cmd-params

run_test_user-input: test_user-input
	../build/test_user-input


run_test_reditline: test_reditline
	../build/test_reditline

run_test_htmldoc: test_htmldoc
	../build/test_htmldoc

run_test_str: test_str
	../build/test_str

run_test_utils: test_utils
	../build/test_utils

run_test_tab-node: test_tab-node
	../build/test_tab-node

run_test_tabs: test_tabs
	../build/test_tabs


test_range: $(AHRE_UTESTS)/test_range.c \
	$(AHRE_BUILD)/session.o $(AHRE_BUILD)/textbuf.o $(AHRE_BUILD)/url-client.o \
	$(AHRE_BUILD)/htmldoc.o $(AHRE_BUILD)/str.o $(AHRE_BUILD)/draw.o \
	$(AHRE_BUILD)/wrapper-lexbor.o $(AHRE_BUILD)/wrapper-lexbor-curl.o $(AHRE_BUILD)/error.o \
	$(AHRE_BUILD)/utils.o $(AHRE_BUILD)/tab-node.o $(AHRE_BUILD)/request.o \
	$(AHRE_BUILD)/readpass.o $(AHRE_BUILD)/reditline.o \
	$(AHRE_BUILD)/user-interface.o $(AHRE_BUILD)/fetch-history.o \
	$(AHRE_BUILD)/user-input.o $(AHRE_BUILD)/user-out.o $(AHRE_BUILD)/cmd-out.o \
	$(AHRE_BUILD)/tabs.o $(AHRE_BUILD)/bookmark.o $(AHRE_BUILD)/cmd.o $(AHRE_BUILD)/url.o \
	$(AHRE_BUILD)/js-engine.o $(AHRE_BUILD)/wrapper-curl.o $(AHRE_BUILD)/sys.o \
	$(AHRE_BUILD)/config.o $(AHRE_BUILD)/session-conf.o $(AHRE_BUILD)/dom.o $(AHRE_BUILD)/cmd-params.o \
	$(QUICKJS_LIB)
	$(CC) $(AHRE_CFLAGS) $(SANITIZE_FLAGS) $(AHRE_INCLUDE) -I. -I$(AHRE_UTESTS) \
		-o $(AHRE_BUILD)/$@ \
		\
		$^ \
		$(AHRE_LDFLAGS) $(AHRE_LDLIBS) \
		-lcurl -llexbor -lm

test_buf: $(AHRE_UTESTS)/test_buf.c $(AHRE_BUILD)/str.o $(AHRE_BUILD)/sys.o $(AHRE_BUILD)/cmd-out.o
	$(CC) $(AHRE_CFLAGS) $(SANITIZE_FLAGS) $(AHRE_INCLUDE) -I. -I$(AHRE_UTESTS) \
		-o $(AHRE_BUILD)/$@ $^ \
		-lcurl -llexbor

test_error: $(AHRE_UTESTS)/test_error.c \
	$(AHRE_BUILD)/utils.o $(AHRE_BUILD)/str.o $(AHRE_BUILD)/sys.o
	$(CC) $(AHRE_CFLAGS) $(SANITIZE_FLAGS) $(AHRE_INCLUDE) -I. -I$(AHRE_UTESTS) \
		-o $(AHRE_BUILD)/$@ $^ \
		-lcurl -llexbor

test_ed_write: $(AHRE_UTESTS)/test_ed_write.c \
	$(AHRE_BUILD)/error.o $(AHRE_BUILD)/str.o $(AHRE_BUILD)/range-parse.o $(AHRE_BUILD)/utils.o \
	$(AHRE_BUILD)/config.o $(AHRE_BUILD)/re.o  $(AHRE_BUILD)/url-client.o $(AHRE_BUILD)/draw.o\
	$(AHRE_BUILD)/wrapper-lexbor-curl.o $(AHRE_BUILD)/wrapper-lexbor.o \
	$(AHRE_BUILD)/session.o $(AHRE_BUILD)/htmldoc.o $(AHRE_BUILD)/request.o \
	$(AHRE_BUILD)/tab-node.o  $(AHRE_BUILD)/readpass.o $(AHRE_BUILD)/reditline.o \
	$(AHRE_BUILD)/user-interface.o \
	$(AHRE_BUILD)/user-out.o $(AHRE_BUILD)/user-input.o $(AHRE_BUILD)/cmd-out.o \
	$(AHRE_BUILD)/tabs.o $(AHRE_BUILD)/bookmark.o $(AHRE_BUILD)/js-engine.o \
	$(AHRE_BUILD)/wrapper-curl.o $(AHRE_BUILD)/fetch-history.o \
	$(AHRE_BUILD)/session-conf.o $(AHRE_BUILD)/url.o $(AHRE_BUILD)/dom.o $(AHRE_BUILD)/cmd-params.o \
	$(QUICKJS_LIB)

	$(CC) $(AHRE_CFLAGS) $(SANITIZE_FLAGS) $(AHRE_INCLUDE) -I. -I$(AHRE_UTESTS) \
		-o $(AHRE_BUILD)/$@ \
		\
		$^ \
		$(AHRE_LDFLAGS) $(AHRE_LDLIBS) \
		-lcurl -llexbor -lm


test_iconv: $(AHRE_UTESTS)/test_iconv.c $(AHRE_BUILD)/error.o $(AHRE_BUILD)/utils.o \
	$(AHRE_BUILD)/sys.o
	$(CC) $(AHRE_CFLAGS) $(SANITIZE_FLAGS) $(AHRE_INCLUDE) -I. -I$(AHRE_UTESTS) \
		-o $(AHRE_BUILD)/$@ $^ \
		-lcurl -llexbor

test_url: $(AHRE_UTESTS)/test_url.c \
	$(AHRE_BUILD)/config.o $(AHRE_BUILD)/re.o $(AHRE_BUILD)/utils.o $(AHRE_BUILD)/range-parse.o \
	$(AHRE_BUILD)/session.o $(AHRE_BUILD)/session-conf.o $(AHRE_BUILD)/draw.o $(AHRE_BUILD)/tabs.o \
	$(AHRE_BUILD)/textbuf.o $(AHRE_BUILD)/reditline.o $(AHRE_BUILD)/cmd-out.o \
	$(AHRE_BUILD)/wrapper-lexbor.o $(AHRE_BUILD)/wrapper-curl.o $(AHRE_BUILD)/user-input.o \
	$(AHRE_BUILD)/js-engine.o $(AHRE_BUILD)/dom.o $(AHRE_BUILD)/sys.o $(AHRE_BUILD)/cmd-params.o \
	$(QUICKJS_LIB)
	$(CC) $(AHRE_CFLAGS) $(SANITIZE_FLAGS) $(AHRE_INCLUDE) -I. -I$(AHRE_UTESTS) -o \
		$(AHRE_BUILD)/$@ \
		\
		$^ \
		$(AHRE_LDFLAGS) $(AHRE_LDLIBS) \
		-lcurl -llexbor -lm

test_cmd-params:$(AHRE_UTESTS)/test_cmd-params.c \
	$(AHRE_BUILD)/cmd-params.o $(AHRE_BUILD)/str.o $(AHRE_BUILD)/error.o $(AHRE_BUILD)/sys.o \
	$(AHRE_BUILD)/utils.o
	$(CC) $(AHRE_CFLAGS) $(SANITIZE_FLAGS) $(AHRE_INCLUDE) -I. -I$(AHRE_UTESTS) \
		-o $(AHRE_BUILD)/$@ $^ 


test_user-input:$(AHRE_UTESTS)/test_user-input.c \
	$(AHRE_BUILD)/cmd-params.o $(AHRE_BUILD)/str.o $(AHRE_BUILD)/error.o $(AHRE_BUILD)/sys.o \
	$(AHRE_BUILD)/utils.o $(AHRE_BUILD)/session.o $(AHRE_BUILD)/tabs.o \
	$(AHRE_BUILD)/session-conf.o $(AHRE_BUILD)/reditline.o $(AHRE_BUILD)/range-parse.o \
	$(AHRE_BUILD)/htmldoc.o $(AHRE_BUILD)/dom.o $(AHRE_BUILD)/wrapper-lexbor-curl.o \
	$(AHRE_BUILD)/fetch-history.o $(AHRE_BUILD)/url-client.o $(AHRE_BUILD)/wrapper-curl.o \
	$(AHRE_BUILD)/url.o $(AHRE_BUILD)/request.o $(AHRE_BUILD)/wrapper-lexbor.o \
	$(AHRE_BUILD)/textbuf.o $(AHRE_BUILD)/re.o $(AHRE_BUILD)/js-engine.o $(AHRE_BUILD)/draw.o\
	$(AHRE_BUILD)/cmd-out.o $(AHRE_BUILD)/config.o $(AHRE_BUILD)/tab-node.o \
	$(QUICKJS_LIB)
	$(CC) $(AHRE_CFLAGS) $(SANITIZE_FLAGS) $(AHRE_INCLUDE) -I. -I$(AHRE_UTESTS) \
		-o $(AHRE_BUILD)/$@ $^  \
		$(AHRE_LDFLAGS) $(AHRE_LDLIBS) \
		-lcurl -llexbor -lm


test_reditline:$(AHRE_UTESTS)/test_reditline.c
	$(CC) $(AHRE_CFLAGS) $(SANITIZE_FLAGS) $(AHRE_INCLUDE) -I. -I$(AHRE_UTESTS) \
		-o $(AHRE_BUILD)/$@ $^ 


test_htmldoc: $(AHRE_UTESTS)/test_htmldoc.c \
	$(AHRE_BUILD)/str.o $(AHRE_BUILD)/error.o $(AHRE_BUILD)/sys.o $(AHRE_BUILD)/utils.o \
	$(AHRE_BUILD)/request.o $(AHRE_BUILD)/session.o $(AHRE_BUILD)/textbuf.o \
	$(AHRE_BUILD)/url-client.o $(AHRE_BUILD)/cmd-out.o $(AHRE_BUILD)/dom.o \
	$(AHRE_BUILD)/js-engine.o $(AHRE_BUILD)/re.o $(AHRE_BUILD)/reditline.o \
	$(AHRE_BUILD)/tab-node.o $(AHRE_BUILD)/tabs.o $(AHRE_BUILD)/url.o \
	$(AHRE_BUILD)/user-input.o $(AHRE_BUILD)/wrapper-curl.o \
	$(AHRE_BUILD)/wrapper-lexbor-curl.o  $(AHRE_BUILD)/fetch-history.o \
	$(AHRE_BUILD)/wrapper-lexbor.o $(AHRE_BUILD)/range-parse.o \
	$(AHRE_BUILD)/cmd-params.o $(AHRE_BUILD)/session-conf.o $(AHRE_BUILD)/config.o \
	$(QUICKJS_LIB)
	$(CC) $(AHRE_CFLAGS) $(SANITIZE_FLAGS) $(AHRE_INCLUDE) -I. -I$(AHRE_UTESTS) \
		-o $(AHRE_BUILD)/$@ $^  \
		$(AHRE_LDFLAGS) $(AHRE_LDLIBS) \
		-lcurl -llexbor -lm


test_str:$(AHRE_UTESTS)/test_str.c \
	$(AHRE_BUILD)/error.o $(AHRE_BUILD)/sys.o $(AHRE_BUILD)/utils.o $(AHRE_BUILD)/str.o
	$(CC) $(AHRE_CFLAGS) $(SANITIZE_FLAGS) $(AHRE_INCLUDE) -I. -I$(AHRE_UTESTS) \
		-o $(AHRE_BUILD)/$@ $^ 


test_utils:$(AHRE_UTESTS)/test_utils.c \
	$(AHRE_BUILD)/error.o $(AHRE_BUILD)/sys.o $(AHRE_BUILD)/utils.o $(AHRE_BUILD)/str.o
	$(CC) $(AHRE_CFLAGS) $(SANITIZE_FLAGS) $(AHRE_INCLUDE) -I. -I$(AHRE_UTESTS) \
		-o $(AHRE_BUILD)/$@ $^ 


test_tab-node:$(AHRE_UTESTS)/test_tab-node.c \
	$(AHRE_BUILD)/cmd-out.o $(AHRE_BUILD)/cmd-params.o $(AHRE_BUILD)/dom.o $(AHRE_BUILD)/error.o \
	$(AHRE_BUILD)/fetch-history.o $(AHRE_BUILD)/htmldoc.o $(AHRE_BUILD)/js-engine.o \
	$(AHRE_BUILD)/range-parse.o $(AHRE_BUILD)/reditline.o $(AHRE_BUILD)/request.o $(AHRE_BUILD)/re.o \
	$(AHRE_BUILD)/session.o $(AHRE_BUILD)/str.o $(AHRE_BUILD)/sys.o $(AHRE_BUILD)/textbuf.o \
	$(AHRE_BUILD)/tab-node.o $(AHRE_BUILD)/url-client.o $(AHRE_BUILD)/url.o $(AHRE_BUILD)/config.o \
	$(AHRE_BUILD)/user-input.o $(AHRE_BUILD)/utils.o $(AHRE_BUILD)/wrapper-curl.o $(AHRE_BUILD)/tabs.o\
	$(AHRE_BUILD)/wrapper-lexbor-curl.o $(AHRE_BUILD)/wrapper-lexbor.o $(AHRE_BUILD)/session-conf.o \
	$(QUICKJS_LIB)
	$(CC) $(AHRE_CFLAGS) $(SANITIZE_FLAGS) $(AHRE_INCLUDE) -I. -I$(AHRE_UTESTS) \
		-o $(AHRE_BUILD)/$@ $^ \
		$(AHRE_LDFLAGS) $(AHRE_LDLIBS) \
		-lcurl -llexbor -lm


test_tabs:$(AHRE_UTESTS)/test_tabs.c \
	$(AHRE_BUILD)/cmd-out.o $(AHRE_BUILD)/cmd-params.o $(AHRE_BUILD)/dom.o $(AHRE_BUILD)/error.o \
	$(AHRE_BUILD)/fetch-history.o $(AHRE_BUILD)/htmldoc.o $(AHRE_BUILD)/js-engine.o \
	$(AHRE_BUILD)/range-parse.o $(AHRE_BUILD)/reditline.o $(AHRE_BUILD)/request.o $(AHRE_BUILD)/re.o \
	$(AHRE_BUILD)/session.o $(AHRE_BUILD)/str.o $(AHRE_BUILD)/sys.o $(AHRE_BUILD)/textbuf.o \
	$(AHRE_BUILD)/tabs.o $(AHRE_BUILD)/url-client.o $(AHRE_BUILD)/url.o $(AHRE_BUILD)/config.o \
	$(AHRE_BUILD)/user-input.o $(AHRE_BUILD)/utils.o $(AHRE_BUILD)/wrapper-curl.o $(AHRE_BUILD)/tabs.o\
	$(AHRE_BUILD)/wrapper-lexbor-curl.o $(AHRE_BUILD)/wrapper-lexbor.o $(AHRE_BUILD)/session-conf.o \
	$(AHRE_BUILD)/tab-node.o \
	$(QUICKJS_LIB)
	$(CC) $(AHRE_CFLAGS) $(SANITIZE_FLAGS) $(AHRE_INCLUDE) -I. -I$(AHRE_UTESTS) \
		-o $(AHRE_BUILD)/$@ $^ \
		$(AHRE_LDFLAGS) $(AHRE_LDLIBS) \
		-lcurl -llexbor -lm
