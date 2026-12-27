# `<a>` ahre

A text browser for reading the internet from the terminal.

```
    _/_/_/_/_/_/_/_/_/_/_/_/_/___/
   __/_/_/_/_/_/_/_/_/_/_/_/_/__/
  ___/_/_/_/_/_/_/_/_/_/_/_/___/
 ____/_/_/_/_/_/_/_/_/_/_/____/
__/__/__/___________/__/__/__/
```

## Website
[ahre web page](https://www.nongnu.org/ahre/)

## Mailing list
[ahre mailing list](https://lists.nongnu.org/mailman/listinfo/ahre)

## IRC channel
[#ahre IRC channel](https://web.libera.chat/#ahre)

## Source Repository
[ahre codeberg repository](https://codeberg.org/nsm/ahre)


## Other text browsers:
+ [lynx](https://github.com/ThomasDickey/lynx-snapshots)
+ [edbrowse](https://github.com/CMB/edbrowse)
+ [w3m](https://git.sr.ht/~rkta/w3m)


## External dependencies

+ [libcurl](https://curl.se/libcurl/) https://github.com/curl/curl
+ [lexbor](https://lexbor.com/) https://github.com/lexbor/lexbor

## Git submodule:
+ hotl     (repo: https://codeberg.org/nsm/hotl)

## Build instructions

Once you installed liblexbor and libquickjs, clone the repo

```bash
git clone
git submodule update --init
```

(to update: `git submodule update --recursive --remote`)

configure:

```
autoreconf -fi
./configure
```

If you don't install libquickjs-ng you can:

```
./configure --without-quickjs-ng
```

and build:

```
make
```

### Lexbor installation

If you package manager does not include lexbor install from sources.

checkout v3.0.0 and follow [INSTALL.md](https://github.com/lexbor/lexbor/blob/master/INSTALL.md)
in lexbor repo. But basically:
```bash
git clone https://github.com/lexbor/lexbor
cd lexbor
git checkout v3.0.0
cmake .
make
sudo make install
```

You may need also to:

```
sudo echo /usr/local/lib > /etc/ls.so.conf.d/lexbor.conf
sudo ldconfig
```

if `liblexbor.so.2 not found` when running `ahre`.

### QuickJs-NG installation
```bash
git clone https://github.com/jcbhmr/quickjs-ng.git
cd quickjs
make
sudo make install
```

I had to add /usr/local/lib/pkgconfig/quickjs-ng.pc since make install does not

```
prefix=/usr/local
exec_prefix=${prefix}
libdir=${exec_prefix}/lib
includedir=${prefix}/include/

Name: quickjs-ng
Description: QuickJS-NG JavaScript engine
URL: https://github.com/quickjs-ng/quickjs
Version: @QJS_VERSION_MAJOR@.@QJS_VERSION_MINOR@.@QJS_VERSION_PATCH@
Libs: -L${libdir} -lqjs
Libs.private: @qjs_libs@
Cflags: -I${includedir}

```


### Build in Termux
```bash
pkg install libandroid-wordexp
pkg install libiconv
autoreconf -fi
./configure --without-quickjs-ng
make
```

Or with the deprecated manual aproach: `bash/make-termux.sh`.

### Debian/Ubuntu

You may find .deb releaes of ahre: https://download.savannah.nongnu.org/releases/ahre/

Build dependencies in debian are `libcurl4-openssl-dev` (or `libcurl4-gnutls-dev`),
`liblexbor-dev` and `libquickjs-ng-dev` (these two are available in sid).
Debian sid includes lexbor and quickjs:


### tcc build
To build with tcc you need to disable regex passing the `AHRE_REGEX_DISABLED` flag:

`CC=tcc CFLAGS=-DAHRE_REGEX_DISABLED make`

(`configure` script does this for you if CC is tcc).

In raspberry pi, tcc build with quickjs enabled fails so qjs should be disabled there:

`CC=tcc CFLAGS="-DAHRE_REGEX_DISABLED -DAHRE_QUICKJS_DISABLED" make`

(if you build with `configre` script: `./configure --without-quickjs-ng`).

### Docker

If your system has [Docker](https://www.docker.com/) installed, you
can build and run `ahre` in a Docker image (see
[Dockerfile.amd64](./docker/Dockerfile.amd64) for details).

To build the image, run the following line in the project's top level
directory:

```sh
docker build -t ahre -f docker/Dockerfile.amd64 .
```

Then launch `ahre` by running the image:

```sh
docker run -it ahre
```

## Run

```
./ahre -d 'q=ahre' lite.duckduckgo.com/lite

```

Search something in duckduckgo
```
ddg  () {
    local IFS="+"
    ahre -d q="$1" lite.duckduckgo.com/lite
}

ddg something
```

## Usage:
See [./doc/quick-reference-guide.md](https://codeberg.org/nsm/ahre/src/branch/main/doc/quick-reference-guide.md)

# Copyright Notice 

Copyright (C) 2026 Nicolas San Martin

# Licence Notice

Copying and distribution of this file, with or without modification,
are permitted in any medium without royalty provided the copyright
notice and this notice are preserved.  This file is offered as-is,
without any warranty.
