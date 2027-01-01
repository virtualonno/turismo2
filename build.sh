#!/bin/sh
# Standalone POSIX verification build script generated from this repository's build tables.
set -eu
TARGET='gt2'; PRIMARY_KIT_VAR='PSYQ_4_4'
CONFIG_DIR='config/gt2'
BUILD_MODE='kit-libraries'
NEEDS_DOS=0
NEEDS_DIRECT_CC=0
NEEDS_GNU_AS=1
NEEDS_EXTERNAL_TOOLS=0
GNU_AS_VAR='GNU_AS_2_9_1'
NATIVE_OVERRIDE_VARS='CPP_2_8_1 CC1_2_8_1 CC1PLUS_2_8_1 CC1_2_95_2'
HAS_ASSETS=1; HAS_STATED=0; HAS_UNIT_RECIPES=1; COMMONS_ORDER=''
usage() {
    cat <<'EOF'
Usage: sh build.sh [--build-dir DIR] [--report DIR] [-j|--jobs N] [PROGRAM...]
Kits (psyq-4.4): PSYQ_4_4, PSYQ_4_6 | PSYQ_ROOTS / PSYQ_ROOTS_LINES
Host GNU tools: GNU_LD_2_9_1_ECOFF_ALIGN4 / GNU_LD (build: sh config/gt2/tools/build-gnu-ld-ecoff.sh), GNU_AS_2_9_1 / GNU_AS
Native open-source compiler overrides (optional; host binary, skips period .exe SHA-256): CPP_2_8_1, CC1_2_8_1, CC1PLUS_2_8_1, CC1_2_95_2
Host: HOST_CC (C99 compiler), JOBS (default: CPU count), WIN32_RUNNER
Retail executables: <PROGRAM>_EXE (see config/gt2/link/programs.tsv) or ORIG_DIR
EOF
}
export MSYS_NO_PATHCONV=1; export MSYS2_ARG_CONV_EXCL='*'
unset C_INCLUDE_PATH CPLUS_INCLUDE_PATH GCC_EXEC_PREFIX COMPILER_PATH SN_PATH PSYQ_PATH
IS_WINDOWS=0
case "$(uname -s 2>/dev/null || echo unknown)" in
    MINGW*|MSYS*|CYGWIN*) IS_WINDOWS=1 ;;
    *) [ "${OS:-}" = "Windows_NT" ] && IS_WINDOWS=1 ;;
esac

host_path() {
    if [ "$IS_WINDOWS" = "1" ] && command -v cygpath >/dev/null 2>&1; then
        cygpath -w "$1"
    else
        printf '%s\n' "$1"
    fi
}

# Resolve a directory to its physical absolute path with CDPATH suppressed so
# build, tool, header, and kit-library paths survive per-unit and link cwd changes.
resolve_physical_dir() (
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
tool_path() {
    if [ "$IS_WINDOWS" = "1" ] && command -v cygpath >/dev/null 2>&1; then
        cygpath -m "$1"
    else
        printf '%s\n' "$1"
    fi
}

ensure_host_tool() {
    _ht_src="$1" _ht_base="$2"
    _ht_exe="$_ht_base"
    [ "$IS_WINDOWS" = "1" ] && _ht_exe="${_ht_base}.exe"
    _ht_stamp="${_ht_exe}.sha256"
    _ht_sha=$(file_sha256 "$_ht_src")
    if [ -x "$_ht_exe" ] && [ -f "$_ht_stamp" ] && [ "$(cat "$_ht_stamp")" = "$_ht_sha" ]; then
        printf '%s\n' "$_ht_exe"
        return 0
    fi
    mkdir -p "$(dirname "$_ht_exe")"
    _ht_tsrc=$(tool_path "$_ht_src")
    _ht_tmp="${_ht_exe}.tmp$$"
    [ "$IS_WINDOWS" = "1" ] && _ht_tmp="${_ht_base}.tmp$$.exe"
    _ht_ttmp=$(tool_path "$_ht_tmp")
    _ht_ok=0
    _ht_pflag=""
    [ "$IS_WINDOWS" != "1" ] && _ht_pflag="-pthread"
    if [ -n "${HOST_CC:-}" ]; then
        # shellcheck disable=SC2086
        case "$HOST_CC" in
            *cl|*cl.exe|*CL|*CL.EXE)
                _ht_cdir="$(dirname "$_ht_exe")/cl.$$"
                mkdir -p "$_ht_cdir"
                (cd "$_ht_cdir" && $HOST_CC /nologo /O2 "/Fe:${_ht_ttmp}" "$_ht_tsrc" >&2) && _ht_ok=1
                rm -rf "$_ht_cdir"
                ;;
            *)
                _ht_hm=$($HOST_CC -dumpmachine 2>/dev/null || true)
                case "$_ht_hm" in *mingw*|*windows*) _ht_hp="" ;; *) _ht_hp="-pthread" ;; esac
                $HOST_CC -std=c99 -O2 -Wall -Wextra $_ht_hp "$_ht_tsrc" -o "$_ht_ttmp" >&2 && _ht_ok=1
                ;;
        esac
    else
        # On Windows prefer a native compiler (MinGW/Clang/Zig/cl) over
        # Cygwin/MSYS so the helper uses CreateProcess rather than emulated fork.
        for _ht_cand in cc gcc clang; do
            if command -v "$_ht_cand" >/dev/null 2>&1; then
                if [ "$IS_WINDOWS" = "1" ]; then
                    case "$("$_ht_cand" -dumpmachine 2>/dev/null || true)" in *cygwin*|*msys*) continue ;; esac
                fi
                if "$_ht_cand" -std=c99 -O2 -Wall -Wextra $_ht_pflag "$_ht_tsrc" -o "$_ht_ttmp" >&2; then
                    _ht_ok=1
                    break
                fi
            fi
        done
        if [ "$_ht_ok" = "0" ] && command -v zig >/dev/null 2>&1; then
            if zig cc -std=c99 -O2 -Wall -Wextra $_ht_pflag "$_ht_tsrc" -o "$_ht_ttmp" >&2; then
                _ht_ok=1
            fi
        fi
        if [ "$_ht_ok" = "0" ] && command -v cl >/dev/null 2>&1; then
            _ht_cdir="$(dirname "$_ht_exe")/cl.$$"
            mkdir -p "$_ht_cdir"
            if (cd "$_ht_cdir" && cl /nologo /O2 "/Fe:${_ht_ttmp}" "$_ht_tsrc" >&2); then
                _ht_ok=1
            fi
            rm -rf "$_ht_cdir"
        fi
        if [ "$_ht_ok" = "0" ] && [ "$IS_WINDOWS" = "1" ]; then
            for _ht_cand in cc gcc; do
                if command -v "$_ht_cand" >/dev/null 2>&1; then
                    if "$_ht_cand" -std=c99 -O2 -Wall -Wextra -pthread "$_ht_tsrc" -o "$_ht_ttmp" >&2; then
                        _ht_ok=1
                        break
                    fi
                fi
            done
        fi
    fi
    if [ "$_ht_ok" != "1" ] || [ ! -f "$_ht_tmp" ]; then
        rm -f "$_ht_tmp"
        echo "error: failed to compile $_ht_src (set HOST_CC to a C99 compiler such as cc, gcc, clang, 'zig cc', or cl)" >&2
        return 1
    fi
    mv "$_ht_tmp" "$_ht_exe"
    printf '%s\n' "$_ht_sha" > "$_ht_stamp"
    printf '%s\n' "$_ht_exe"
}
resolve_native_override() {
    _ov_var="$1" _ov_val="$2"
    if [ -f "$_ov_val" ]; then
        case "$_ov_val" in
            *.exe|*.EXE) ;;
            *) [ -x "$_ov_val" ] || { echo "error: $_ov_var is not executable: $_ov_val" >&2; return 1; } ;;
        esac
        _ov_dir=$(resolve_physical_dir "$(dirname "$_ov_val")" 2>/dev/null) || { echo "error: $_ov_var invalid path: $_ov_val" >&2; return 1; }
        printf '%s/%s\n' "$_ov_dir" "$(basename "$_ov_val")"
        return 0
    elif command -v "$_ov_val" >/dev/null 2>&1; then
        command -v "$_ov_val"
        return 0
    fi
    echo "error: $_ov_var does not name an executable binary: $_ov_val" >&2
    return 1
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

