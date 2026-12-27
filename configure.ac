AC_PREREQ([2.69])

AC_INIT([ahre], [0.2.14], [ahre@nongnu.org])
AC_CONFIG_SRCDIR([ahre.c])
AC_CONFIG_HEADERS([ahre-config.h])
AM_INIT_AUTOMAKE([foreign subdir-objects -Wportability])

AC_PROG_CC
AC_PROG_INSTALL
AM_PROG_CC_C_O
AC_PROG_RANLIB

PKG_PROG_PKG_CONFIG

# ------------------------------------------------------------------
# Verify the hotl submodule has been initialized.
# A freshly cloned repo without `git submodule update --init` leaves
# hotl/ empty, which would otherwise fail later with opaque errors.
# ------------------------------------------------------------------
AC_MSG_CHECKING([whether hotl submodule contains hotl.h])
AS_IF([ls "$srcdir"/hotl/hotl.h >/dev/null 2>&1], [
  AC_MSG_RESULT([yes])
], [
  AC_MSG_RESULT([no])
  AC_MSG_ERROR([
    The hotl submodule appears to be uninitialized (hotl.h not found
    in hotl/). Initialize it with:

        git submodule update --init --recursive

    then re-run ./configure.
  ])
])

# ------------------------------------------------------------------
# Required dependencies
# ------------------------------------------------------------------
PKG_CHECK_MODULES([CURL],   [libcurl])
PKG_CHECK_MODULES([LEXBOR], [lexbor])

AC_CHECK_LIB([m], [pow],
  [MATH_LIBS="-lm"],
  [AC_MSG_ERROR([libm not found])])
AC_SUBST([MATH_LIBS])

# ahre/configure.ac
AC_CONFIG_SUBDIRS([hotl])

# ------------------------------------------------------------------
# Feature-test helpers
# ------------------------------------------------------------------
AC_DEFUN([AHRE_CHECK_COMPILE_FLAG], [
  AC_MSG_CHECKING([whether $CC accepts $1])
  ahre_save_CFLAGS="$CFLAGS"
  CFLAGS="$CFLAGS $1"
  AC_COMPILE_IFELSE(
    [AC_LANG_PROGRAM([], [])],
    [AHRE_CFLAGS="$AHRE_CFLAGS $1"
     AC_MSG_RESULT([yes])],
    [AC_MSG_RESULT([no])])
  CFLAGS="$ahre_save_CFLAGS"
])

AC_DEFUN([AHRE_CHECK_WARNING_FLAG], [
  AC_MSG_CHECKING([whether $CC accepts $1])
  ahre_save_CFLAGS="$CFLAGS"
  CFLAGS="$CFLAGS -Werror $1"
  AC_COMPILE_IFELSE(
    [AC_LANG_PROGRAM([], [])],
    [AHRE_CFLAGS="$AHRE_CFLAGS $1"
     AC_MSG_RESULT([yes])],
    [AC_MSG_RESULT([no])])
  CFLAGS="$ahre_save_CFLAGS"
])

AC_DEFUN([AHRE_CHECK_LINK_FLAG], [
  AC_MSG_CHECKING([whether the linker accepts $1])
  ahre_save_LDFLAGS="$LDFLAGS"
  LDFLAGS="$LDFLAGS $1"
  AC_LINK_IFELSE(
    [AC_LANG_PROGRAM([], [])],
    [AHRE_LDFLAGS="$AHRE_LDFLAGS $1"
     AC_MSG_RESULT([yes])],
    [AC_MSG_RESULT([no])])
  LDFLAGS="$ahre_save_LDFLAGS"
])

AC_MSG_CHECKING([whether building on Termux/Android])
AS_IF([test -n "$TERMUX_VERSION"], [
  AC_MSG_RESULT([yes])

  AC_CHECK_LIB([android-wordexp], [wordexp],
    [LDFLAGS="$LDFLAGS -landroid-wordexp"],
    [AC_MSG_ERROR([libandroid-wordexp not found (pkg install libandroid-wordexp)])])

  AC_CHECK_LIB([iconv], [iconv_open],
    [LDFLAGS="$LDFLAGS -liconv"],
    [AC_MSG_ERROR([libiconv not found (pkg install libiconv)])])
], [
  AC_MSG_RESULT([no])
])
AHRE_CFLAGS=""
AHRE_LDFLAGS=""

# ------------------------------------------------------------------
# Warning flags: probe each with -Werror
# ------------------------------------------------------------------
AHRE_CHECK_WARNING_FLAG([-Wextra])
AHRE_CHECK_WARNING_FLAG([-Wcast-align])
AHRE_CHECK_WARNING_FLAG([-Wconversion])
AHRE_CHECK_WARNING_FLAG([-Wformat=2])
AHRE_CHECK_WARNING_FLAG([-Winit-self])
AHRE_CHECK_WARNING_FLAG([-Wmissing-prototypes])
AHRE_CHECK_WARNING_FLAG([-Wnull-dereference])
AHRE_CHECK_WARNING_FLAG([-Wold-style-definition])
AHRE_CHECK_WARNING_FLAG([-Wshadow])
AHRE_CHECK_WARNING_FLAG([-Wuninitialized])
AHRE_CHECK_WARNING_FLAG([-Wunused-function])
AHRE_CHECK_WARNING_FLAG([-Wunused-label])
AHRE_CHECK_WARNING_FLAG([-Wunused-result])
AHRE_CHECK_WARNING_FLAG([-Wunused-value])
AHRE_CHECK_WARNING_FLAG([-Wunused-variable])
AHRE_CHECK_WARNING_FLAG([-Wtrampolines])
AHRE_CHECK_WARNING_FLAG([-pedantic])

