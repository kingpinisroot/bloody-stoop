#!/usr/bin/env bash
# Reproducible local build of transcribe-cpp 0.6.0 (CPU only, x86-64 baseline)
# into packages/voice/vendor/. Never downloads anything: the source must
# already exist in the local Cargo cache (the same cache the stoop oracle
# builds from) or be pointed to with TRANSCRIBE_CPP_SRC. Fails loudly otherwise.
#
# Usage:
#   packages/voice/tools/build-transcribe.sh            # generic (portable) build -> vendor/lib
#   packages/voice/tools/build-transcribe.sh --native   # -march=native build -> vendor/lib-native (gitignored, do NOT commit)
#   TRANSCRIBE_CPP_SRC=/path/to/transcribe-cpp-sys-0.6.0 packages/voice/tools/build-transcribe.sh
#
# The generic build is the committed one: GGML_NATIVE=OFF plus
# TRANSCRIBE_X86_CONSERVATIVE=ON (every x86 SIMD tier OFF), so the archives
# run on any x86-64 CPU without SIGILL risk. Expect slower inference than a
# native build; rebuild with --native on the target machine if needed.
set -euo pipefail
export CMAKE_BUILD_PARALLEL_LEVEL=2
export MAKEFLAGS=-j2

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
VOICE_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"
VENDOR_DIR="$VOICE_DIR/vendor"
NATIVE=0
if [ "${1:-}" = "--native" ]; then
    NATIVE=1
