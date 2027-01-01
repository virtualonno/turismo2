#!/bin/sh
# Build patched GNU ld 2.9.1 (mipsel-unknown-ecoff, 4-byte ECOFF section alignment)
# from the upstream GNU binutils-2.9.1 source release.
#
# Patches applied from ./patches/ beside this script:
#   01-ecoff-align4.patch         - 4-byte ECOFF input section alignment (16-byte COMMON)
#   02-mips-ecoff-portable32.patch - 32-bit BFD symbol hash & flavour guards on 64-bit hosts
#   03-mips-ecoff-win32-order.patch - deterministic ECOFF section ordering independent of libc qsort
#   04-host-aarch64-2.9.1.patch   - aarch64/arm64 host recognition in config.sub
#
# Upstream release:
#   https://ftp.gnu.org/gnu/binutils/binutils-2.9.1.tar.bz2
#   SHA-256: 4cb5a73a842cdeca69b3135f53914741fe5876fc3ee1058d063a804813e5c1a6
set -eu

UPSTREAM_BZ2_SHA256='4cb5a73a842cdeca69b3135f53914741fe5876fc3ee1058d063a804813e5c1a6'

usage() {
    cat <<'EOF'
Usage: sh build-gnu-ld-ecoff.sh [OPTIONS] <binutils-2.9.1.tar.bz2|tar.gz|src-dir>

Build patched GNU ld 2.9.1 for target mipsel-unknown-ecoff (4-byte ECOFF input
section alignment with portable 32-bit BFD hash and deterministic section order).

Options:
  --prefix DIR     Install prefix (default: ./gnu-ld-ecoff; installs bin/mipsel-unknown-ecoff-ld)
  --work-dir DIR   Scratch build directory (default: temporary directory removed on exit)
  -j, --jobs N     Parallel make jobs (default: detected CPU count)
  -h, --help       Show this help text

Environment:
  CC               Host C compiler (default: first of cc, gcc, clang)
  HOST_TRIPLE      Override legacy autoconf --host/--build triplet

Upstream archive:
  https://ftp.gnu.org/gnu/binutils/binutils-2.9.1.tar.bz2
  SHA-256 (tar.bz2): 4cb5a73a842cdeca69b3135f53914741fe5876fc3ee1058d063a804813e5c1a6
EOF
}

resolve_dir() (
    [ -n "${1:-}" ] || exit 1
    case "$1" in -*) set -- "./$1" ;; esac
    CDPATH= cd -P "$1" && pwd -P
)

file_sha256() {
    if command -v sha256sum >/dev/null 2>&1; then
        sha256sum "$1" | awk '{print tolower($1)}'
    elif command -v shasum >/dev/null 2>&1; then
        shasum -a 256 "$1" | awk '{print tolower($1)}'
    else
        echo "error: sha256sum or shasum is required" >&2
        exit 1
    fi
}

detect_jobs() {
    if [ -n "${JOBS:-}" ]; then
        printf '%s\n' "$JOBS"
    elif command -v nproc >/dev/null 2>&1; then
        nproc
    elif command -v sysctl >/dev/null 2>&1 && sysctl -n hw.ncpu >/dev/null 2>&1; then
        sysctl -n hw.ncpu
    elif command -v getconf >/dev/null 2>&1 && getconf _NPROCESSORS_ONLN >/dev/null 2>&1; then
        getconf _NPROCESSORS_ONLN
    elif [ -n "${NUMBER_OF_PROCESSORS:-}" ]; then
        printf '%s\n' "$NUMBER_OF_PROCESSORS"
    else
        printf '4\n'
    fi
}

SCRIPT_DIR=$(resolve_dir "$(dirname "$0")")
PATCH_DIR="$SCRIPT_DIR/patches"
PREFIX=""
WORK_DIR=""
JOBS="${JOBS:-}"
INPUT=""

while [ "$#" -gt 0 ]; do
    case "$1" in
        -h|--help) usage; exit 0 ;;
        --prefix) PREFIX="$2"; shift 2 ;;
        --prefix=*) PREFIX="${1#*=}"; shift ;;
        --work-dir) WORK_DIR="$2"; shift 2 ;;
        --work-dir=*) WORK_DIR="${1#*=}"; shift ;;
        -j|--jobs) JOBS="$2"; shift 2 ;;
        --jobs=*) JOBS="${1#*=}"; shift ;;
        -j*) JOBS="${1#-j}"; shift ;;
        -*) echo "error: unknown option $1" >&2; usage >&2; exit 2 ;;
        *)
            if [ -n "$INPUT" ]; then
                echo "error: unexpected extra argument: $1" >&2
                usage >&2
                exit 2
            fi
            INPUT="$1"
            shift ;;
    esac