run_parallel_jobs() {
    _rp_max="$1" _rp_list="$2" _rp_fn="$3"
    case "$_rp_max" in
        ''|*[!0-9]*) _rp_max=1 ;;
    esac
    [ "$_rp_max" -ge 1 ] || _rp_max=1
    if [ "$_rp_max" -eq 1 ]; then
        while IFS= read -r _rp_item; do
            [ -n "$_rp_item" ] || continue
            "$_rp_fn" "$_rp_item" || return $?
        done < "$_rp_list"
        return 0
    fi
    _rp_pids="" _rp_count=0 _rp_fail=0
    while IFS= read -r _rp_item; do
        [ -n "$_rp_item" ] || continue
        ( "$_rp_fn" "$_rp_item" ) &
        _rp_pids="${_rp_pids:+$_rp_pids }$!"
        _rp_count=$((_rp_count + 1))
        if [ "$_rp_count" -ge "$_rp_max" ]; then
            _rp_head="${_rp_pids%% *}"
            if [ "$_rp_head" = "$_rp_pids" ]; then
                _rp_pids=""
            else
                _rp_pids="${_rp_pids#* }"
            fi
            _rp_count=$((_rp_count - 1))
            wait "$_rp_head" || _rp_fail=1
            if [ "$_rp_fail" != "0" ]; then
                for _rp_rest in $_rp_pids; do wait "$_rp_rest" || true; done
                return 1
            fi
        fi
    done < "$_rp_list"
    for _rp_rest in $_rp_pids; do
        wait "$_rp_rest" || _rp_fail=1
    done
    [ "$_rp_fail" = "0" ]
}
TAB=$(printf '\t'); CR=$(printf '\r')
run_win32() { if [ -n "${WIN32_RUNNER:-}" ]; then $WIN32_RUNNER "$@"; elif [ "$IS_WINDOWS" = "1" ]; then "$@"; else echo "error: Win32 tool requires WIN32_RUNNER on this host" >&2; exit 1; fi; }
run_host() {
    case "$1" in
        *.exe|*.EXE) if [ "$IS_WINDOWS" = "1" ]; then "$@"; else run_win32 "$@"; fi ;;
        *) "$@" ;;
    esac
}
run_tool() { _os="$1"; shift; if [ "$_os" = "host" ]; then run_host "$@"; else run_win32 "$@"; fi; }
str_sha256() {
    if command -v sha256sum >/dev/null 2>&1; then _sh_h=$(sha256sum)
    elif command -v shasum >/dev/null 2>&1; then _sh_h=$(shasum -a 256)
    else echo "error: sha256sum or shasum is required" >&2; exit 1; fi
    printf '%s\n' "${_sh_h%% *}"
}
cache_get() {
    [ -f "${1}.obj" ] && [ -f "${1}.meta" ] || return 1
    cp "${1}.obj" "$2" 2>/dev/null && cp "${1}.meta" "${2}.meta" 2>/dev/null
}
cache_put() {
    _cp_base="$1" _cp_wid="$2" _cp_obj="$3" _cp_meta="$4"
    [ -f "${_cp_base}.obj" ] && [ -f "${_cp_base}.meta" ] && return 0
    if cp "$_cp_obj" "${_cp_base}.obj.tmp.$$.${_cp_wid}" 2>/dev/null && \
       cp "$_cp_meta" "${_cp_base}.meta.tmp.$$.${_cp_wid}" 2>/dev/null && \
       mv -f "${_cp_base}.meta.tmp.$$.${_cp_wid}" "${_cp_base}.meta" 2>/dev/null && \
       mv -f "${_cp_base}.obj.tmp.$$.${_cp_wid}" "${_cp_base}.obj" 2>/dev/null; then
        return 0
    fi
    rm -f "${_cp_base}.obj.tmp.$$.${_cp_wid}" "${_cp_base}.meta.tmp.$$.${_cp_wid}" 2>/dev/null || true
    return 0
}
BUILD_DIR="${BUILD_DIR:-}" REPORT_DIR="" WANT_BUILDS=""
while [ "$#" -gt 0 ]; do
    case "$1" in
        -h|--help) usage; exit 0 ;;
        --build-dir) BUILD_DIR="$2"; shift 2 ;; --build-dir=*) BUILD_DIR="${1#*=}"; shift ;;
        --report) REPORT_DIR="$2"; shift 2 ;; --report=*) REPORT_DIR="${1#*=}"; shift ;;
        --jobs|-j) JOBS="$2"; shift 2 ;; --jobs=*) JOBS="${1#*=}"; shift ;; -j*) JOBS="${1#-j}"; shift ;;
        -*) echo "error: unknown option $1" >&2; usage >&2; exit 2 ;;
        *) WANT_BUILDS="$WANT_BUILDS $1"; shift ;;
    esac
