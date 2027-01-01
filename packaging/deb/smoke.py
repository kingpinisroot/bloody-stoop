"""Only NDJSON initialization and daemon.status, in a private runtime."""
import json
from pathlib import Path
import stat
import subprocess
import sys
import tempfile
import time

root = Path(sys.argv[1]).absolute()
binary = root / "usr/bin"
core = binary / "bloody-stoop"
app = binary / "bloody-stoop-app"
desktop = binary / "bloody-stoop-desktop"
assert root.resolve() == root
assert set(binary.iterdir()) == {core, app, desktop}
assert not any(p.is_symlink() for p in root.rglob("*"))
for path in binary.iterdir():
    assert path.is_file() and stat.S_IMODE(path.stat().st_mode) == 0o755

app_id = "io.github.kingpinisroot.bloody_stoopd"
launcher = (root / f"usr/share/applications/{app_id}.desktop").read_text().splitlines()
assert "Exec=bloody-stoop-app" in launcher and f"Icon={app_id}" in launcher
for size in (64, 128):
    icon = root / f"usr/share/icons/hicolor/{size}x{size}/apps/{app_id}.png"
    assert icon.read_bytes()[16:24] == size.to_bytes(4, "big") * 2

with tempfile.TemporaryDirectory(dir=root.parent) as tmp:
    home = Path(tmp)
    env = dict(HOME=tmp, XDG_RUNTIME_DIR=tmp, XDG_CONFIG_HOME=tmp + "/config",
               XDG_STATE_HOME=tmp + "/state", DBUS_SESSION_BUS_ADDRESS="disabled:")
    opts = dict(env=env, cwd=home, stdout=subprocess.PIPE, text=True)
    init = dict(v=1, id="smoke", op="loop_init", task="Test", access="safe", home=tmp)
    reply = subprocess.run([core], input=json.dumps(init) + "\n", timeout=5,
                           check=True, **opts)
    assert json.loads(reply.stdout) == dict(v=1, id="smoke", ok=True)

    def status(code, state):
        result = subprocess.run([app, "status", "--json"], stdin=subprocess.DEVNULL,
                                timeout=5, **opts)
        assert result.returncode == code and json.loads(result.stdout)["state"] == state
        print(f"status --json: {state}, exit {code}")

    status(1, "unavailable")
    daemon = subprocess.Popen([desktop, "daemon"], stdin=subprocess.DEVNULL, **opts)
    try:
        sock = home / "bloody-stoopd/daemon.sock"
        deadline = time.monotonic() + 5
        while not sock.is_socket():
            assert daemon.poll() is None and time.monotonic() < deadline
            time.sleep(0.02)
        assert stat.S_IMODE(sock.parent.stat().st_mode) == 0o700
        assert stat.S_IMODE(sock.stat().st_mode) == 0o600
        status(0, "idle")
    finally:
        daemon.terminate()
        try:
            daemon.wait(timeout=5)
        except subprocess.TimeoutExpired:
            daemon.kill()
            daemon.wait()
            raise
    assert daemon.returncode == 0