done

if [ -z "$INPUT" ]; then
    echo "error: missing path to upstream binutils-2.9.1 archive or directory" >&2
    usage >&2
    exit 2
fi

[ -d "$PATCH_DIR" ] || { echo "error: missing patch directory $PATCH_DIR" >&2; exit 1; }

for _req in patch make tar; do
    command -v "$_req" >/dev/null 2>&1 || { echo "error: required build tool '$_req' not found on PATH" >&2; exit 1; }
done

if [ -z "${CC:-}" ]; then
    for _cand in cc gcc clang; do
        if command -v "$_cand" >/dev/null 2>&1; then
            CC="$_cand"
            break
        fi
    done
fi
[ -n "${CC:-}" ] || { echo "error: no C compiler found (set CC to cc, gcc, or clang)" >&2; exit 1; }
command -v "$CC" >/dev/null 2>&1 || { echo "error: CC=$CC not found" >&2; exit 1; }

JOBS=$(detect_jobs)
[ -n "$PREFIX" ] || PREFIX="./gnu-ld-ecoff"
mkdir -p "$PREFIX"
PREFIX=$(resolve_dir "$PREFIX")

CLEAN_WORK=0
if [ -z "$WORK_DIR" ]; then
    WORK_DIR=$(mktemp -d "${TMPDIR:-/tmp}/gnu-ld-ecoff.XXXXXX")
    CLEAN_WORK=1
    trap 'rm -rf "$WORK_DIR"' EXIT
else
    mkdir -p "$WORK_DIR"
    WORK_DIR=$(resolve_dir "$WORK_DIR")
fi

SRC_DIR="$WORK_DIR/binutils-2.9.1"
rm -rf "$SRC_DIR" "$WORK_DIR/obj"

if [ -d "$INPUT" ]; then
    _in_dir=$(resolve_dir "$INPUT")
    cp -R "$_in_dir" "$SRC_DIR"
elif [ -f "$INPUT" ]; then
    case "$INPUT" in
        *.tar.bz2|*.tbz2)
            _got_sha=$(file_sha256 "$INPUT")
            if [ "$_got_sha" != "$UPSTREAM_BZ2_SHA256" ]; then
                echo "error: $INPUT sha256 mismatch: got $_got_sha, expected $UPSTREAM_BZ2_SHA256" >&2
                exit 1
            fi
            echo "Verified upstream binutils-2.9.1.tar.bz2 SHA-256."
            tar xjf "$INPUT" -C "$WORK_DIR"
            ;;
        *.tar.gz|*.tgz)
            echo "Note: strict archive SHA-256 verification applies to binutils-2.9.1.tar.bz2 ($UPSTREAM_BZ2_SHA256); unpacking $INPUT and checking patches cleanly."
            tar xzf "$INPUT" -C "$WORK_DIR"
            ;;
        *)
            echo "error: unsupported archive format '$INPUT' (expected .tar.bz2, .tar.gz, or unpacked directory)" >&2
            exit 1
            ;;
    esac
else
    echo "error: input not found: $INPUT" >&2
    exit 1
fi

[ -f "$SRC_DIR/bfd/ecoff.c" ] && [ -f "$SRC_DIR/ld/ldlang.c" ] || {
    echo "error: unpacked source at $SRC_DIR does not look like GNU binutils-2.9.1" >&2
    exit 1
}