done
ROOT="$(resolve_physical_dir .)"; [ -n "$BUILD_DIR" ] || BUILD_DIR="$ROOT/build-verify"
case "$BUILD_DIR" in -*) BUILD_DIR="./$BUILD_DIR" ;; esac
mkdir -p "$BUILD_DIR/tmp" "$BUILD_DIR/gen" "$BUILD_DIR/work" "$BUILD_DIR/out" "$BUILD_DIR/libobjs" "$BUILD_DIR/tool" "$BUILD_DIR/objcache"
JOBS="$(detect_jobs)"
BUILD_DIR="$(resolve_physical_dir "$BUILD_DIR")"; export TMPDIR="$(host_path "$BUILD_DIR/tmp")"
RUN_CACHE="$BUILD_DIR/tmp/run_$$"; rm -rf "$RUN_CACHE"; mkdir -p "$RUN_CACHE"; trap 'rm -rf "$RUN_CACHE"' EXIT
GEN_EPOCH=0; GEN_SIG=""
kit_root_lines() {
    _last="$1"; shift; if [ "$#" -gt 0 ]; then printf '%s\n' "$@"; fi
    if [ -n "${PSYQ_ROOTS_LINES:-}" ]; then printf '%s\n' "$PSYQ_ROOTS_LINES"; else for _extra in ${PSYQ_ROOTS:-}; do printf '%s\n' "$_extra"; done; fi
    if [ -n "$_last" ]; then printf '%s\n' "$_last"; fi
}
find_tool() {
    _fname="$1" _want="$2" _kvar="$3"; shift 3; _listf="$BUILD_DIR/tmp/find_tool.list" _wrong=""
    while IFS= read -r _dir; do
        [ -n "$_dir" ] || continue
        if [ -f "$_dir" ]; then
            _pdir=$(resolve_physical_dir "$(dirname "$_dir")" 2>/dev/null) || continue
            _cand="$_pdir/$(basename "$_dir")"; _got=$(file_sha256 "$_cand")
            if [ "$_got" = "$_want" ]; then printf '%s\n' "$_cand"; return 0; fi; _wrong="$_wrong $_cand($_got)"; continue
        fi
        [ -d "$_dir" ] || continue; _dir=$(resolve_physical_dir "$_dir" 2>/dev/null) || continue
        find "$_dir" -type f -iname "$_fname" 2>/dev/null > "$_listf" || true
        while IFS= read -r _cand; do
            [ -n "$_cand" ] || continue; _got=$(file_sha256 "$_cand")
            if [ "$_got" = "$_want" ]; then printf '%s\n' "$_cand"; return 0; fi; _wrong="$_wrong $_cand($_got)"
        done < "$_listf"
    done <<KIT_ROOT_LINES
$(kit_root_lines "" "$@")
KIT_ROOT_LINES
    if [ -n "$_wrong" ]; then echo "error: $_fname expected sha256 $_want (set $_kvar), found:$_wrong" >&2
    else echo "error: $_fname (sha256 $_want) not found (set $_kvar, PSYQ_ROOTS_LINES or PSYQ_ROOTS)" >&2; fi; return 1
}
find_host_gnu_tool() {
    _label="$1" _kvar="$2" _avar="$3" _names="$4" _pnames="$5" _hint="$6"; shift 6
    _listf="$BUILD_DIR/tmp/find_gnu.list"
    for _val in "$@"; do
        [ -n "$_val" ] || continue
        if [ -f "$_val" ]; then
            _pdir=$(resolve_physical_dir "$(dirname "$_val")" 2>/dev/null) || continue
            printf '%s/%s\n' "$_pdir" "$(basename "$_val")"; return 0
        fi
        if [ -d "$_val" ]; then
            _dir=$(resolve_physical_dir "$_val" 2>/dev/null) || continue
            for _n in $_names; do
                for _sub in "" "/bin"; do
                    _cand="$_dir$_sub/$_n"
                    if [ -f "$_cand" ]; then
                        case "$_cand" in
                            *.exe|*.EXE) printf '%s\n' "$_cand"; return 0 ;;
                            *) [ -x "$_cand" ] && { printf '%s\n' "$_cand"; return 0; } ;;
                        esac
                    fi
                done
            done
            for _n in $_names; do
                find "$_dir" -type f -iname "$_n" 2>/dev/null > "$_listf" || true
                while IFS= read -r _cand; do
                    [ -n "$_cand" ] || continue
                    case "$_cand" in
                        *.exe|*.EXE) printf '%s\n' "$_cand"; return 0 ;;
                        *) [ -x "$_cand" ] && { printf '%s\n' "$_cand"; return 0; } ;;
                    esac
                done < "$_listf"
            done
        elif command -v "$_val" >/dev/null 2>&1; then
            command -v "$_val"; return 0
        fi
    done
    for _pn in $_pnames; do
        if command -v "$_pn" >/dev/null 2>&1; then
            command -v "$_pn"; return 0
        fi
    done
    while IFS= read -r _dir; do
        [ -n "$_dir" ] && [ -d "$_dir" ] || continue
        _dir=$(resolve_physical_dir "$_dir" 2>/dev/null) || continue
        for _n in $_names; do
            find "$_dir" -type f -iname "$_n" 2>/dev/null > "$_listf" || true
            while IFS= read -r _cand; do
                [ -n "$_cand" ] || continue
                case "$_cand" in
                    *.exe|*.EXE) printf '%s\n' "$_cand"; return 0 ;;
                    *) [ -x "$_cand" ] && { printf '%s\n' "$_cand"; return 0; } ;;
                esac
            done < "$_listf"
        done
    done <<KIT_ROOT_LINES
$(kit_root_lines "")
KIT_ROOT_LINES
    if [ -n "$_hint" ]; then
        echo "error: $_label not found (set $_kvar or $_avar, put $_pnames on PATH, or build from upstream GNU binutils via: sh $_hint)" >&2
    else
        echo "error: $_label not found (set $_kvar or $_avar, or put $_pnames on PATH)" >&2
    fi
    return 1
}
TOOL_ERR=0
if [ -n "${CPP_2_8_1:-}" ]; then
    TOOL_CPP_0=$(resolve_native_override CPP_2_8_1 "$CPP_2_8_1") && TOOLOS_CPP_0=host || TOOL_ERR=1
else
    TOOL_CPP_0=$(find_tool 'CPPPSX.EXE' 'ba19129fc31a1ea8f2c4dba9301b87dc76ee27650ed246dcf5037205e700643f' PSYQ_4_4 "${PSYQ_4_4:-}") || TOOL_ERR=1
    TOOLOS_CPP_0=win32
fi
TOOL_ASMPSX_1=$(find_tool 'ASMPSX.EXE' 'c4d686bd6ec9035b3b2295429e765f90b3d997a7f2666790008676ce4d0e85fa' PSYQ_4_4 "${PSYQ_4_4:-}") || TOOL_ERR=1
TOOLOS_ASMPSX_1=win32
TOOL_LINK_2=$(find_host_gnu_tool 'gnu-ld-2.9.1-ecoff-align4' GNU_LD_2_9_1_ECOFF_ALIGN4 GNU_LD 'mipsel-unknown-ecoff-ld mipsel-unknown-ecoff-ld.exe mipsel-sony-ecoff-ld mipsel-sony-ecoff-ld.exe ld ld.exe' 'mipsel-unknown-ecoff-ld mipsel-sony-ecoff-ld' 'config/gt2/tools/build-gnu-ld-ecoff.sh' "${GNU_LD_2_9_1_ECOFF_ALIGN4:-}" "${GNU_LD:-}") || TOOL_ERR=1
TOOLOS_LINK_2=host
if [ -n "${CC1_2_8_1:-}" ]; then
    TOOL_CC1_3=$(resolve_native_override CC1_2_8_1 "$CC1_2_8_1") && TOOLOS_CC1_3=host || TOOL_ERR=1
else
    TOOL_CC1_3=$(find_tool 'CC1PSX.EXE' '26eb8259fa3e077d1980eb1e0c942006752135953dd03173200bf99ef6f5b6c9' PSYQ_4_4 "${PSYQ_4_4:-}") || TOOL_ERR=1
    TOOLOS_CC1_3=win32
fi
if [ -n "${CC1PLUS_2_8_1:-}" ]; then
    TOOL_CC1PLUS_4=$(resolve_native_override CC1PLUS_2_8_1 "$CC1PLUS_2_8_1") && TOOLOS_CC1PLUS_4=host || TOOL_ERR=1
else
    TOOL_CC1PLUS_4=$(find_tool 'CC1PLPSX.EXE' '70319c94de27924f5720af361afd2aa7e6de051a7718e0c1a7f07b57fa92109c' PSYQ_4_4 "${PSYQ_4_4:-}") || TOOL_ERR=1
    TOOLOS_CC1PLUS_4=win32
fi
if [ -n "${CC1_2_95_2:-}" ]; then
    TOOL_CC1_5=$(resolve_native_override CC1_2_95_2 "$CC1_2_95_2") && TOOLOS_CC1_5=host || TOOL_ERR=1
else
    TOOL_CC1_5=$(find_tool 'CC1PSX.EXE' '0755e509f148b6018e97e89e798493af37c290a44fc97ecd1ec661182ed56e65' PSYQ_4_6 "${PSYQ_4_6:-}") || TOOL_ERR=1
    TOOLOS_CC1_5=win32
