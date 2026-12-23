#!/bin/sh
set -e
srcdir="${srcdir:-$(dirname "$0")/..}"
exec make -C "$srcdir/hotl/tests" utests
