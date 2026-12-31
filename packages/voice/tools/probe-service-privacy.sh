#!/usr/bin/env bash
# Compile-fail probe for the Gate 8b fix-loop round 5 privacy boundary:
# TranscribeNative is declared `priv extern service`, so a foreign
# package (here: bloody_stoop_app) must NOT be able to name it. The
# probe writes one transient file into packages/app/src, runs a
# workspace load + app check expecting `unbound_name`, and ALWAYS
# removes the probe file again (trap). Run under the build flock:
#
#   flock /tmp/bloody-stoop-build.lock \
#     packages/voice/tools/probe-service-privacy.sh
set -uo pipefail
export BLOOD_JOBS=2
umask 022

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
VOICE_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"
ROOT="$(cd "$VOICE_DIR/../.." && pwd)"
cd "$ROOT"

PROBE_FILE="packages/app/src/gate8b_probe_leak.blood"
cleanup() { rm -f "$ROOT/$PROBE_FILE"; }
trap cleanup EXIT

if [ -e "$PROBE_FILE" ]; then
    echo "probe-service-privacy: $PROBE_FILE already exists, refusing" >&2
    exit 1
fi

cat > "$PROBE_FILE" <<'EOF'
namespace bloody_stoop_app

pub fn gate8b_probe_leak() -> i32 needs { bloody_stoop_voice.TranscribeNative } {
    bloody_stoop_voice.TranscribeNative.init_backends()
}
EOF

blood load . >/dev/null 2>&1 || true
OUT="$(blood check packages/app 2>&1)"
STATUS=$?
cleanup
trap - EXIT

if [ "$STATUS" -ne 0 ] && printf '%s' "$OUT" | grep -q "unbound_name: bloody_stoop_voice.TranscribeNative"; then
    echo "probe-service-privacy: OK (foreign package cannot name TranscribeNative)"
    exit 0
fi
echo "probe-service-privacy: FAIL (check status=$STATUS)" >&2
printf '%s\n' "$OUT" | head -n 20 >&2
exit 1