fi
T_GNU_AS=$(find_host_gnu_tool 'gnu-as-2.9.1' GNU_AS_2_9_1 GNU_AS 'mipsel-unknown-elf-as mipsel-unknown-elf-as.exe mipsel-unknown-ecoff-as mipsel-unknown-ecoff-as.exe as as.exe' 'mipsel-unknown-elf-as mipsel-unknown-ecoff-as' '' "${GNU_AS_2_9_1:-}" "${GNU_AS:-}") || TOOL_ERR=1
[ "$TOOL_ERR" = "0" ] || { echo "error: one or more required tools are missing or mismatched" >&2; exit 1; }
T_CPP="$TOOL_CPP_0"; T_CPP_OS="$TOOLOS_CPP_0"; T_DMPSX=""; T_DMPSX_OS=""; T_LINK="$TOOL_LINK_2"; T_LINK_OS="$TOOLOS_LINK_2"
T_ASMPSX="$TOOL_ASMPSX_1"
eval "PRIMARY_KIT=\${PSYQ_4_4:-}"; INCLUDE_KIT="${PSYQ_4_6:-}"
find_sdk_subdir() {
    _sd_subs="$1"; shift
    while IFS= read -r _root; do
        [ -n "$_root" ] && [ -d "$_root" ] || continue; _root=$(resolve_physical_dir "$_root" 2>/dev/null) || continue
        for _sub in $_sd_subs; do if [ -d "$_root/$_sub" ] && resolve_physical_dir "$_root/$_sub" 2>/dev/null; then return 0; fi; done
    done <<KIT_ROOT_LINES
$(kit_root_lines "" "$@")
KIT_ROOT_LINES
    return 1
}
SDK_INC=$(find_sdk_subdir "PSX/INCLUDE psx/include INCLUDE include" "$INCLUDE_KIT" "$PRIMARY_KIT") || { echo "error: PSX/INCLUDE not found ($PRIMARY_KIT_VAR)" >&2; exit 1; }
HDR_ERR=0
while read -r _hsha _hrel; do
    [ -n "$_hsha" ] || continue; _hfile="$SDK_INC/$_hrel"; [ -f "$_hfile" ] || _hfile="$SDK_INC/$(printf '%s' "$_hrel" | tr '[:upper:]' '[:lower:]')"
    if [ ! -f "$_hfile" ]; then echo "error: missing SDK header $_hrel in $SDK_INC" >&2; HDR_ERR=1; continue; fi
    _got=$(file_sha256 "$_hfile"); [ "$_got" = "$_hsha" ] || { echo "error: SDK header $_hrel sha256 $_got != $_hsha" >&2; HDR_ERR=1; }
