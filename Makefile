# Copyright (C) 2026 Nicolas San Martin
#
# Copying and distribution of this file, with or without modification,
# are permitted in any medium without royalty provided the copyright
# notice and this notice are preserved.  This file is offered as-is,
# without any warranty.


all:
	$(MAKE) -C src ../build/ahre


install:
	$(MAKE) -C src install


uninstall:
	$(MAKE) -C src uninstall


ta: tags ahre


ahre:
	$(MAKE) -C src ../build/ahre


run_tests:
	$(MAKE) -C utests run_tests


check:
	$(MAKE) -C hotl/tests utests
	$(MAKE) -C utests run_tests


debug:
	$(MAKE) -C src -f Makefile.debug


tags: $(wildcard $(AHRE_SRCDIR)/*.c) clean-tags
	ctags -R \
		--exclude=.git \
		--exclude=build \
		--exclude=doc \
		--exclude=err \
		--exclude=file: \
		--exclude=hotl/scripts \
		--exclude=html \
		--exclude=http: \
		--exclude=https: \
		--exclude=js \
		--exclude=quickjs \
		--exclude=test-samples \
		--exclude=tmp \
		.

tags-deps:$(wildcard $(AHRE_SRCDIR)/*.c) clean-tags
	ctags -R \
		--exclude=.git \
		--exclude=hotl/scripts \
		--exclude=html \
		--exclude=js \
		--exclude=tmp \
		--exclude=build \
		--exclude=quickjs/tests \
		--exclude=quickjs/test262 \
		--exclude=quickjs/examples  .

cscope.files: $(AHRE_HEADERS) $(AHRE_SRCS)
	if [ -f cscope.files ]; then rm cscope.files; fi
	find . \( -path "./.git"  -o -path "./che" \) ! -prune -o -name "*.[ch]" > $@

cscope: cscope.files 
	cscope -R -b -i $<

clean-tags:
	if [ -f tags ]; then rm tags; fi

clean-cscope:
	find . -type f -name "cscope.*" -delete

clean: clean-cscope clean-tags
	if [ -d build ]; then find build -type f -delete; fi

distclean: clean


devclean:
	rm -fr build err file: html https: quickjs tmp s.vim tags
