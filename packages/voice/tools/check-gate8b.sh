#!/usr/bin/env bash
# Gate 8b check chain (the documented gate runner; no AGENTS.md change).
#
#   flock /tmp/bloody-stoop-build.lock \
#     packages/voice/tools/check-gate8b.sh
#
# With integration models (explicit opt-in, read-only):
#   flock /tmp/bloody-stoop-build.lock \
#     env BLOODY_STOOP_TEST_INTEGRATION=1 \
#         BLOODY_STOOP_TEST_MODELS_DIR=/path/to/models \
#     packages/voice/tools/check-gate8b.sh
#
# Runs: whitespace diff check (packages/voice), workspace check,
# voice+app lint (must exit 0), voice tests + app/session tests
# (integration tests SKIP
# honestly when disabled - counted skipped, never passed), persistent
# C shim tests (plain + ASan/UBSan), the TranscribeNative privacy
# compile-fail probe, and - only when explicitly enabled - the three
# real-model integration tests, each singly with an extended harness
# timeout (verified Parakeet open hashes 740 MB twice).
set -euo pipefail
export BLOOD_JOBS=2 CMAKE_BUILD_PARALLEL_LEVEL=2 MAKEFLAGS=-j2
umask 022

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
VOICE_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"
ROOT="$(cd "$VOICE_DIR/../.." && pwd)"
cd "$ROOT"

# Existing binary keeps its mode across rebuilds; normalize explicitly.
if [ -e target/bloody-stoop ]; then
    chmod 755 target/bloody-stoop
fi

git diff --check -- packages/voice
blood load .
blood check
blood lint packages/voice
blood lint packages/app
# Suite phase always without integration env: the 3 integration tests
# report as skipped (never passed) in this count.
env -u BLOODY_STOOP_TEST_INTEGRATION -u BLOODY_STOOP_TEST_MODELS_DIR \
    blood test bloody_stoop_voice
# App/session suites are part of the gate (voice session host lives there).
blood test bloody_stoop_app
"$VOICE_DIR/tools/run-shim-tests.sh"
"$VOICE_DIR/tools/probe-service-privacy.sh"

if [ "${BLOODY_STOOP_TEST_INTEGRATION:-}" = "1" ]; then
    # Singles only, each with its own extended timeout (the suite-phase
    # default 30 s case limit is too small for a verified 740 MB open).
    for t in integration_parakeet_verified_transcribe \
             integration_silero_verified_and_wrong_role \
             integration_layers_drive_voice_engine; do
        blood test "bloody_stoop_voice.$t" \
            --timeout="bloody_stoop_voice.$t=180" --show-output
    done
else
    echo "gate8b-check: integration tests NOT enabled (skipped above); set BLOODY_STOOP_TEST_INTEGRATION=1 + BLOODY_STOOP_TEST_MODELS_DIR for real-model runs"
fi
echo "gate8b-check: OK"
