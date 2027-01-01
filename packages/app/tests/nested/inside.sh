#!/usr/bin/env bash
# Runs inside the private bus started by session.sh.
set -euo pipefail
log=$NESTED_ROOT/log
pids=()
cleanup() { for p in "${pids[@]}"; do kill "$p" 2>/dev/null || true; done; wait 2>/dev/null || true; }
trap cleanup EXIT
pipewire >"$log/pipewire.log" 2>&1 & pids+=($!)
# wireplumber gives up without a server, and then no stream ever gets a frame.
for _ in $(seq 100); do [ -S "$XDG_RUNTIME_DIR/pipewire-0" ] && break; sleep 0.05; done
wireplumber >"$log/wireplumber.log" 2>&1 & pids+=($!)
gsettings set org.gnome.desktop.interface enable-animations false
gsettings set org.gnome.shell welcome-dialog-last-shown-version '999'
gsettings set org.gnome.desktop.session idle-delay 0
gsettings set org.gnome.desktop.interface enable-hot-corners false
# Equal screens must give equal pictures: a blinking caret would hide that case by chance.
gsettings set org.gnome.desktop.interface cursor-blink false
gnome-shell --headless --unsafe-mode --virtual-monitor "$NESTED_SIZE" >"$log/shell.log" 2>&1 & pids+=($!)
for _ in $(seq 200); do
    if gdbus call --session --dest org.gnome.Shell --object-path /org/gnome/Shell \
        --method org.gnome.Shell.Eval 'Main.layoutManager._startingUp' 2>/dev/null | grep -q "'false'"; then break; fi
    sleep 0.1
done
export WAYLAND_DISPLAY=wayland-0
shell_env() { gdbus call --session --dest org.gnome.Shell --object-path /org/gnome/Shell \
    --method org.gnome.Shell.Eval "imports.gi.GLib.getenv(\"$1\")" | sed -n "s/.*\"\([^\"]*\)\".*/\1/p"; }
DISPLAY=$(shell_env DISPLAY); XAUTHORITY=$(shell_env XAUTHORITY); export DISPLAY XAUTHORITY
dbus-update-activation-environment WAYLAND_DISPLAY DISPLAY XAUTHORITY XDG_CURRENT_DESKTOP 2>/dev/null || true
"$@" 2>&1