elif [ $# -gt 0 ]; then
    echo "error: unknown argument: $1 (only --native is supported)" >&2
    exit 64
fi

# --- locate source (local only, no download) ---
SRC="${TRANSCRIBE_CPP_SRC:-}"
if [ -z "$SRC" ]; then
    for cand in "$HOME"/.cargo/registry/src/index.crates.io-*/transcribe-cpp-sys-0.6.0; do
        if [ -f "$cand/CMakeLists.txt" ]; then
            SRC="$cand"
            break
        fi
    done
fi
if [ -z "$SRC" ] || [ ! -f "$SRC/CMakeLists.txt" ] || [ ! -f "$SRC/include/transcribe.h" ]; then
    echo "error: transcribe-cpp 0.6.0 source not found." >&2
    echo "  looked in: \$TRANSCRIBE_CPP_SRC, ~/.cargo/registry/src/index.crates.io-*/transcribe-cpp-sys-0.6.0" >&2
    echo "  this script never downloads. Build the stoop oracle once (or unpack" >&2
    echo "  transcribe-cpp-sys-0.6.0.crate) so the source is in the local Cargo cache," >&2
    echo "  or set TRANSCRIBE_CPP_SRC to an existing checkout." >&2
    exit 1
fi
echo "source: $SRC"

for tool in cmake cc c++; do
    command -v "$tool" >/dev/null || { echo "error: required tool missing: $tool" >&2; exit 1; }
done

WORK="$(mktemp -d "${TMPDIR:-/tmp}/bloody-stoop-transcribe.XXXXXX")"
trap 'rm -rf "$WORK"' EXIT
mkdir -p "$WORK/build" "$WORK/install"

CMAKE_ARGS=(
    -DCMAKE_BUILD_TYPE=Release
    -DTRANSCRIBE_BUILD_SHARED=OFF
    -DTRANSCRIBE_BUILD_TESTS=OFF
    -DTRANSCRIBE_BUILD_EXAMPLES=OFF
    -DTRANSCRIBE_BUILD_TOOLS=OFF
    -DTRANSCRIBE_VULKAN=OFF
    -DTRANSCRIBE_METAL=OFF
    -DTRANSCRIBE_CUDA=OFF
    -DTRANSCRIBE_HIP=OFF
    -DGGML_VULKAN=OFF
    -DGGML_BLAS=OFF
    -DTRANSCRIBE_USE_SYSTEM_BLAS=OFF
    -DTRANSCRIBE_USE_OPENMP=OFF
    -DTRANSCRIBE_LTO=OFF
    -DTRANSCRIBE_INSTALL=ON
)
if [ "$NATIVE" = "1" ]; then
    CMAKE_ARGS+=(-DGGML_NATIVE=ON)
    DEST_LIB="$VENDOR_DIR/lib-native"
    echo "mode: NATIVE (-march=native) -> $DEST_LIB (gitignored; never commit these archives)"
else
    CMAKE_ARGS+=(-DGGML_NATIVE=OFF -DTRANSCRIBE_X86_CONSERVATIVE=ON)
    DEST_LIB="$VENDOR_DIR/lib"
    echo "mode: generic baseline (portable) -> $DEST_LIB"
fi

if [ "$CMAKE_BUILD_PARALLEL_LEVEL" != "2" ] || [ "$MAKEFLAGS" != "-j2" ]; then
    echo "error: build job caps must be CMAKE_BUILD_PARALLEL_LEVEL=2 and MAKEFLAGS=-j2 (got $CMAKE_BUILD_PARALLEL_LEVEL / $MAKEFLAGS)" >&2
    exit 1
fi
cmake -S "$SRC" -B "$WORK/build" -DCMAKE_INSTALL_PREFIX="$WORK/install" "${CMAKE_ARGS[@]}"
cmake --build "$WORK/build" -j2
cmake --install "$WORK/build"

# --- stage archives + headers as regular files (deref any symlinks) ---
# Headers are staged only in generic mode; the native mode must never
# touch generic artifacts (archives, headers, hashes, provenance).
mkdir -p "$DEST_LIB" "$VENDOR_DIR/include"
for lib in libtranscribe.a libggml.a libggml-cpu.a libggml-base.a; do
    if [ ! -f "$WORK/install/lib/$lib" ]; then
        echo "error: expected archive missing after install: $WORK/install/lib/$lib" >&2
        exit 1
    fi
    rm -f "$DEST_LIB/$lib"
    cp -L "$WORK/install/lib/$lib" "$DEST_LIB/$lib"
    if [ -L "$DEST_LIB/$lib" ]; then
        echo "error: staged $lib is still a symlink" >&2
        exit 1
    fi
done
cp "$WORK/install/lib/transcribe-link.json" "$DEST_LIB/transcribe-link.json" 2>/dev/null || true
if [ "$NATIVE" = "0" ]; then
    cp "$SRC/include/transcribe.h" "$VENDOR_DIR/include/transcribe.h"
    rm -rf "$VENDOR_DIR/include/transcribe"
    mkdir -p "$VENDOR_DIR/include/transcribe"
    cp "$SRC/include/transcribe/vad.h" "$VENDOR_DIR/include/transcribe/vad.h"
fi

# --- licenses (required staging; fail loudly if absent) ---
if [ ! -f "$SRC/LICENSE" ] || [ ! -f "$SRC/THIRD-PARTY-LICENSES.md" ]; then
    echo "error: license files missing in source: $SRC/LICENSE, $SRC/THIRD-PARTY-LICENSES.md" >&2
    exit 1
fi
mkdir -p "$VENDOR_DIR/licenses"
cp "$SRC/LICENSE" "$VENDOR_DIR/licenses/LICENSE"
cp "$SRC/THIRD-PARTY-LICENSES.md" "$VENDOR_DIR/licenses/THIRD-PARTY-LICENSES.md"

# --- provenance record (no timestamps: rebuilds stay diffable) ---
# Source pin: derived from the ACTUAL source being built ($SRC), never
# from an unrelated cache artifact. The registry .crate sha256 is used
# only when $SRC is exactly that cache extraction, and then the .crate
# file MUST exist (silent "unavailable" pins are forbidden).
LOCK_VERSION="$(sed -n '/^name = "transcribe-cpp-sys"/{n;p;}' "$SRC/Cargo.lock" 2>/dev/null || echo unknown)"
SRC_REAL="$(cd "$SRC" && pwd)"
# The binding pin is ALWAYS the hash of the actual tree being built.
# A directory name resembling the cache extraction proves nothing (a
# copied+modified tree keeps the name), so no filename-based special
# case exists. When $SRC really is the registry cache extraction, the
# .crate sha256 is additionally REQUIRED and recorded as a secondary
# cross-check; a missing .crate is a hard failure, never silent.
TREE_HASH="$(cd "$SRC" && find . -type f -print0 | LC_ALL=C sort -z | xargs -0 sha256sum | sha256sum | cut -d' ' -f1)"
CRATE_PIN="tree-sha256:$TREE_HASH"
case "$SRC_REAL" in
    "$HOME"/.cargo/registry/src/*/transcribe-cpp-sys-0.6.0)
        CRATE_SHA=""
        for crate_file in "$HOME"/.cargo/registry/cache/index.crates.io-*/transcribe-cpp-sys-0.6.0.crate; do
            if [ -f "$crate_file" ]; then
                CRATE_SHA="$(sha256sum "$crate_file" | cut -d' ' -f1)"
                break
            fi
        done
        if [ -z "$CRATE_SHA" ]; then
            echo "error: source is the registry cache extraction but transcribe-cpp-sys-0.6.0.crate is missing from the cache; refusing to record an unpinned provenance" >&2
            exit 1
        fi
        CRATE_PIN="tree-sha256:$TREE_HASH crate-sha256:$CRATE_SHA"
        ;;
esac
if [ ! -f "$WORK/install/include/transcribe.abihash" ]; then
    echo "error: transcribe.abihash missing from install tree; refusing unpinned build" >&2
    exit 1
fi
ABIHASH="$(cat "$WORK/install/include/transcribe.abihash")"
# Per-mode provenance: generic writes vendor/{PROVENANCE.txt,SHA256SUMS};
# native writes ONLY inside lib-native/ and can never overwrite them.
if [ "$NATIVE" = "1" ]; then
    PROV_DEST="$DEST_LIB/PROVENANCE.txt"
    SUMS_DEST="$DEST_LIB/SHA256SUMS"
else
    PROV_DEST="$VENDOR_DIR/PROVENANCE.txt"
    SUMS_DEST="$VENDOR_DIR/SHA256SUMS"
fi
{
    echo "transcribe-cpp 0.6.0 (transcribe-cpp-sys-0.6.0)"
    echo "source: $SRC"
    echo "cargo-lock version line: $LOCK_VERSION"
    echo "crate pin: $CRATE_PIN"
    echo "transcribe.abihash: $ABIHASH"
    echo "mode: $([ "$NATIVE" = "1" ] && echo native || echo generic-baseline)"
    echo "cmake: ${CMAKE_ARGS[*]}"
    echo "cmake version: $(cmake --version | head -n 1)"
    echo "cc version: $(cc --version | head -n 1)"
    echo "c++ version: $(c++ --version | head -n 1)"
} > "$PROV_DEST"
(cd "$DEST_LIB" && sha256sum libtranscribe.a libggml.a libggml-cpu.a libggml-base.a) > "$SUMS_DEST"

echo "staged:"
ls -l "$DEST_LIB"
echo "build-transcribe: OK"