# ------------------------------------------------------------------
# Hardening / codegen flags
# ------------------------------------------------------------------
# FORTIFY_SOURCE needs optimization to have effect, so test with -O2.
# Must include a header that pulls in <features.h>, otherwise the probe
# cannot observe the #warning that features.h emits when the compiler
# cannot support _FORTIFY_SOURCE.
AC_MSG_CHECKING([whether -D_FORTIFY_SOURCE=3 works])
ahre_save_CFLAGS="$CFLAGS"
CFLAGS="$CFLAGS -O2 -Werror -D_FORTIFY_SOURCE=3"
AC_COMPILE_IFELSE(
  [AC_LANG_PROGRAM(
    [[#include <stdio.h>]],
    [])],
  [AHRE_CFLAGS="$AHRE_CFLAGS -D_FORTIFY_SOURCE=3"
   AC_MSG_RESULT([yes])],
  [AC_MSG_RESULT([no])])
CFLAGS="$ahre_save_CFLAGS"

AHRE_CHECK_COMPILE_FLAG([-fPIE])
AHRE_CHECK_COMPILE_FLAG([-fstack-clash-protection])
AHRE_CHECK_COMPILE_FLAG([-fstack-protector-strong])
AHRE_CHECK_COMPILE_FLAG([-ftrivial-auto-var-init=zero])

# ------------------------------------------------------------------
# Linker hardening flags
# ------------------------------------------------------------------
AHRE_CHECK_LINK_FLAG([-Wl,-z,noexecstack])
AHRE_CHECK_LINK_FLAG([-Wl,-z,now])
AHRE_CHECK_LINK_FLAG([-Wl,-z,relro])
AHRE_CHECK_LINK_FLAG([-pie])

AC_SUBST([AHRE_CFLAGS])
AC_SUBST([AHRE_LDFLAGS])

# ------------------------------------------------------------------
# Regex: probe compile+link instead of matching $CC == tcc
# ------------------------------------------------------------------
AC_MSG_CHECKING([whether POSIX regex is usable])
AC_LINK_IFELSE(
  [AC_LANG_PROGRAM(
    [[#include <regex.h>]],
    [[regex_t re; if (regcomp(&re, "a", 0) == 0) regfree(&re);]]
  )],
  [AC_MSG_RESULT([yes])],
  [AC_MSG_RESULT([no])
   AC_DEFINE([AHRE_REGEX_DISABLED], [1],
             [Define to disable regex support])])

# ------------------------------------------------------------------
# Compiler basename is used only to gate -fsanitize=address: GCC's
# ASan produces a -Wstringop-overflow false positive, so we keep that
# single flag clang-only.
# ------------------------------------------------------------------
CC_BASENAME=$(basename "$CC")

# ------------------------------------------------------------------
# Optional: runtime sanitizers
#   --enable-sanitize   build everything with sanitizers
# ------------------------------------------------------------------
AC_ARG_ENABLE([sanitize],
  [AS_HELP_STRING([--enable-sanitize],
                  [build with runtime sanitizers (ASan/UBSan/LSan)])],
  [enable_sanitize=$enableval],
  [enable_sanitize=no])

SANITIZE_FLAGS=""
AS_IF([test "x$enable_sanitize" = "xyes"], [
  for flag in -fsanitize=leak -fsanitize=undefined -fsanitize=null \
              -fsanitize=bounds -fsanitize=pointer-overflow; do
    AC_MSG_CHECKING([whether the linker accepts $flag])
    ahre_save_LDFLAGS="$LDFLAGS"
    LDFLAGS="$LDFLAGS $flag"
    AC_LINK_IFELSE(
      [AC_LANG_PROGRAM([], [])],
      [SANITIZE_FLAGS="$SANITIZE_FLAGS $flag"
       AC_MSG_RESULT([yes])],
      [AC_MSG_RESULT([no])])
    LDFLAGS="$ahre_save_LDFLAGS"
  done
  AS_CASE([$CC_BASENAME],
    [*clang*], [SANITIZE_FLAGS="$SANITIZE_FLAGS -fsanitize=address"],
    [:])
])
AC_SUBST([SANITIZE_FLAGS])

# ------------------------------------------------------------------
# Optional: QuickJS-NG, enabled by default
# ------------------------------------------------------------------
AC_ARG_WITH([quickjs-ng],
  [AS_HELP_STRING([--without-quickjs-ng],
                  [disable QuickJS-NG JavaScript engine support])],
  [],
  [with_quickjs_ng=yes])

have_quickjs_ng=no
AS_IF([test "x$with_quickjs_ng" != "xno"], [
  PKG_CHECK_MODULES([QUICKJS_NG], [qjs],
    [have_quickjs_ng=yes],
    [PKG_CHECK_MODULES([QUICKJS_NG], [quickjs-ng],
      [have_quickjs_ng=yes],
      [have_quickjs_ng=no])])
])

AS_IF([test "x$with_quickjs_ng" != "xno" && test "x$have_quickjs_ng" != "xyes"], [
  AC_MSG_FAILURE([QuickJS-NG not found (neither 'qjs' nor 'quickjs-ng' pkg-config module). Use --without-quickjs-ng to build without JavaScript support.])
])

AS_IF([test "x$have_quickjs_ng" != "xyes"],
  [AC_DEFINE([AHRE_QUICKJS_DISABLED], [1],
             [Define to disable QuickJS-NG support])])

AM_CONDITIONAL([HAVE_QUICKJS_NG],
               [test "x$have_quickjs_ng" = "xyes"])

AC_CONFIG_FILES([Makefile])
AC_OUTPUT
