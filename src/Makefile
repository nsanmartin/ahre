# Copyright (C) 2026 Nicolas San Martin
#
# Copying and distribution of this file, with or without modification,
# are permitted in any medium without royalty provided the copyright
# notice and this notice are preserved.  This file is offered as-is,
# without any warranty.

.PHONY: install uninstall

prefix ?= /usr/local


REPO_DIR = ..

# -fcf-protection=full -- not suported in rpi

AHRE_CFLAGS ?= -O2  \
	-Wall \
	-Wcast-align \
	-Wconversion \
	-Werror \
	-Wextra \
	-Wformat=2 \
	-Winit-self \
	-Wmissing-prototypes \
	-Wnull-dereference \
	-Wold-style-definition \
	-Wshadow \
	-Wuninitialized \
	-Wunused-function \
	-Wunused-label \
	-Wunused-result \
	-Wunused-value \
	-Wunused-variable \
	-fPIE \
	-fstack-clash-protection \
	-fstack-protector-strong \
	-ftrivial-auto-var-init=zero \
	-pedantic


AHRE_CFLAGS  += $(CFLAGS)
AHRE_LDFLAGS += $(LDFLAGS)

ifneq ($(findstring clang,$(CC)),)
    AHRE_CFLAGS  += -D_FORTIFY_SOURCE=3
	AHRE_LDFLAGS += -Wl,-z,noexecstack -Wl,-z,now -Wl,-z,relro -pie
else ifneq ($(filter cc gcc,$(notdir $(CC))),)
    AHRE_CFLAGS +=-Wtrampolines -D_FORTIFY_SOURCE=3
	AHRE_LDFLAGS += -Wl,-z,noexecstack -Wl,-z,now -Wl,-z,relro -pie
else ifneq ($(findstring tcc,$(CC)),)
    AHRE_CFLAGS +=-DAHRE_REGEX_DISABLED
endif


AHRE_CFLAGS += $(shell pkg-config --cflags libcurl)
AHRE_CFLAGS += $(shell pkg-config --cflags lexbor)


LDLIBS += $(shell pkg-config --libs libcurl)
LDLIBS += $(shell pkg-config --libs lexbor)
LDLIBS += -lm


AHRE_OBJDIR       = $(REPO_DIR)/build
AHRE_BUILD        = $(REPO_DIR)/build
AHRE_SRCDIR       = $(REPO_DIR)/src
AHRE_HEADERS      = $(wildcard $(=$(REPO_DIR))/src/*.h)
AHRE_SRCS         = $(wildcard $(AHRE_SRCDIR)/*.c)
AHRE_OBJ          = $(AHRE_SRCS:$(AHRE_SRCDIR)/%.c=$(AHRE_OBJDIR)/%.o)
AHRE_PREPROCESSED = $(AHRE_SRCS:$(AHRE_SRCDIR)/%.c=$(AHRE_OBJDIR)/__pre__%.c)


AHRE_INCLUDE = -I. -I$(REPO_DIR)
AHRE_DEPS    = $(AHRE_OBJ)

###########################
ifdef AHRE_QUICKJS_DISABLED
###########################

AHRE_CFLAGS += -DAHRE_QUICKJS_DISABLED
AHRE_LDLIBS  = $(LDLIBS)

###########################
else
###########################
ifeq ($(shell pkg-config --exists qjs && echo 1),1) ## qjs exists
AHRE_CFLAGS += $(shell pkg-config --cflags qjs 2> /dev/null)
AHRE_LDLIBS  = $(shell pkg-config --libs qjs 2> /dev/null) $(LDLIBS)
else
QUICKJS_DIR   = $(REPO_DIR)/quickjs
QUICKJS_BUILD = $(QUICKJS_DIR)/build
QUICKJS_LIB   = $(QUICKJS_BUILD)/libqjs.a
AHRE_CFLAGS  += -I$(QUICKJS_DIR)
AHRE_LDFLAGS += $(LDFLAGS) -L$(QUICKJS_BUILD)
AHRE_LDLIBS  += -lqjs $(LDLIBS)
AHRE_DEPS	 += $(QUICKJS_LIB)

$(QUICKJS_LIB):
	$(MAKE) -C $(QUICKJS_DIR)


endif

###########################
endif
###########################


$(AHRE_BUILD)/ahre: $(AHRE_DEPS)
	$(CC) $(AHRE_CFLAGS) $(AHRE_INCLUDE) \
		$(REPO_DIR)/ahre.c -o $@ \
		$^ \
		$(AHRE_LDFLAGS) $(AHRE_LDLIBS)


$(AHRE_OBJDIR)/%.o: $(AHRE_SRCDIR)/%.c $(AHRE_HEADERS) | $(AHRE_BUILD)
	$(CC) $(AHRE_CFLAGS) $(AHRE_INCLUDE) \
		-c -o $@ \
		$< 


$(AHRE_BUILD):
	mkdir -p $@

install: $(AHRE_BUILD)/ahre
	install -D $< $(DESTDIR)$(prefix)/bin/ahre


uninstall:
	-rm -f $(DESTDIR)$(prefix)/bin/ahre


$(AHRE_OBJDIR)/__pre__%.c: $(AHRE_SRCDIR)/%.c
	$(CC) $(AHRE_INCLUDE) -E -o $@ $<


preprocessed: $(AHRE_PREPROCESSED)
	$(CC) $(AHRE_INCLUDE) -E -o $(AHRE_BUILD)/ahre__pre__.c $(REPO_DIR)/ahre.c


tags: $(wildcard $(AHRE_SRCDIR)/*.c)
	ctags -R .

