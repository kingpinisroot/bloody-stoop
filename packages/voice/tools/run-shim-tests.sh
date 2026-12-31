#!/usr/bin/env bash
# Persistent Gate-8b C shim tests: compiles the REAL shim
# (src/transcribe_shim.c) against the synthetic native double in
# tests_c/gate8b_shim_test.c and runs plain + ASan/UBSan variants,
# including the init-failure mode. Also asserts the removed path-based
# loader symbol is absent from the shim object. Run under the build
# flock with the usual caps:
#   flock /tmp/bloody-stoop-build.lock env BLOOD_JOBS=2 \
#     packages/voice/tools/run-shim-tests.sh
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
VOICE_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"
WORK="$(mktemp -d "${TMPDIR:-/tmp}/bloody-stoop-shimtests.XXXXXX")"
trap 'rm -rf "$WORK"' EXIT

# Test catalog override: single "vad" entry for content "abc"
# (sha256 ba7816bf...15ad, size 3). Production builds never define this.
TEST_BYTES="0xba,0x78,0x16,0xbf,0x8f,0x01,0xcf,0xea,0x41,0x41,0x40,0xde,0x5d,0xae,0x22,0x23,0xb0,0x03,0x61,0xa3,0x96,0x17,0x7a,0x9c,0xb4,0x10,0xff,0x61,0xf2,0x00,0x15,0xad"
cc -std=gnu11 -g -O1 -I"$VOICE_DIR/vendor/include" \
    "-DBST_TEST_DIGEST_BYTES={$TEST_BYTES}" -DBST_TEST_SIZE=3 -c \
    "$VOICE_DIR/src/transcribe_shim.c" -o "$WORK/shim.o"
if nm "$WORK/shim.o" | grep -w bst_load_model >/dev/null; then
    echo "error: path-based bst_load_model still exported by the shim" >&2
    exit 1
fi
nm "$WORK/shim.o" | grep -w bst_load_model_fd >/dev/null \
    || { echo "error: bst_load_model_fd missing from shim" >&2; exit 1; }
echo "symbol check ok: bst_load_model absent, bst_load_model_fd present"

for variant in plain asan; do
    EXTRA=""
    if [ "$variant" = asan ]; then
        EXTRA="-fsanitize=address,undefined -fno-sanitize-recover=all"
    fi
    # shellcheck disable=SC2086
    cc -std=gnu11 -g -O1 $EXTRA -I"$VOICE_DIR/vendor/include" \
        "-DBST_TEST_DIGEST_BYTES={$TEST_BYTES}" -DBST_TEST_SIZE=3 \
        "$VOICE_DIR/tests_c/gate8b_shim_test.c" "$VOICE_DIR/src/transcribe_shim.c" \
        -Wl,--wrap,malloc -Wl,--wrap,free \
        -o "$WORK/shim_test_$variant" -lpthread -lm
    echo "== $variant =="
    # BST_TEST_TMPDIR points the test's own mkdtemp(0700) directory at the
    # runner's private WORK; the test never writes to a predictable /tmp path.
    BST_TEST_TMPDIR="$WORK" ASAN_OPTIONS=detect_leaks=0 "$WORK/shim_test_$variant"
    BST_TEST_TMPDIR="$WORK" ASAN_OPTIONS=detect_leaks=0 "$WORK/shim_test_$variant" init-fail
done
echo "run-shim-tests: OK"
