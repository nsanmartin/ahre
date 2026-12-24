export LDFLAGS="-landroid-wordexp -liconv"
read -r -d '' TermuxFLAGS << 'EOF'
-O2 \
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
    -pedantic \
    -fsanitize=address
EOF

export AHRE_CFLAGS="$TermuxFLAGS"  
make -f Makefile.dev AHRE_QUICKJS_DISABLED=1
