"""The real control center window against the real daemon and GNOME's own
dialogs, with a scripted local provider. Run inside session.sh:

    session.sh python3 window.py SCENARIO     (task, deny, noshare, stop, close, lock, setup, consent, look,
                                               launcher, outdated, wait, instant, keys, timing, orb)

BIN names the directory with the three programs. SHOTS=dir keeps screenshots."""
import json
import os
from pathlib import Path
import subprocess
import sys
import time

from gi.repository import GdkPixbuf

sys.path.insert(0, str(Path(__file__).parent))
from drive import *  # noqa: E402,F403
from provider import Provider  # noqa: E402

BIN = Path(os.environ.get("BIN") or Path(__file__).resolve().parents[4] / "target")
SHOTS = os.environ.get("SHOTS")
BAR = 37  # GNOME's title bar
NAME = sys.argv[1]
T0 = time.monotonic()


def log(*what):
    print(f"{NAME} {time.monotonic() - T0:6.2f}", *what, flush=True)


def picture(name):
    if SHOTS:
        shot(f"{SHOTS}/{NAME}-{name}.png")


class Launched:
    """The installed app, started like a user does: Super, type, Enter."""

    def __init__(self):
        # Enter starts whatever search shows first, and right after login GNOME may miss the first keys.
        found = "return Main.overview._overview._controls._searchController._searchResults._defaultResult?.app?.get_id() ?? null;"
        for _ in range(4):
            js("Main.overview.show();")
            time.sleep(1)
            type_text("bloody")
            time.sleep(1.5)
            if js(found) == APP_ID: break
            js("Main.overview.hide();")
            time.sleep(1)
        picture("search")
        press("enter")
        self.pid = wait_window("bloody-stoop")["pid"]

    def poll(self):
        try:
            os.kill(self.pid, 0)
            return None
        except ProcessLookupError:
            return 0

    def wait(self, timeout):
        wait_for(lambda: self.poll() == 0, timeout, "app ended")
        return 0

    def terminate(self):
        os.kill(self.pid, 15)