done < "$ROOT/$CONFIG_DIR/headers.sha256"
[ "$HDR_ERR" = "0" ] || exit 1; echo "Verified tools and SDK headers."
SDK_LIB=$(find_sdk_subdir "PSX/LIB psx/lib LIB lib" "$PRIMARY_KIT") || { echo "error: PSX/LIB not found ($PRIMARY_KIT_VAR)" >&2; exit 1; }
find_kit_lib() {
    _cand="$SDK_LIB/$1"; [ -f "$_cand" ] || _cand="$SDK_LIB/$(printf '%s' "$1" | tr '[:upper:]' '[:lower:]')"
    [ -f "$_cand" ] || { echo "error: missing kit library $1 in $SDK_LIB" >&2; return 1; }
    _got=$(file_sha256 "$_cand"); [ "$_got" = "$2" ] || { echo "error: kit library $1 sha256 $_got != $2" >&2; return 1; }; printf '%s\n' "$_cand"
}
BUILD_TOOL=$(ensure_host_tool "$ROOT/$CONFIG_DIR/build_tool.c" "$BUILD_DIR/tool/build_tool")
OBJCACHE_VER="v1:$(cat "${BUILD_TOOL}.sha256")"
inspect_sn_obj() { "$BUILD_TOOL" inspect-sn-obj "$(tool_path "$1")"; }
pack_lib_fast() { "$BUILD_TOOL" pack-sn-lib "$(tool_path "$1")" "$2" "$(tool_path "$3")"; }
ecoff_to_exe() { "$BUILD_TOOL" ecoff-to-exe "$(tool_path "$1")" "$(tool_path "$2")" "$3" "${4:-psx-exe}"; }
gnu_stage_group_archive() { "$BUILD_TOOL" stage-group-archive "$(tool_path "$1")" "$(tool_path "$2")" "$3"; }
materialize_assets() {
    _prog="$1" _exe="$2" _fmt="${3:-psx-exe}" _load="${4:-0}"
    [ -f "$ROOT/$CONFIG_DIR/assets.tsv" ] || return 0
    awk -F '\t' -v p="$_prog" '!/^#/ && $1!="include" && NF>=10 && $4==p { gsub(/\r/, ""); print $1 "\t" $5 "\t" $6 "\t" $8 "\t" $10 }' "$ROOT/$CONFIG_DIR/assets.tsv" > "$BUILD_DIR/tmp/assets.list"
    while IFS="$TAB" read -r _inc _addr _sz _asha _layout; do
        [ -n "$_inc" ] || continue; mkdir -p "$BUILD_DIR/gen/$(dirname "$_inc")"
        "$BUILD_TOOL" extract-ps1-asset "$(tool_path "$_exe")" "$_fmt" "${_load:-0}" "$_addr" "$_sz" "$_asha" "$_layout" "$(tool_path "$BUILD_DIR/gen/$_inc")"
    done < "$BUILD_DIR/tmp/assets.list"
    _ma_sig=$(file_sha256 "$BUILD_DIR/tmp/assets.list")
    if [ "$_ma_sig" != "$GEN_SIG" ]; then GEN_EPOCH=$((GEN_EPOCH + 1)); GEN_SIG="$_ma_sig"; fi
}
gnu_input_lists() {
    awk -F '\t' 'NR>1 && $1=="obj" { gsub(/\r/, ""); print $4 }' "$ROOT/$CONFIG_DIR/link/$1.inputs.tsv" > "$2/includes.list"
    awk -F '\t' 'NR>1 && $1=="lib" { gsub(/\r/, ""); print $4 }' "$ROOT/$CONFIG_DIR/link/$1.inputs.tsv" > "$2/inclibs.list"
}
gnu_link() {
    _g_os="$1" _g_ld="$2" _g_prog="$3" _g_tsv="$ROOT/$CONFIG_DIR/link/${3}.gnu.tsv" _g_in="$ROOT/$CONFIG_DIR/link/${3}.inputs.tsv" _g_argv=""
    _g_flags=$(awk -F '\t' '$1=="flags" { gsub(/\r/, ""); print $2; exit }' "$_g_tsv")
    _g_groups=$(awk -F '\t' '$1=="groups" { gsub(/\r/, ""); print $2; exit }' "$_g_tsv")
    if [ -f "$ROOT/$CONFIG_DIR/link/${_g_prog}.ld" ]; then cp "$ROOT/$CONFIG_DIR/link/${_g_prog}.ld" layout.ld; fi
    while IFS="$TAB" read -r _gi_kind _gi_grp _gi_idx _gi_path; do
        case "$_gi_kind" in ''|kind) continue ;; esac
        if [ "${_g_groups:-1}" -ge 2 ]; then
            if [ "$_gi_kind" = "obj" ]; then mv "o${_gi_idx}.obj" "g${_gi_grp}_o${_gi_idx}.obj"; _g_argv="$_g_argv g${_gi_grp}_o${_gi_idx}.obj"
            else gnu_stage_group_archive "l${_gi_idx}.a" "g${_gi_grp}_l${_gi_idx}.a" "$_gi_grp" || return 1; _g_argv="$_g_argv g${_gi_grp}_l${_gi_idx}.a"; fi
        elif [ "$_gi_kind" = "obj" ]; then _g_argv="$_g_argv o${_gi_idx}.obj"
        else _g_argv="$_g_argv l${_gi_idx}.a"; fi
    done < "$_g_in"
    eval "set -- $_g_flags -Map out.map -o out.ecoff $_g_argv"; run_tool "$_g_os" "$_g_ld" "$@"
}
H_GEN="$(host_path "$BUILD_DIR/gen")"; H_SDK="$(host_path "$SDK_INC")"
compile_c() {
    _src="$1" _out="$2" _cc1="$3" _cc1os="$4" _cflags="$5" _as="$6" _asos="$7" _div="$8" _pflag="$9"
    shift 9; _def="$1" _hinc="$2" _w="$3"; _wid="${_w##*/}"
    _lang="-lang-c" _input="in.i" _pp="-D__GNUC__=2 -Dmips -D__mips__ -D__mips -Dpsx -D__psx__ -D__psx -D_PSYQ -D__EXTENSIONS__ -D_MIPSEL -D__CHAR_UNSIGNED__ -D_LANGUAGE_C -DLANGUAGE_C"
    if [ "${4:-c}" = "cxx" ]; then _lang="-lang-c++"; _input="unit.ii"; _pp="$R_CXX_PP"; fi
    _cc1_k="$_cc1" _as_k="$_as"
    _rkey=$(printf '%s\n' "c" "$_src" "$_cc1_k" "$_cc1os" "$_cflags" "$_as_k" "$_asos" "$_div" "$_pflag" "$_def" "$_hinc" "$_lang" "$_pp" "${T_CPP:-}" "${T_CPP_OS:-}" "${T_DMPSX:-}" "${T_DMPSX_OS:-}" "${R_ASFLAGS:-}" "${T_GNU_AS:-${GNU_AS:-}}" "${GEN_EPOCH:-0}" | str_sha256)
    if cache_get "$RUN_CACHE/r_${_rkey}" "$_out"; then return 0; fi
    rm -rf "$_w" && mkdir -p "$_w"; _sdir="$(host_path "$(dirname "$_src")")"
    _gflag=""; for _cf in $_cflags; do case "$_cf" in -G[0-9]*) case "${_cf#-G}" in *[!0-9]*) ;; *) _gflag="$_cf" ;; esac ;; esac; done
    _opt_def=""; case " $_cflags " in *" -O0 "*) ;; *) _opt_def="-D__OPTIMIZE__" ;; esac
    [ "${4:-c}" != "cxx" ] || _opt_def=""
    _dflag=""; [ "$_def" = "-" ] || for _d in $_def; do _dflag="$_dflag -D$_d"; done
    _divflag=""; [ "$_div" = "no" ] && _divflag="-0"; _as_p=""; [ "$_pflag" = "yes" ] && _as_p="-P"
    (
        cd "$_w"; _hw="$(host_path "$_w")"; export TMPDIR="$_hw" TMP="$_hw" TEMP="$_hw"
        run_tool "$T_CPP_OS" "$T_CPP" -undef "$_lang" $_pp $_opt_def $_dflag "-I${_sdir}/" "-I${_hinc}/" "-I${H_GEN}/" "-I${H_SDK}/" "$(host_path "$_src")" "$_input"
        _isha=$(file_sha256 "$_input")
        _pkey=$(printf '%s\n' "c" "${OBJCACHE_VER:-v1}" "$_isha" "$_cc1_k" "$_cc1os" "$_cflags" "$_as_k" "$_asos" "$_div" "$_pflag" "$_lang" "${T_DMPSX:-}" "${T_DMPSX_OS:-}" "${R_ASFLAGS:-}" "${T_GNU_AS:-${GNU_AS:-}}" | str_sha256)
        _pbase="$BUILD_DIR/objcache/p_${_pkey}"
        if cache_get "$_pbase" "$_out"; then
            cache_put "$RUN_CACHE/r_${_rkey}" "$_wid" "$_out" "${_out}.meta"
            exit 0
        fi
        run_tool "$_cc1os" "$_cc1" -quiet $_cflags "$_input" -o "in.s"
        if [ "$_asos" = "gnu-as" ]; then run_tool host "$T_GNU_AS" -EL -mips1 $_gflag ${R_ASFLAGS:-} "in.s" -o "out.obj"; : > "out.meta"; cache_put "$_pbase" "$_wid" "out.obj" "out.meta"; cache_put "$RUN_CACHE/r_${_rkey}" "$_wid" "out.obj" "out.meta"; cp "out.obj" "$_out"; cp "out.meta" "${_out}.meta"; exit 0; fi
        echo "error: unsupported assembler $_asos" >&2; exit 1
    )
}
assemble_s() {
    _src="$1" _out="$2" _as="$3" _asos="$4" _cflags="$5" _div="$6" _pflag="$7" _def="$8" _hinc="$9"; shift 9; _w="$1"; _wid="${_w##*/}"
    _as_k="$_as"
    _rkey=$(printf '%s\n' "s" "$_src" "$_as_k" "$_asos" "$_cflags" "$_div" "$_pflag" "$_def" "$_hinc" "${T_CPP:-}" "${T_CPP_OS:-}" "${T_ASMPSX:-}" "${T_DMPSX:-}" "${T_DMPSX_OS:-}" "${R_ASFLAGS:-}" "${T_GNU_AS:-${GNU_AS:-}}" "${GEN_EPOCH:-0}" | str_sha256)
    if cache_get "$RUN_CACHE/r_${_rkey}" "$_out"; then return 0; fi
    rm -rf "$_w" && mkdir -p "$_w"; _sdir="$(host_path "$(dirname "$_src")")"
    _gflag=""; for _cf in $_cflags; do case "$_cf" in -G[0-9]*) case "${_cf#-G}" in *[!0-9]*) ;; *) _gflag="$_cf" ;; esac ;; esac; done
    _opt_def=""; case " $_cflags " in *" -O0 "*) ;; *) _opt_def="-D__OPTIMIZE__" ;; esac
    _divflag=""; [ "$_div" = "no" ] && _divflag="-0"; _as_p=""; [ "$_pflag" = "yes" ] && _as_p="-P"
    (
        cd "$_w"; _hw="$(host_path "$_w")"; export TMPDIR="$_hw" TMP="$_hw" TEMP="$_hw"
        cp "$_src" "raw.s"; _in="raw.s"
        if grep -Eq '^[[:space:]]*#[[:space:]]*(include|define|undef|if|ifdef|ifndef|elif|else|endif)\b' "raw.s"; then
            _dflag=""; [ "$_def" = "-" ] || for _d in $_def; do _dflag="$_dflag -D$_d"; done
            run_tool "$T_CPP_OS" "$T_CPP" -undef -lang-asm -traditional -P -D__GNUC__=2 -Dmips -D__mips__ -D__mips -Dpsx -D__psx__ -D__psx -D_PSYQ -D__EXTENSIONS__ -D_MIPSEL -D__CHAR_UNSIGNED__ -D_LANGUAGE_ASSEMBLY -DLANGUAGE_ASSEMBLY $_opt_def $_dflag "-I${_sdir}/" "-I${_hinc}/" "-I${H_GEN}/" "-I${H_SDK}/" "raw.s" "pp.s"
            _in="pp.s"
        fi
        _use_asmpsx=0; _eflag=""; _raw_inc=0; _inc_ctx=""; _pdir="$BUILD_DIR/objcache"
        if [ -n "$T_ASMPSX" ] && ! grep -Eiq '^[[:space:]]*\.globl\b' "$_in"; then
            _use_asmpsx=1
            [ "$_def" = "-" ] || for _d in $_def; do case "$_d" in *=*) _eflag="${_eflag:+$_eflag }/e $_d" ;; *) _eflag="${_eflag:+$_eflag }/e ${_d}=1" ;; esac; done
            if grep -Eiq '^[[:space:]]*#?[[:space:]]*include\b' "raw.s"; then _raw_inc=1; _inc_ctx="$_sdir|$_hinc|$_def"; fi
        fi
        if grep -Eiq '(^|[[:space:]:])\.?(include|incbin)([^[:alnum:]_]|$)' "$_in"; then
            _inc_ctx="$_sdir|$_hinc|$_def|${GEN_EPOCH:-0}"
            _pdir="$RUN_CACHE"
        fi
        _isha=$(file_sha256 "$_in")
        _pkey=$(printf '%s\n' "s" "${OBJCACHE_VER:-v1}" "$_isha" "$_as_k" "$_asos" "$_gflag" "$_div" "$_pflag" "$_use_asmpsx" "$_eflag" "$_raw_inc" "$_inc_ctx" "${T_ASMPSX:-}" "${T_DMPSX:-}" "${T_DMPSX_OS:-}" "${R_ASFLAGS:-}" "${T_GNU_AS:-${GNU_AS:-}}" | str_sha256)
        _pbase="$_pdir/p_${_pkey}"
        if cache_get "$_pbase" "$_out"; then
            cache_put "$RUN_CACHE/r_${_rkey}" "$_wid" "$_out" "${_out}.meta"
            exit 0
        fi
        if [ "$_use_asmpsx" = "0" ]; then
            if [ "$_asos" = "gnu-as" ]; then run_tool host "$T_GNU_AS" -EL -mips1 $_gflag ${R_ASFLAGS:-} "$_in" -o "out.obj"; : > "out.meta"; cache_put "$_pbase" "$_wid" "out.obj" "out.meta"; cache_put "$RUN_CACHE/r_${_rkey}" "$_wid" "out.obj" "out.meta"; cp "out.obj" "$_out"; cp "out.meta" "${_out}.meta"; exit 0; fi
        fi
        if [ "$_use_asmpsx" = "0" ]; then
            run_tool "$_asos" "$_as" -q $_as_p $_gflag $_divflag "$_in" -o "out.obj"; inspect_sn_obj "out.obj" > "out.meta"
        else
            printf '/l /q %s /j %s /j %s /j %s /j %s %s,out.obj\r\n' "$_eflag" "$_sdir" "$_hinc" "$H_GEN" "$H_SDK" "$_in" > "asmpsx.rsp"
            run_win32 "$T_ASMPSX" "@asmpsx.rsp"; inspect_sn_obj "out.obj" > "out.meta"
        fi
        cache_put "$_pbase" "$_wid" "out.obj" "out.meta"
        cache_put "$RUN_CACHE/r_${_rkey}" "$_wid" "out.obj" "out.meta"
        cp "out.obj" "$_out"; cp "out.meta" "${_out}.meta"
    )
}
set_recipe_var() { case "$2" in TOOL:*) eval "$1=\"\$TOOL_${2#TOOL:}\"" ;; TOOLOS:*) eval "$1=\"\$TOOLOS_${2#TOOLOS:}\"" ;; ENV:*) eval "$1=\${2#ENV:}" ;; LIT:*) eval "$1=\${2#LIT:}" ;; -) eval "$1=''" ;; *) eval "$1=\$2" ;; esac; }
lookup_recipe() {
    _lr_scope="$1" _lr_key="$2" _lr_glob="${3:-0}"
    while IFS="$TAB" read -r _r_sc _r_pat _r_cc _r_ccos _r_cf _r_as _r_asos _r_div _r_pf _r_asf _r_cxx _r_cxxos _r_cxxf _r_cxxpp; do
        [ "$_r_sc" = "$_lr_scope" ] || continue; _r_cxxpp="${_r_cxxpp%"$CR"}" _lr_hit=0
        if [ "$_lr_glob" = "1" ]; then case "$_r_pat" in *'*'*|*'?'*|*'['*) case "$_lr_key" in $_r_pat) _lr_hit=1 ;; esac ;; *) if [ "$_lr_key" = "$_r_pat" ]; then _lr_hit=1; fi ;; esac
        elif [ "$_lr_key" = "$_r_pat" ]; then _lr_hit=1; fi
        if [ "$_lr_hit" = "1" ]; then
            set_recipe_var R_CC1 "$_r_cc"; set_recipe_var R_CC1OS "$_r_ccos"; set_recipe_var R_CFLAGS "$_r_cf"; set_recipe_var R_AS "$_r_as"; set_recipe_var R_ASOS "$_r_asos"; R_DIV="$_r_div"; R_PFLAG="$_r_pf"
            set_recipe_var R_ASFLAGS "$_r_asf"; set_recipe_var R_CXX "$_r_cxx"; set_recipe_var R_CXXOS "$_r_cxxos"; set_recipe_var R_CXX_FLAGS "$_r_cxxf"; set_recipe_var R_CXX_PP "$_r_cxxpp"; return 0
        fi
    done < "$ROOT/$CONFIG_DIR/link/recipes.tsv"
    return 1
}
select_program_recipe() { lookup_recipe program "$1" 0 || lookup_recipe default '*' 0; }
select_unit_recipe() { lookup_recipe unit "$2" 1 || select_program_recipe "$1"; }
select_library_recipe() { lookup_recipe module "${1}:${2}" 0 || lookup_recipe library "$1" 0 || { echo "error: no compiled library recipe for $1" >&2; exit 1; }; }
H_LIB_INC="$(host_path "$ROOT/include")"
compile_lib_member() (
    _u_idx="${1%%"$TAB"*}" _mobj="${1#*"$TAB"}"; _mobj="${_mobj%"$CR"}" _stem="${_mobj%.obj}"
    _mname=$(basename "$_stem") _flat=$(printf '%s' "$_stem" | tr '/\\' '__') _ldir="$_cur_lib_dir"
    _dst="$BUILD_DIR/libobjs/${_cur_lib}_${_flat}.obj" _wdir="$BUILD_DIR/work/lib_${_cur_lib}_${_u_idx}"
    select_library_recipe "$_cur_lib" "$(printf '%s' "$_mname" | tr '[:lower:]' '[:upper:]')"
    if [ -f "$ROOT/$_ldir/${_stem}.c" ]; then
        compile_c "$ROOT/$_ldir/${_stem}.c" "$_dst" "$R_CC1" "$R_CC1OS" "$R_CFLAGS" "$R_AS" "$R_ASOS" "$R_DIV" "$R_PFLAG" "-" "$H_LIB_INC" "$_wdir"
    elif [ -f "$ROOT/$_ldir/${_stem}.s" ]; then
        assemble_s "$ROOT/$_ldir/${_stem}.s" "$_dst" "$R_AS" "$R_ASOS" "$R_CFLAGS" "$R_DIV" "$R_PFLAG" "-" "$H_LIB_INC" "$_wdir"
    else echo "error: missing library source for $_cur_lib:$_stem in $_ldir" >&2; exit 1; fi
)
LIB_MOD_COUNT=0
awk -F '\t' -v mode="$BUILD_MODE" '!/^#/ && $1!="library" && $2!="-" && (mode=="full-source" || $3=="-") { gsub(/\r/, ""); print $1 "\t" $2 "\t" $5 }' "$ROOT/$CONFIG_DIR/libraries.tsv" > "$BUILD_DIR/tmp/src_libs.list"
while IFS="$TAB" read -r _lib _lst _clisting; do
    [ -n "$_lib" ] || continue; _cur_lib="$_lib" _cur_lib_dir="$(dirname "$_lst")" _spec="$BUILD_DIR/libobjs/${_lib}.spec"; : > "$_spec"
    awk '!/^[[:space:]]*;/ && NF>0 { gsub(/\r/, ""); printf "%d\t%s\n", n++, $1 }' "$ROOT/$_lst" > "$BUILD_DIR/tmp/lib_units.list"
    run_parallel_jobs "$JOBS" "$BUILD_DIR/tmp/lib_units.list" compile_lib_member
    while IFS="$TAB" read -r _u_idx _mobj; do
        [ -n "$_mobj" ] || continue; _stem="${_mobj%.obj}" _mname=$(basename "$_stem") _flat=$(printf '%s' "$_stem" | tr '/\\' '__')
        _dst="$BUILD_DIR/libobjs/${_lib}_${_flat}.obj"
        printf '%s\t%s\t%s\t-\n' "$_mname" "$(tool_path "$_dst")" "$(tool_path "${_dst}.meta")" >> "$_spec"
        LIB_MOD_COUNT=$((LIB_MOD_COUNT + 1))
    done < "$BUILD_DIR/tmp/lib_units.list"
    pack_lib_fast "$BUILD_DIR/libobjs/${_lib}.LIB" "$_clisting" "$_spec"; echo "  built library ${_lib}.LIB"
