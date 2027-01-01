#!/usr/bin/env bash
# Private headless GNOME for end-to-end checks. Never touches the caller's
# session: own D-Bus, PipeWire, HOME, XDG dirs and Wayland/X displays.
# Usage: session.sh COMMAND [ARGS...]
# The root stays short because Unix socket paths are limited to 108 bytes.
# NESTED_KEEP=1 keeps it (logs in log/) instead of deleting it afterwards.
set -euo pipefail
root=$(mktemp -d /tmp/bsn.XXXXXX)
trap '
    [ $? = 0 ] || tail -n 5 "$root/log/bus.log" >&2
    # Daemons started from the app detach themselves; end only what carries this root.
    for p in $(grep -lzsx "NESTED_ROOT=$root" /proc/[0-9]*/environ | cut -d/ -f3); do kill "$p" 2>/dev/null || true; done
    [ -n "${NESTED_KEEP:-}" ] && { echo "nested root: $root" >&2; exit; }
    # The document portal mounts a FUSE tree here. Never delete through it.
    sleep 0.3; fusermount3 -u "$root/run/doc" 2>/dev/null || true
    rm -rf --one-file-system -- "$root"' EXIT
mkdir -m700 "$root/run" "$root/home" "$root/log"
mkdir -p "$root/home/.config" "$root/home/.cache" "$root/home/.local/share" "$root/home/.local/state"
env -i PATH=/usr/bin:/bin LANG=C.UTF-8 USER="$(id -un)" LOGNAME="$(id -un)" \
    HOME="$root/home" XDG_RUNTIME_DIR="$root/run" \
    XDG_CONFIG_HOME="$root/home/.config" XDG_STATE_HOME="$root/home/.local/state" \
    XDG_CACHE_HOME="$root/home/.cache" XDG_DATA_HOME="$root/home/.local/share" \
    XDG_CURRENT_DESKTOP=GNOME XDG_SESSION_TYPE=wayland XDG_SESSION_DESKTOP=gnome \
    GSETTINGS_BACKEND=keyfile NO_AT_BRIDGE=1 GVFS_DISABLE_FUSE=1 NESTED_ROOT="$root" \
    NESTED_SIZE="${NESTED_SIZE:-1280x800}" SHOTS="${SHOTS:-}" ME="${ME:-}" BIN="${BIN:-}" OLD="${OLD:-}" MODELS="${MODELS:-}" PIPER="${PIPER:-}" \
    dbus-run-session -- bash "$(dirname "$(realpath "$0")")/inside.sh" "$@" 2>"$root/log/bus.log"