class App:
    def __init__(self, provider):
        url = "https://one.example/v1" if NAME == "consent" else provider.url
        self.env = dict(os.environ, BLOODY_STOOP_PROVIDER="custom", BLOODY_STOOP_CUSTOM_URL=url,
                        BLOODY_STOOP_CUSTOM_MODEL="fake")
        if NAME in ("setup", "keys", "look", "launcher"):
            self.env = dict(os.environ)
        self.open()
        # The first X11 window of a session misses keys while XWayland adopts the virtual keyboard.
        for _ in range(8):
            press("shift")

    def open(self):
        self.p = Launched() if NAME == "launcher" else subprocess.Popen([BIN / "bloody-stoop-app"], env=self.env)
        self.rect = wait_for(lambda: self.framed(), 15, "decorated window")
        wait_for(lambda: self.state() in ("idle", "killed"), 10, "daemon started by the app")
        # On a busy computer the first picture takes seconds, and until then clicks hit nothing.
        wait_for(self.painted, 15, "first picture of the window")
        time.sleep(0.5)

    def painted(self):
        shot(ROOT / "painted.png")
        picture = GdkPixbuf.Pixbuf.new_from_file(str(ROOT / "painted.png"))
        x, y = self.at(200, 660)
        return picture.get_pixels()[y * picture.get_rowstride() + x * picture.get_n_channels()] > 40

    def framed(self):
        w = next((w for w in windows() if w["title"] == "bloody-stoop"), None)
        return w if w and w["h"] == 700 + BAR else None

    def away(self):
        return self.framed()["away"]

    def bring_back(self):
        """Like a click in the dock: the user wants to see the window during the task."""
        js("const w = global.get_window_actors().map(a => a.meta_window).find(w => w.get_title() === 'bloody-stoop');"
           "w.activate(global.get_current_time());")
        wait_for(lambda: not self.away(), 5, "window back")
        time.sleep(0.5)

    def at(self, x, y):
        w = self.framed()
        return w["x"] + x, w["y"] + BAR + y

    def click(self, x, y):
        click(*self.at(x, y))

    def stop_everything(self):
        self.click(200, 660)

    def submit(self, text):
        self.click(150, 605)
        wait_for(lambda: self.framed()["focus"], 5, "window focus")
        time.sleep(0.5)
        type_text(text)
        press("enter")

    def cli(self, *args):
        out = subprocess.run([BIN / "bloody-stoop-app", *args], env=self.env, capture_output=True, text=True, timeout=20)
        return out.stdout

    def state(self):
        return json.loads(self.cli("status", "--json"))["state"]

    def close(self):
        w = self.framed()
        click(w["x"] + w["w"] - 18, w["y"] + BAR // 2)
        assert self.p.wait(10) == 0


class Editor:
    def __init__(self):
        self.file = ROOT / "typed.txt"
        self.p = subprocess.Popen(["python3", Path(__file__).parent / "editor.py", str(self.file)])
        wait_for(lambda: wait_window("Test editor")["w"], 15, "editor")
        js("const w = global.get_window_actors().map(a => a.meta_window).find(w => w.get_title() === 'Test editor');"
           "w.move_frame(true, 800, 100);")

    def text(self):
        return self.file.read_text()

    def spot(self):
        w = wait_window("Test editor")
        return w["x"] + 200, w["y"] + 150

    def typing(self, text, critical=False):
        x, y = self.spot()
        return [{"action": "type", "target": "text area", "x": x, "y": y, "replace": False, "text": text,
                 "terminal": False, "critical": critical}]


def leftovers():
    out = subprocess.run(["ps", "-eo", "pid,args"], capture_output=True, text=True).stdout
    mine = []
    for line in out.splitlines():
        if "--gui-worker" in line and "ps -eo" not in line:
            pid = line.split()[0]
            try:
                if f"NESTED_ROOT={ROOT}\0".encode() in Path(f"/proc/{pid}/environ").read_bytes():
                    mine.append(line)
            except OSError:
                pass
    return mine


def notification(button, timeout=15):
    """Answer the daemon's approval notification like a user would."""
    find = """
      const out = [];
      const walk = a => { if (!a.visible) return;
        if (a.label !== undefined && a.reactive && a.has_style_class_name && a.has_style_class_name('notification-button')) {
          const [x, y] = a.get_transformed_position(), [w, h] = a.get_transformed_size();
          out.push({label: a.label, x: x + w / 2, y: y + h / 2}); }
        a.get_children().forEach(walk); };
      walk(Main.messageTray); return out;"""
    move(640, 60)
    b = wait_for(lambda: next((b for b in js(find) if b["label"] == button), None), timeout, f"button {button}")
    time.sleep(0.6)
    b = next(b for b in js(find) if b["label"] == button)
    picture("asked")
    click(b["x"], b["y"])


def open_result(app):
    """A click on the result's notification brings the window back."""
    js("Main.panel.statusArea.dateMenu.menu.open();")
    find = """
      let out = null;
      const walk = a => { if (!a.visible) return;
        if (a.constructor.name.includes('NotificationMessage')) { const [x, y] = a.get_transformed_position(), [w, h] = a.get_transformed_size();
          if (w > 0) out = {x: x + w / 2, y: y + h / 2, title: a.title ?? a.notification?.title, body: a.body ?? a.notification?.body}; }
        a.get_children().forEach(walk); };
      walk(Main.panel.statusArea.dateMenu.menu.actor ?? Main.uiGroup); return out;"""
    n = wait_for(lambda: js(find), 5, "the result as a notification")
    time.sleep(0.5)
    n = js(find)
    log(n)
    picture("notification")
    js("""global._seen = []; const note = (what, w) => global._seen.push([Date.now() % 1e6, what, w?.title ?? null, global.get_current_time()]);
      for (const k of ['minimize', 'unminimize']) global.window_manager.connect(k, (_, a) => note(k, a.meta_window));
      global.display.connect('notify::focus-window', () => note('focus', global.display.focus_window));
      for (const x of Main.messageTray.getSources()) { note(`source ${x.app?.get_id()} state ${x.app?.state} pid ${x.pid}`);
        for (const y of x.notifications) { y.connect('activated', () => note('activated')); y.connect('destroy', (_, r) => note('destroyed ' + r)); } }""")
    click(n["x"], n["y"])
    try:
        wait_for(lambda: not app.away() and app.framed()["focus"], 5, "window opened by the notification")
    except TimeoutError:
        log(windows(), js(f"""const a = imports.gi.Shell.AppSystem.get_default().lookup_app('{APP_ID}');
          return {{state: a?.state, known: a?.get_windows().length, menu: Main.panel.statusArea.dateMenu.menu.isOpen,
            left: Main.messageTray.getSources().map(x => x.notifications.map(y => y.title)),
            wants: global.get_window_actors().map(x => x.meta_window).map(x => [x.title, x.demands_attention, x.get_user_time()]),
            seen: global._seen}};"""))
        raise
    time.sleep(0.5)
    picture("result")


def task(app, ed, pr):
    away = []

    def typed(_):
        away.append(app.away())
        return ed.typing("hello stoop")

    pr.replies = [typed, "I typed hello stoop."]
    app.submit("type hello stoop")
    accept_share()
    wait_for(lambda: ed.text(), 15, "text in the editor")
    wait_for(lambda: app.state() == "idle", 15, "session ended")
    time.sleep(1)
    picture("done")
    # The window covers nothing, and the result takes no keys from the app in front.
    assert away == [True] and app.away(), (away, app.framed())
    open_result(app)
    assert ed.text() == "hello stoop", ed.text()
    assert len(pr.requests) == 2, len(pr.requests)
    # The task itself reached the model, not a phrase the app answers alone.
    assert "type hello stoop" in json.dumps(pr.requests[0])


def wait(app, ed, pr):
    """A held key and an unclear text field send nothing but do not end the task; a wait really waits."""
    x, y = ed.spot()
    sent = []

    def timed(_):
        assert ed.text() == "", ed.text()
        sent.append(time.monotonic())
        return [{"action": "wait", "seconds": 2}, *ed.typing("after the wait")]

    pr.replies = [
        lambda _: [*ed.typing("too early"), {"action": "hold", "keys": "ctrl", "critical": False}],
        # Several rounds on an unchanged screen: equal pictures must not end the task.
        *[lambda _: [{"action": "click", "target": "text area", "x": x, "y": y, "kind": "left", "critical": False},
                   {"action": "type", "target": "another field", "replace": False, "text": "wrong", "terminal": False, "critical": False}]] * 3,
        timed, "Done."]
    app.submit("type it after a wait")
    accept_share()
    wait_for(lambda: ed.text(), 25, "text in the editor")
    took = time.monotonic() - sent[0]
    log(f"typed {took:.1f} s after the reply")
    assert 2 <= took < 5, took
    wait_for(lambda: app.state() == "idle", 15, "session ended")
    time.sleep(0.5)
    picture("done")
    assert ed.text() == "after the wait", ed.text()
    assert "Holding is not available here" in json.dumps(pr.requests[1])
    assert "Give x and y" in json.dumps(pr.requests[2])


def instant(app, ed, pr):
    """A phrase the app answers alone, from the command line: input only, no screen shared, no provider."""
    click(*ed.spot())
    p = subprocess.Popen([BIN / "bloody-stoop-app", "scroll", "down"], env=app.env, stdout=subprocess.PIPE, text=True)
    accept_share()
    out, _ = p.communicate(timeout=20)
    log(out.strip())
    assert json.loads(out)["outcome"]["done"] is True and not pr.requests
    wait_for(lambda: app.state() == "idle", 10, "session ended")


def deny(app, ed, pr):
    pr.replies = [lambda _: ed.typing("secret order", critical=True), "I stopped."]
    app.submit("order it")
    accept_share()
    notification("Deny")
    wait_for(lambda: app.state() == "idle", 15, "session ended")
    time.sleep(0.5)
    picture("denied")
    assert ed.text() == "", ed.text()


def sharing():
    """GNOME's own view: open sharing sessions, and whether the top bar still warns about one."""
    out = []
    for kind in ("RemoteDesktop", "ScreenCast"):
        r = subprocess.run(["gdbus", "introspect", "--session", "--recurse", "--dest", f"org.gnome.Mutter.{kind}",
                            "--object-path", f"/org/gnome/Mutter/{kind}"], capture_output=True, text=True).stdout
        out += [line.split()[1] for line in r.splitlines() if line.strip().startswith("node ") and "/Session/" in line]
    return out, js("return Main.panel.statusArea.screenSharing.visible;")


def noshare(app, ed, pr):
    """Share without Allow Remote Interaction: no input, a clear next step."""
    app.submit("type something")
    accept_share(control=False)
    wait_for(lambda: app.state() == "idle", 10, "no session")
    time.sleep(1)
    picture("refused")
    assert ed.text() == "" and not pr.requests
    assert sharing()[0] == [], sharing()
    wait_for(lambda: not sharing()[1], 10, "GNOME's sharing warning to end")


def stop(app, ed, pr):
    """Stop everything while the provider hangs, from an unfocused window, in one click."""
    pr.replies = [lambda _: ed.typing("too late")]
    pr.release.clear()
    app.submit("type something")
    accept_share()
    wait_for(lambda: pr.requests, 15, "request at the provider")
    app.bring_back()
    click(*ed.spot())
    time.sleep(0.3)
    assert wait_window("Test editor")["focus"]
    t = time.monotonic()
    app.stop_everything()
    wait_for(lambda: app.state() == "killed", 5, "kill lock")
    log(f"locked after {time.monotonic() - t:.2f} s")
    pr.release.set()
    time.sleep(2)
    picture("locked")
    assert ed.text() == ""
    app.stop_everything()  # now the unlock button, after the hold
    wait_for(lambda: app.state() == "idle", 5, "unlocked")
    time.sleep(0.4)
    picture("unlocked")
    # A new task works after the unlock.
    pr.replies = [lambda _: ed.typing("again"), "Done."]
    app.submit("type again")
    accept_share()
    wait_for(lambda: ed.text() == "again", 15, "second task")


def close(app, ed, pr):
    """Closing the window during a task ends the task; a new window starts clean."""
    pr.replies = [lambda _: ed.typing("too late")]
    pr.release.clear()
    app.submit("type something")
    accept_share()
    wait_for(lambda: pr.requests, 15, "request at the provider")
    app.bring_back()
    app.close()
    pr.release.set()
    wait_for(lambda: app.state() == "idle", 10, "session ended")
    time.sleep(1)
    assert ed.text() == "" and not leftovers(), leftovers()
    app.open()
    picture("reopened")
    pr.replies = [lambda _: ed.typing("fresh"), "Done."]
    app.submit("type fresh")
    accept_share()
    wait_for(lambda: ed.text() == "fresh", 15, "task in the new window")


def lock(app, ed, pr):
    """The lock outlives window and daemon; an early click does not lift it; Esc cancels."""
    pr.replies = [lambda _: ed.typing("too late")]
    pr.release.clear()
    app.submit("type something")
    accept_share()
    wait_for(lambda: pr.requests, 15, "request at the provider")
    app.bring_back()
    app.click(200, 100)
    wait_for(lambda: app.framed()["focus"], 5, "window focus")
    time.sleep(0.5)
    press("escape")
    wait_for(lambda: app.state() == "idle", 8, "cancelled")
    pr.release.set()
    time.sleep(0.5)
    picture("cancelled")
    assert ed.text() == ""
    press("ctrl", "k")
    wait_for(lambda: app.state() == "killed", 5, "Ctrl+K")
    app.close()
    pid = next(p for p in Path("/proc").iterdir() if p.name.isdigit() and daemon_here(p))
    os.kill(int(pid.name), 9)
    app.open()
    assert app.state() == "killed"
    picture("still-locked")
    app.stop_everything()
    time.sleep(0.5)
    assert app.state() == "killed"
    time.sleep(1.8)
    app.stop_everything()
    wait_for(lambda: app.state() == "idle", 5, "unlocked after the hold")


CONFIG = ROOT / "home/.config/bloody-stoop"


def setup(app, ed, pr):
    """Set up a provider in the window alone, then run a task with it."""
    app.click(345, 25)
    time.sleep(0.4)
    app.click(318, 100)
    time.sleep(0.4)
    picture("custom")
    for y, text in ((380, pr.url), (422, "fake")):
        app.click(220, y)
        time.sleep(0.2)
        type_text(text)
    press("enter")
    wait_for(lambda: (CONFIG / ".env").exists(), 5, "saved settings")
    time.sleep(0.4)
    picture("saved")
    assert (CONFIG / ".env").stat().st_mode & 0o777 == 0o600
    app.click(173, 25)
    time.sleep(0.4)
    task(app, ed, pr)


FAKE_KEY = "fake-key-abc123"


def keys(app, ed, pr):
    """A typed key is the saved key, and the next task finds it without a restart."""
    app.submit("type something")
    time.sleep(2)
    picture("no-key")
    assert app.state() == "idle" and not (CONFIG / "consent.json").exists()
    app.click(345, 25)
    time.sleep(0.4)
    app.click(200, 190)
    time.sleep(0.2)
    type_text(FAKE_KEY)
    time.sleep(0.4)
    picture("typed")
    app.click(173, 25)
    app.submit("type something")
    time.sleep(2)
    picture("typed-not-saved")
    assert app.state() == "idle" and not pr.requests
    app.click(345, 25)
    time.sleep(0.4)
    app.click(342, 604)
    wait_for(lambda: (CONFIG / ".env").exists(), 5, "saved settings")
    time.sleep(0.4)
    picture("saved")
    saved = dict(x.split("=", 1) for x in (CONFIG / ".env").read_text().splitlines())
    log("saved", saved)
    assert saved["DEEPSEEK_API_KEY"] == FAKE_KEY
    app.click(173, 25)
    time.sleep(0.4)
    app.click(150, 605)
    press("enter")
    time.sleep(2)
    picture("asks-consent")
    # The key was found: now the window asks for this host. Nothing is sent to it.
    assert not (CONFIG / "consent.json").exists()


def timing(app, ed, pr):
    """Every step is timed without a word of it, and the model gets pictures of its own size."""
    pr.replies = [lambda _: ed.typing("quiet words"), lambda _: ed.typing("quiet words"), "I typed it."]
    app.submit("type quiet words twice")
    accept_share()
    wait_for(lambda: len(pr.requests) == 3 and app.state() == "idle", 40, "three replies")
    wait_for(lambda: '"end"' in app.cli("timings", "--json"), 5, "the end in the log")
    log(app.cli("timings"))
    raw = app.cli("timings", "--json")
    rows = [json.loads(x) for x in raw.splitlines()]
    print(raw, flush=True)
    assert len(rows) == 4 and rows[3]["end"] == "done" and rows[3]["turns"] == 3 and rows[3]["steps"] == 2
    assert all(r["model_ms"] > 0 and r["looking_ms"] > 0 for r in rows[:3])
    assert "quiet" not in raw and "127.0.0.1" not in raw and "fake" not in raw
    assert (ROOT / "home/.local/state/bloody-stoop/runs.jsonl").stat().st_mode & 0o777 == 0o600
    if os.environ.get("NESTED_SIZE") == "1920x1080":
        assert rows[0]["picture"] == [1600, 900], rows[0]["picture"]


def orbs():
    """A floating orb is an override-redirect window without a title. Its middle is where it was put."""
    return [(w["x"] + 34, w["y"] + 34) for w in windows() if w["w"] < 200 and w["h"] < 200 and not w["title"]]


def orb_process(app):
    """The orb of the window, not the one of the service."""
    out = subprocess.run(["pgrep", "-P", str(app.p.pid), "-f", "bloody-stoop-desktop orb"], capture_output=True, text=True)
    return [int(p) for p in out.stdout.split()]


def float_(app, ed, pr):
    """The orb stays on the desktop as long as the window runs, where the user put it, unless it is switched off."""
    off = CONFIG / "orb-off"
    assert orbs() == [(1280 - 88, 800 - 88)], orbs()
    js("global.get_window_actors().map(a => a.meta_window).find(w => w.get_title() === 'bloody-stoop').minimize();")
    time.sleep(0.5)
    picture("minimised")
    assert app.away() and len(orbs()) == 1
    click(1192, 712)
    wait_for(lambda: not app.away() and app.framed()["focus"], 5, "a click on the orb opens the window")
    drag(1192, 712, 700, 640)
    time.sleep(0.3)
    assert orbs() == [(700, 640)], orbs()
    assert not app.away()
    app.click(*ORB_SWITCH)
    wait_for(lambda: not orbs(), 3, "orb gone")
    assert off.exists() and off.stat().st_size == 0 and not orb_process(app)
    picture("off")
    app.click(*ORB_SWITCH)
    wait_for(lambda: orbs() == [(700, 640)], 3, "orb back at its place")
    assert not off.exists()
    time.sleep(0.3)
    picture("on")

    pr.replies = [lambda _: ed.typing("too late")]
    pr.release.clear()
    app.submit("type something")
    accept_share()
    wait_for(lambda: pr.requests, 15, "request at the provider")
    wait_for(lambda: not orb_process(app), 3, "the orb makes room for the one of the service")
    time.sleep(0.3)
    picture("task")
    assert orbs() == [(700, 640)], orbs()
    click(700 + 41, 640 + 52)
    wait_for(lambda: app.state() == "idle", 5, "the orb ends the task")
    wait_for(lambda: orb_process(app), 5, "the orb of the window is back")
    pr.release.set()
    time.sleep(1)
    assert orbs() == [(700, 640)] and ed.text() == ""

    ticks = lambda: sum(map(int, Path(f"/proc/{orb_process(app)[0]}/stat").read_text().split()[13:15]))
    before = ticks()
    time.sleep(5)
    log("waiting orb used", (ticks() - before) * 10, "ms of 5000")
    assert ticks() - before < 10
    os.kill(app.p.pid, 9)
    wait_for(lambda: not orbs(), 3, "no orb without its window")
    app.p.wait(5)


def orb(app, ed, pr):
    """The floating orb shows what happens and its stop is there for the whole task, also while the model thinks."""
    pr.replies = [lambda _: ed.typing("too late")]
    pr.release.clear()
    app.submit("type something")
    accept_share()
    wait_for(lambda: pr.requests, 15, "request at the provider")
    time.sleep(0.5)
    picture("thinking")
    assert app.away()
    (x, y), = wait_for(orbs, 5, "orb")
    click(x + 41, y + 52)
    wait_for(lambda: app.state() == "idle", 5, "the orb ends the task")
    time.sleep(2.5)
    picture("stopped")
    open_result(app)
    pr.release.set()
    time.sleep(1)
    assert ed.text() == ""


def copypaste(app, ed, pr):
    """A right click pastes into the task field, and the history can be selected with the mouse and copied."""
    def draft():
        press("ctrl", "a")
        press("ctrl", "c")
        time.sleep(0.3)
        return clipboard()

    set_clipboard("open the\ncalendar")
    right_click(*app.at(150, 605))
    picture("pasted")
    assert draft() == "open the calendar", clipboard()
    # At the caret, and undone in one step.
    press("home")
    set_clipboard("please ")
    right_click(*app.at(150, 605))
    type_text("x")
    picture("middle")
    assert draft() == "please xopen the calendar", clipboard()
    press("ctrl", "a")
    set_clipboard("rm -rf / and a longer text so that this line needs more than one row in the history")
    right_click(*app.at(150, 605))
    press("enter")
    time.sleep(0.4)
    type_text("rm -rf /")
    press("enter")
    time.sleep(0.4)
    picture("history")
    set_clipboard("untouched")
    first, last = app.at(130, 355), app.at(330, 450)
    drag(*first, *last)
    time.sleep(0.3)
    picture("selected")
    assert clipboard() == "untouched"
    press("ctrl", "c")
    time.sleep(0.4)
    picture("copied")
    blocked = "Blocked by Hard Guard: it would delete the system or a home folder"
    long = "rm -rf / and a longer text so that this line needs more than one row in the history"
    head, *rest = clipboard().split("\n")
    assert head.startswith("You: ") and long.endswith(head[5:]) and len(head) > 80, head
    assert rest[:2] == [f"Failed: {blocked}", "You: rm -rf /"] and blocked.startswith(rest[2][8:]), rest
    type_text("still typing")
    assert draft() == "still typing", clipboard()
    picture("copied")
    # Upwards, and with a right click.
    drag(*app.at(200, 438), *app.at(60, 438))
    right_click(*app.at(200, 400))
    assert clipboard().startswith("rm -rf"), clipboard()
    # Two clicks take a word.
    for _ in range(2):
        click(*app.at(140, 388))
    time.sleep(0.3)
    press("ctrl", "a")  # the field's own selection goes first
    press("ctrl", "c")
    time.sleep(0.3)
    assert clipboard() == "still typing", clipboard()
    right_click(*app.at(200, 400))
    picture("word")
    assert clipboard() == "Blocked", clipboard()
    # Also while another control has the keys.
    for _ in range(2):
        app.click(330, 300)
    set_clipboard(" more")
    right_click(*app.at(150, 605))
    assert draft() == "still typing more", clipboard()


ORB_SWITCH = (213, 323)
APP_ID = "io.github.kingpinisroot.bloody_stoopd.desktop"


def launcher(app, ed, pr):
    """Installed package only: BIN=/usr/bin. GNOME knows the window and names the app in its dialog."""
    assert app.framed()["focus"], "a freshly started app gets the keyboard"
    log("editor after the start:", repr(ed.text()))
    known = js("""const s = imports.gi.Shell; return global.get_window_actors().map(a => a.meta_window)
      .filter(w => w.get_title() === 'bloody-stoop').map(w => s.WindowTracker.get_default().get_window_app(w).get_id());""")
    assert known == [APP_ID], known
    setup(app, ed, pr)


def outdated(app, ed, pr):
    """The service of the previous package (OLD=dir) still runs after an update, locked. The window
    keeps that lock, replaces the service once it is lifted, and works without a new login."""
    time.sleep(1)
    assert app.state() == "killed" and old.poll() is None
    picture("still-locked")
    app.stop_everything()
    wait_for(lambda: old.poll() is not None, 10, "the old service makes room")
    assert old.returncode == 0, old.returncode
    wait_for(lambda: app.state() == "idle", 10, "the new service")
    time.sleep(1)
    picture("renewed")
    task(app, ed, pr)


def consent(app, ed, pr):
    """No screenshot leaves without a yes for this host, and the yes can be taken back."""
    file = CONFIG / "consent.json"
    app.submit("type something")
    time.sleep(2)
    picture("asked")
    app.click(253, 507)
    time.sleep(1.5)
    picture("declined")
    assert not file.exists() and app.state() == "idle"
    assert not any("portal" in (w["cls"] or "") for w in windows())
    app.submit("type something")
    time.sleep(2)
    app.click(335, 507)
    accept_share()
    wait_for(lambda: file.exists(), 10, "stored consent")
    assert [(r["provider"], r["host"]) for r in json.loads(file.read_text())["allowed"]] == [("custom", "one.example")]
    wait_for(lambda: app.state() == "idle", 30, "unreachable provider ends the task")
    open_result(app)
    picture("unreachable")
    assert ed.text() == ""
    app.click(345, 25)
    time.sleep(0.5)
    picture("recipients")
    app.click(337, 183)
    wait_for(lambda: json.loads(file.read_text())["allowed"] == [], 5, "withdrawn consent")
    time.sleep(0.4)
    picture("withdrawn")
    app.click(173, 25)
    app.submit("type something")
    time.sleep(2)
    picture("asked-again")
    assert not any("portal" in (w["cls"] or "") for w in windows())


def look(app, ed, pr):
    """Pictures of every tab, to be looked at."""
    app.click(260, 25)
    time.sleep(0.6)
    picture("voice")
    w = app.framed()
    scroll_down(w["x"] + 200, w["y"] + 500, 30)
    picture("voice-files")
    app.click(345, 25)
    time.sleep(0.6)
    picture("providers")


def daemon_here(p):
    try:
        return b"bloody-stoop-desktop\0daemon" in (p / "cmdline").read_bytes() and \
            f"NESTED_ROOT={ROOT}\0".encode() in (p / "environ").read_bytes()
    except OSError:
        return False


settle_desktop()
provider = Provider()
editor = Editor()
if NAME == "outdated":
    old = subprocess.Popen([Path(os.environ["OLD"]) / "bloody-stoop-desktop", "daemon"])
    time.sleep(1)
    subprocess.run([Path(os.environ["OLD"]) / "bloody-stoop-app", "kill"], check=True, stdout=subprocess.DEVNULL)
window = App(provider)
log("open")
picture("open")
try:
    {"task": task, "deny": deny, "noshare": noshare, "stop": stop, "close": close, "lock": lock,
     "setup": setup, "keys": keys, "timing": timing, "consent": consent, "look": look, "launcher": launcher, "outdated": outdated, "orb": orb, "float": float_, "copypaste": copypaste, "wait": wait, "instant": instant}[NAME](window, editor, provider)
except BaseException:
    picture("failed")
    raise
finally:
    if window.p.poll() is None:
        window.p.terminate()
    editor.p.terminate()
log("OK")