done < "$BUILD_DIR/tmp/src_libs.list"
find_orig_exe() {
    _evar="$1" _ename="$2" _eself="$3" _expected="$4"
    if [ -n "$_eself" ]; then
        [ -f "$_eself" ] || { echo "error: $_evar does not name a file: $_eself" >&2; return 1; }
        _ssha=$(file_sha256 "$_eself"); [ "$_ssha" = "$_expected" ] || { echo "error: $_evar sha256 $_ssha != $_expected" >&2; return 1; }
        printf '%s\n' "$_eself"; return 0
    fi
    if [ -n "${ORIG_DIR:-}" ] && [ -d "$ORIG_DIR" ]; then
        find "$ORIG_DIR" -type f -iname "$_ename" 2>/dev/null > "$BUILD_DIR/tmp/find_exe.list" || true
        while IFS= read -r _cand; do
            if [ -n "$_cand" ] && [ "$(file_sha256 "$_cand")" = "$_expected" ]; then printf '%s\n' "$_cand"; return 0; fi
        done < "$BUILD_DIR/tmp/find_exe.list"
    fi
    echo "error: retail $_ename with sha256 $_expected not found (set $_evar or ORIG_DIR)" >&2; return 1
}
table_has_program() { awk -F '\t' -v col="$2" -v fields="$3" -v p="$4" '!/^#/ && NF>=fields && $col==p { f=1; exit } END { exit !f }' "$1"; }
compile_program_unit() (
    _u_idx="${1%%"$TAB"*}" _relobj="${1#*"$TAB"}"; _relobj="${_relobj%"$CR"}" _stem="${_relobj%.obj}"
    _objsin="$_cur_objsin" _dst="$_cur_ldir/o${_u_idx}.obj" _wdir="$_cur_ldir/u_${_u_idx}" _udef="$_cur_def"
    _upref="${_objsin}/"; [ "$_objsin" = "." ] && _upref=""
    case "$_stem" in lib/*) if [ "$_cur_ldef" != "-" ] && [ -n "$_cur_ldef" ]; then if [ "$_udef" = "-" ] || [ -z "$_udef" ]; then _udef="$_cur_ldef"; else _udef="$_udef $_cur_ldef"; fi; fi ;; esac
    if [ -f "$ROOT/$_objsin/${_stem}.c" ]; then
        [ "$HAS_UNIT_RECIPES" = "1" ] && select_unit_recipe "$_cur_prog" "${_upref}${_stem}.c"
        compile_c "$ROOT/$_objsin/${_stem}.c" "$_dst" "$R_CC1" "$R_CC1OS" "$R_CFLAGS" "$R_AS" "$R_ASOS" "$R_DIV" "$R_PFLAG" "$_udef" "$_cur_hinc" "$_wdir"
    elif [ -f "$ROOT/$_objsin/${_stem}.cpp" ]; then
        [ "$HAS_UNIT_RECIPES" = "1" ] && select_unit_recipe "$_cur_prog" "${_upref}${_stem}.cpp"
        [ -n "$R_CXX" ] && [ "$R_ASOS" = "gnu-as" ] || { echo "error: no pinned GNU C++ recipe for $_cur_prog: ${_upref}${_stem}.cpp" >&2; exit 1; }
        compile_c "$ROOT/$_objsin/${_stem}.cpp" "$_dst" "$R_CXX" "$R_CXXOS" "$R_CXX_FLAGS" "$R_AS" "$R_ASOS" "$R_DIV" "$R_PFLAG" "$_udef" "$_cur_hinc" "$_wdir" cxx
    elif [ -f "$ROOT/$_objsin/${_stem}.s" ]; then
        [ "$HAS_UNIT_RECIPES" = "1" ] && select_unit_recipe "$_cur_prog" "${_upref}${_stem}.s"
        assemble_s "$ROOT/$_objsin/${_stem}.s" "$_dst" "$R_AS" "$R_ASOS" "$R_CFLAGS" "$R_DIV" "$R_PFLAG" "$_udef" "$_cur_hinc" "$_wdir"
    else echo "error: missing source for $_objsin/$_stem" >&2; exit 1; fi
)
build_program() {
    _prog="$1" _exename="$2" _evar="$3" _eself="$4" _cmdfile="$5" _objsin="$6" _hdrsin="$7" _def="$8" _wantsha="$9"; shift 9
    _marker="$1" _bname="$2" _blink="$3" _blinkos="$4" _bcorder="$5" _bbwalk="$6" _outsub="$7" _ldef="$8" _fmt="$9"; shift 9; _load="${1:-}"
    if [ -n "$WANT_BUILDS" ]; then
        _want_ok=0; case " $WANT_BUILDS " in *" $_prog "*|*" $_exename "*) _want_ok=1 ;; esac
        if [ "$_want_ok" = "0" ] && [ "$_bname" != "-" ]; then case " $WANT_BUILDS " in *" $_bname "*) _want_ok=1 ;; esac; fi
        [ "$_want_ok" = "1" ] || return 0
    fi
    echo "Building $_prog ($_exename)..."
    _exe_in="" _use_assets=0 _use_stated=0
    if [ "$HAS_ASSETS" = "1" ]; then [ -r "$ROOT/$CONFIG_DIR/assets.tsv" ] || { echo "error: missing assets.tsv" >&2; exit 1; }; if table_has_program "$ROOT/$CONFIG_DIR/assets.tsv" 4 10 "$_prog"; then _use_assets=1; fi; fi
    if [ "$HAS_STATED" = "1" ]; then [ -r "$ROOT/$CONFIG_DIR/stated.tsv" ] || { echo "error: missing stated.tsv" >&2; exit 1; }; if table_has_program "$ROOT/$CONFIG_DIR/stated.tsv" 1 9 "$_prog"; then _use_stated=1; fi; fi
    if [ "$_use_assets" = "1" ] || [ "$_use_stated" = "1" ]; then _exe_in=$(find_orig_exe "$_evar" "$_exename" "$_eself" "$_wantsha"); fi
    if [ "$_use_assets" = "1" ]; then materialize_assets "$_prog" "$_exe_in" "$_fmt" "$_load"; fi
    _hinc="$(host_path "$ROOT/$_hdrsin")"; select_program_recipe "$_prog"
    _ldir="$BUILD_DIR/link_${_prog}"; rm -rf "$_ldir" && mkdir -p "$_ldir"
    gnu_input_lists "$_prog" "$_ldir"
    awk 'NF { printf "%d\t%s\n", n++, $0 }' "$_ldir/includes.list" > "$_ldir/units.list"
    _oi=$(wc -l < "$_ldir/units.list" | tr -d ' \r\n')
    _cur_prog="$_prog" _cur_ldir="$_ldir" _cur_objsin="$_objsin" _cur_hinc="$_hinc" _cur_def="$_def" _cur_ldef="$_ldef"
    run_parallel_jobs "$JOBS" "$_ldir/units.list" compile_program_unit
    _li=0 _kit_libs=0
    while IFS= read -r _rellib; do
        [ -n "$_rellib" ] || continue; _lfile=$(basename "$_rellib" | tr '[:lower:]' '[:upper:]') _lname="${_lfile%.LIB}"
        if [ "$BUILD_MODE" = "full-source" ] || [ -f "$BUILD_DIR/libobjs/$_lfile" ]; then cp "$BUILD_DIR/libobjs/$_lfile" "$_ldir/l${_li}.a"
        else
            _lrow=$(awk -F '\t' -v l="$_lname" '!/^#/ && $1==l && $7=="-" { gsub(/\r/, ""); print $3 "\t" $4; exit }' "$ROOT/$CONFIG_DIR/libraries.tsv")
            _kpath=$(find_kit_lib "$(printf '%s\n' "$_lrow" | cut -f1)" "$(printf '%s\n' "$_lrow" | cut -f2)")
            _kit_libs=$((_kit_libs + 1)); cp "$_kpath" "$_ldir/l${_li}.a"
        fi
        _li=$((_li + 1))
    done < "$_ldir/inclibs.list"
    _outpath="$BUILD_DIR/out/${_outsub:+${_outsub}/}$_exename"; mkdir -p "$(dirname "$_outpath")"
    ( cd "$_ldir" && if ! gnu_link "$_blinkos" "$_blink" "$_prog" > "ld.log" 2>&1; then cat "ld.log" >&2; exit 1; fi )
    ecoff_to_exe "$_ldir/out.ecoff" "$_ldir/out.psx" "$_marker" "$_fmt" || { echo "error: $_prog ($_exename): invalid linked ECOFF" >&2; exit 1; }
    _gotsha=$(file_sha256 "$_ldir/out.psx")
    [ "$_gotsha" = "$_wantsha" ] || { echo "error: $_prog ($_exename) sha256 mismatch: got $_gotsha, expected $_wantsha" >&2; exit 1; }
    mv "$_ldir/out.psx" "$_outpath"
    printf '%s\t%s\n' "$_prog" "$_outpath" >> "$BUILD_DIR/tmp/built_progs.tsv"
    echo "  $_prog ($_exename): $_gotsha OK ($_oi units; $_kit_libs kit libraries)"; VERIFIED=$((VERIFIED + 1))
}
: > "$BUILD_DIR/tmp/built_progs.tsv"
VERIFIED=0
while IFS="$TAB" read -r _p_prog _p_exe _p_evar _p_cmd _p_objs _p_hdrs _p_def _p_sha _p_marker _p_bname _p_linkid _p_corder _p_bwalk _p_outsub _p_ldef _p_fmt _p_load; do
    case "$_p_prog" in ''|'#'*|program) continue ;; esac
    _p_load="${_p_load%"$CR"}"
    eval "_p_eself=\"\${${_p_evar}:-}\""
    [ "$_p_marker" = "-" ] && _p_marker=""; [ "$_p_corder" = "-" ] && _p_corder=""; [ "$_p_outsub" = "-" ] && _p_outsub=""; [ "$_p_load" = "-" ] && _p_load=""
    if [ "$_p_linkid" = "-" ]; then _p_link="$T_LINK"; _p_linkos="$T_LINK_OS"
    else eval "_p_link=\"\$TOOL_${_p_linkid}\"; _p_linkos=\"\$TOOLOS_${_p_linkid}\""; fi
    build_program "$_p_prog" "$_p_exe" "$_p_evar" "$_p_eself" "$_p_cmd" "$_p_objs" "$_p_hdrs" "$_p_def" "$_p_sha" "$_p_marker" "$_p_bname" "$_p_link" "$_p_linkos" "$_p_corder" "$_p_bwalk" "$_p_outsub" "$_p_ldef" "$_p_fmt" "$_p_load"
done < "$ROOT/$CONFIG_DIR/link/programs.tsv"
[ "$VERIFIED" -gt 0 ] || { echo "error: no matching program selected ($WANT_BUILDS)" >&2; exit 1; }
echo "Verified $VERIFIED executable(s) cleanly."
CONTAINERS_VERIFIED=0; PSLZ_PACK_SKIPPED=0; _cached_stub_sha=""; _cached_donor=""
while IFS="$TAB" read -r _c_name _c_build _c_fmt _c_outsub _c_members _c_sha; do
    case "$_c_name" in ''|'#'*|container) continue ;; esac
    _c_sha="${_c_sha%"$CR"}"
    [ "$_c_outsub" = "-" ] && _c_outsub=""
    _cout="$BUILD_DIR/out/${_c_outsub:+${_c_outsub}/}$_c_name"
    _ctmp="$BUILD_DIR/tmp/container_${CONTAINERS_VERIFIED}.bin"
    if [ "$_c_fmt" = "gzip-table" ]; then
        _c_slots=0; _c_missing=0; _c_present=0
        set --
        _old_ifs="$IFS"; IFS=,
        for _item in $_c_members; do
            IFS="$_old_ifs"
            _mp="${_item%@*}"; _mmt="${_item#*@}"
            _mpath=$(awk -F '\t' -v p="$_mp" '$1==p { print $2; exit }' "$BUILD_DIR/tmp/built_progs.tsv")
            if [ -n "$_mpath" ] && [ -f "$_mpath" ]; then
                set -- "$@" "$(tool_path "$_mpath")" "$_mmt"
                _c_present=$((_c_present + 1))
            else
                _c_missing=1
            fi
            _c_slots=$((_c_slots + 1))
        done
        IFS="$_old_ifs"
        if [ "$_c_missing" = "1" ]; then
            [ "$_c_present" -gt 0 ] && echo "  container ${_c_build}/${_c_name}: skipped (not all member overlays were selected in this run)"
            continue
        fi
        "$BUILD_TOOL" pack-gzip-container "$(tool_path "$_ctmp")" "$_c_slots" "$@"
        _gotsha=$(file_sha256 "$_ctmp")
        [ "$_gotsha" = "$_c_sha" ] || { echo "error: container ${_c_build}/${_c_name} sha256 mismatch: got $_gotsha, expected $_c_sha" >&2; exit 1; }
        mkdir -p "$(dirname "$_cout")"; mv "$_ctmp" "$_cout"
        echo "  container ${_c_build}/${_c_name}: $_gotsha OK ($_c_slots streams)"
        CONTAINERS_VERIFIED=$((CONTAINERS_VERIFIED + 1))
    else
        echo "error: unknown container format $_c_fmt in $CONFIG_DIR/containers.tsv" >&2; exit 1
    fi
done < "$ROOT/$CONFIG_DIR/containers.tsv"
if [ "$CONTAINERS_VERIFIED" -gt 0 ]; then echo "Verified $CONTAINERS_VERIFIED packed container(s) cleanly."; fi
if [ "$PSLZ_PACK_SKIPPED" -gt 0 ]; then echo "Note: set PSLZ_DONOR (or ORIG_DIR) to any retail disc PSLZ executable to also pack and verify $PSLZ_PACK_SKIPPED retail PSLZ disc executable(s)."; fi

if [ -n "$REPORT_DIR" ]; then
    if [ "$VERIFIED" -eq 47 ]; then
        for _repstem in 'SCUS_944.88' 'SCUS_944.55' 'SCPS_101.17' 'SCPS_101.16' 'SCES_123.80' 'SCES_023.80'; do
            _rep="$CONFIG_DIR/reports/${_repstem}.json"
            if [ -f "$_rep" ]; then
                mkdir -p "$REPORT_DIR"
                cp "$_rep" "$REPORT_DIR/${_repstem}.json"
                echo "  committed report: $REPORT_DIR/${_repstem}.json"
            fi
        done
    else
        echo "  committed reports not copied: only $VERIFIED of 47 executables verified"
    fi
fi