for _patch in "$PATCH_DIR"/*.patch; do
    [ -f "$_patch" ] || continue
    echo "Applying $(basename "$_patch")..."
    patch -p1 -N -t -d "$SRC_DIR" < "$_patch"
done

UNAME_S=$(uname -s 2>/dev/null || echo unknown)
UNAME_M=$(uname -m 2>/dev/null || echo unknown)
EXE_EXT=""
if [ -z "${HOST_TRIPLE:-}" ]; then
    case "$UNAME_S" in
        Linux)
            case "$UNAME_M" in
                aarch64|arm64) HOST_TRIPLE="aarch64-unknown-linux-gnu" ;;
                *) HOST_TRIPLE="i386-pc-linux-gnu" ;;
            esac ;;
        Darwin)
            case "$UNAME_M" in
                aarch64|arm64) HOST_TRIPLE="aarch64-unknown-none" ;;
                *) HOST_TRIPLE="i386-unknown-none" ;;
            esac ;;
        MINGW*|MSYS*|CYGWIN*)
            HOST_TRIPLE="i386-pc-mingw32"
            EXE_EXT=".exe" ;;
        *)
            case "$UNAME_M" in
                aarch64|arm64) HOST_TRIPLE="aarch64-unknown-none" ;;
                *) HOST_TRIPLE="i386-unknown-none" ;;
            esac ;;
    esac
else
    case "$UNAME_S" in MINGW*|MSYS*|CYGWIN*) EXE_EXT=".exe" ;; esac
fi

# Keep period plain-char semantics and relax modern C99/C11 strictness for 1998 GNU C sources.
CFLAGS="-O2 -g0 -std=gnu89 -fcommon -fwrapv -fno-strict-aliasing -fsigned-char -w"
for _flag in \
    -fno-delete-null-pointer-checks \
    -Wno-error=implicit-function-declaration \
    -Wno-error=int-conversion \
    -Wno-error=incompatible-pointer-types \
    -Wno-error=incompatible-function-pointer-types \
    -Wno-error=implicit-int; do
    if printf 'int x;\n' | "$CC" -x c -c "$_flag" - -o /dev/null 2>/dev/null; then
        CFLAGS="$CFLAGS $_flag"
    fi
done

export CC CFLAGS LC_ALL=C
export LEX=flex YACC=bison
export ac_cv_prog_lex_root=lex.yy ac_cv_prog_lex_yytext_pointer=yes

mkdir -p "$WORK_DIR/obj"
echo "Configuring GNU binutils-2.9.1 (host=$HOST_TRIPLE, target=mipsel-unknown-ecoff)..."
(
    cd "$WORK_DIR/obj"
    "$SRC_DIR/configure" \
        --host="$HOST_TRIPLE" \
        --build="$HOST_TRIPLE" \
        --target=mipsel-unknown-ecoff \
        --enable-targets=mipsel-sony-lnews,mips-sgi-irix5 \
        --disable-nls \
        --disable-shared \
        --disable-gas \
        --disable-gprof \
        --disable-binutils \
        > "$WORK_DIR/configure.log" 2>&1 || {
            tail -n 40 "$WORK_DIR/configure.log" >&2
            echo "error: configure failed (log: $WORK_DIR/configure.log)" >&2
            exit 1
        }
    for _target in all-libiberty all-bfd all-opcodes all-ld; do
        echo "Building $_target (-j$JOBS)..."
        make -j"$JOBS" CFLAGS="$CFLAGS" MAKEINFO=true "$_target" > "$WORK_DIR/${_target}.log" 2>&1 || {
            tail -n 50 "$WORK_DIR/${_target}.log" >&2
            echo "error: make $_target failed (log: $WORK_DIR/${_target}.log)" >&2
            exit 1
        }
    done
)

BUILT_LD=""
for _cand in "$WORK_DIR/obj/ld/ld-new$EXE_EXT" "$WORK_DIR/obj/ld/ld-new" "$WORK_DIR/obj/ld/ld-new.exe"; do
    if [ -f "$_cand" ]; then
        BUILT_LD="$_cand"
        break
    fi
done
[ -n "$BUILT_LD" ] || { echo "error: built ld-new binary not found under $WORK_DIR/obj/ld" >&2; exit 1; }

mkdir -p "$PREFIX/bin"
OUT_BIN="$PREFIX/bin/mipsel-unknown-ecoff-ld$EXE_EXT"
cp "$BUILT_LD" "$OUT_BIN"
chmod 755 "$OUT_BIN"
if [ -d "$WORK_DIR/obj/ld/ldscripts" ]; then
    rm -rf "$PREFIX/bin/ldscripts"
    cp -R "$WORK_DIR/obj/ld/ldscripts" "$PREFIX/bin/ldscripts"
fi

echo "Installed patched GNU ld 2.9.1 (MIPS ECOFF, align4): $OUT_BIN"
echo "Run verification with:"
echo "  GNU_LD=\"$OUT_BIN\" sh build.sh ..."
echo "Or add \"$PREFIX/bin\" to PATH."
