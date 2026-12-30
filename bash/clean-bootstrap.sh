#!/usr/bin/env bash

[ -f ./Makefile ] && make distclean

hotl/clean-autoreconf.sh hotl

files=(
    ./Makefile.in
    ./aclocal.m4
    ./ahre-config.h.in
    ./ahre-config.h.in~
    ./ar-lib
    ./compile
    ./configure
    ./configure~
    ./depcomp
    ./install-sh
    ./missing
    ./test-driver
)


dirs=(
    ./autom4te.cache
)


for FILE in "${files[@]}"; do
    [ -f "$FILE" ] && rm "$FILE" && printf 'removed %s\n' "$FILE"
done


for DIR in "${dirs[@]}"; do
    [ -d "$DIR" ] && rm -r "$DIR" && printf 'removed %s\n' "$DIR"
done
