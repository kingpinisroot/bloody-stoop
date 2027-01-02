"""Drive the private headless GNOME session (see session.sh): real pointer and
key events through a Clutter virtual device, window geometry, screenshots."""
import json
import os
from pathlib import Path
import time

from gi.repository import Gio, GLib

ROOT = Path(os.environ["NESTED_ROOT"])

KEYS = {"enter": 0xFF0D, "escape": 0xFF1B, "space": 0x20, "tab": 0xFF09, "ctrl": 0xFFE3, "shift": 0xFFE1, "home": 0xFF50}


# One lasting connection. A short-lived `gdbus` per call leaves the bus right after each
# click; xdg-desktop-portal 1.21 can hang when any client does that while a session opens.
BUS = Gio.bus_get_sync(Gio.BusType.SESSION)


def shell(path, iface, method, args):
    return BUS.call_sync(iface, path, iface, method, args, None, Gio.DBusCallFlags.NONE, 20000).unpack()


def js(code):
    """Evaluate in gnome-shell (unsafe mode) and return the decoded value."""
    ok, value = shell("/org/gnome/Shell", "org.gnome.Shell", "Eval",
                      GLib.Variant("(s)", (f"JSON.stringify((() => {{ {code} }})() ?? null)",)))
    if not ok:
        raise RuntimeError(value)
    value = json.loads(value)
    return json.loads(value) if isinstance(value, str) else value


SETUP = """
if (!global._drv) {
  const C = imports.gi.Clutter, seat = C.get_default_backend().get_default_seat();
  global._drv = {p: seat.create_virtual_device(C.InputDeviceType.POINTER_DEVICE),
                 k: seat.create_virtual_device(C.InputDeviceType.KEYBOARD_DEVICE)};
}
const C = imports.gi.Clutter, GLib = imports.gi.GLib;
const now = () => GLib.get_monotonic_time();
"""


def move(x, y):
    js(SETUP + f"global._drv.p.notify_absolute_motion(now(), {x}, {y});")
    time.sleep(0.05)


def click(x, y):
    move(x, y)
    js(SETUP + "global._drv.p.notify_button(now(), 1, C.ButtonState.PRESSED);")
    time.sleep(0.05)
    js(SETUP + "global._drv.p.notify_button(now(), 1, C.ButtonState.RELEASED);")
    time.sleep(0.15)


def button(down, number=1):
    js(SETUP + f"global._drv.p.notify_button(now(), {number}, C.ButtonState.{'PRESSED' if down else 'RELEASED'});")
    time.sleep(0.05)


def right_click(x, y):
    move(x, y)
    button(True, 3)
    button(False, 3)
    time.sleep(0.4)


def set_clipboard(text):
    js(f"const S = imports.gi.St; S.Clipboard.get_default().set_text(S.ClipboardType.CLIPBOARD, {json.dumps(text)});")
    time.sleep(0.2)


def clipboard():
    js("const S = imports.gi.St; global._clip = null;"
       "S.Clipboard.get_default().get_text(S.ClipboardType.CLIPBOARD, (c, t) => { global._clip = t ?? ''; });")
    wait_for(lambda: js("return global._clip !== null;"), 5, "clipboard")
    return js("return global._clip;")


def drag(x, y, to_x, to_y):
    move(x, y)
    button(True)
    for i in range(1, 6):
        move(x + (to_x - x) * i // 5, y + (to_y - y) * i // 5)
    button(False)
    time.sleep(0.15)


def scroll_down(x, y, notches):
    move(x, y)
    for _ in range(notches):
        js(SETUP + "global._drv.p.notify_discrete_scroll(now(), C.ScrollDirection.DOWN, C.ScrollSource.WHEEL);")
        time.sleep(0.05)
    time.sleep(0.4)


def key(sym, down):
    js(SETUP + f"global._drv.k.notify_keyval(now(), {sym}, C.KeyState.{'PRESSED' if down else 'RELEASED'});")


def press(*names):
    syms = [KEYS.get(n) or ord(n) for n in names]
    for s in syms:
        key(s, True)
    time.sleep(0.03)
    for s in reversed(syms):
        key(s, False)
    time.sleep(0.05)


def type_text(text):
    for ch in text:
        press("space" if ch == " " else ch)


def windows():
    return js("""return global.get_window_actors().map(a => { const w = a.meta_window, r = w.get_frame_rect();
      return {title: w.get_title(), cls: w.get_wm_class(), pid: w.get_pid(), x: r.x, y: r.y, w: r.width, h: r.height,
              focus: w.has_focus(), type: w.window_type, away: w.minimized}; });""")


def wait_window(match, timeout=15):
    end = time.monotonic() + timeout
    while time.monotonic() < end:
        for w in windows():
            if match in (w["title"] or "") or match in (w["cls"] or ""):
                return w
        time.sleep(0.1)
    raise TimeoutError(f"no window {match!r}: {windows()}")


def shot(path):
    path = Path(path).absolute()
    shell("/org/gnome/Shell/Screenshot", "org.gnome.Shell.Screenshot", "Screenshot",
          GLib.Variant("(bbs)", (False, False, str(path))))


def wait_for(check, timeout=10, what="condition"):
    end = time.monotonic() + timeout
    while time.monotonic() < end:
        value = check()
        if value:
            return value
        time.sleep(0.1)
    raise TimeoutError(what)


def settle_desktop():
    """Leave the startup overview; clicks must reach application windows."""
    wait_for(lambda: js("Main.overview.hide(); return !Main.overview.visible && !Main.overview.animationInProgress;"),
             15, "overview hidden")
    # XWayland loses the first click of a pointer that did not exist before it. Real mice do.
    click(1000, 600)
    time.sleep(0.5)


def accept_share(control=True, timeout=15):
    """Answer GNOME's own Remote Desktop dialog like a user would."""
    w = wait_window("xdg-desktop-portal-gnome", timeout)
    wait_for(lambda: wait_window("xdg-desktop-portal-gnome")["w"] > 0, 5, "dialog size")
    time.sleep(0.4)
    w = wait_window("xdg-desktop-portal-gnome")
    click(w["x"] + 230, w["y"] + 92)  # do not remember
    if control:
        click(w["x"] + 583, w["y"] + 157)
    time.sleep(0.2)
    if os.environ.get("SHOTS"):
        shot(f"{os.environ['SHOTS']}/share-{ROOT.name}.png")
    click(w["x"] + 616, w["y"] + 23)
    wait_for(lambda: not any("xdg-desktop-portal-gnome" in (x["cls"] or "") for x in windows()), 5, "dialog closed")
