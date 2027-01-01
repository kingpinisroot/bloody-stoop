"""Real bloody-stoop-desktop daemon in a private runtime dir, no desktop needed:
the kill lock must survive a daemon restart, and only one daemon may listen."""
import json
import os
from pathlib import Path
import shutil
import socket
import subprocess
import sys
import tempfile
import time
import unittest

DAEMON = Path(sys.argv.pop(1) if len(sys.argv) > 1 and not sys.argv[1].startswith("-")
              else Path(__file__).resolve().parents[3] / "target" / "bloody-stoop-desktop").resolve()


class DaemonLock(unittest.TestCase):
    def setUp(self):
        self.root = Path(tempfile.mkdtemp(prefix="bsl."))
        for name in ("run", "home", "state"):
            (self.root / name).mkdir(mode=0o700)
        self.sock = self.root / "run/bloody-stoopd/daemon.sock"
        self.running = []

    def tearDown(self):
        for p in self.running:
            if p.poll() is None:
                p.kill()
            p.wait()
        shutil.rmtree(self.root)

    def spawn(self):
        env = {"PATH": "/usr/bin:/bin", "HOME": str(self.root / "home"), "XDG_RUNTIME_DIR": str(self.root / "run"),
               "XDG_STATE_HOME": str(self.root / "state")}
        p = subprocess.Popen([DAEMON, "daemon"], env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        self.running.append(p)
        return p

    def start(self):
        p = self.spawn()
        end = time.monotonic() + 10
        while time.monotonic() < end:
            try:
                self.call("daemon.status")
                return p
            except OSError:
                time.sleep(0.02)
        self.fail("daemon did not start")

    def call(self, method, params=None):
        with socket.socket(socket.AF_UNIX) as s:
            s.settimeout(5)
            s.connect(str(self.sock))
            s.sendall(json.dumps({"jsonrpc": "2.0", "id": 1, "method": method, "params": params or {}}).encode() + b"\n")
            data = b""
            while not data.endswith(b"\n"):
                chunk = s.recv(65536)
                if not chunk:
                    raise ConnectionError("closed")
                data += chunk
        reply = json.loads(data)
        return reply.get("result", reply.get("error"))

    def test_kill_lock_survives_crash_and_clean_restart(self):
        p = self.start()
        self.assertEqual(self.call("daemon.status")["state"], "idle")
        self.assertEqual(self.call("safety.kill")["state"], "killed")
        before = self.call("daemon.status")
        for stop in (p.kill, None):
            (stop or p.terminate)()
            p.wait(10)
            p = self.start()
            now = self.call("daemon.status")
            self.assertEqual((now["state"], now["killed_by"], now["kill_generation"]),
                             ("killed", "safety.kill", before["kill_generation"]))
        # The restart starts a fresh hold; a wrong generation never unlocks.
        gen = before["kill_generation"]
        self.assertIn("code", self.call("daemon.reset", {"expect": gen}))
        time.sleep(1.6)
        self.assertIn("code", self.call("daemon.reset", {"expect": gen + 1}))
        self.assertEqual(self.call("daemon.reset", {"expect": gen}), {"state": "idle"})
        time.sleep(0.1)
        p.kill()
        p.wait()
        self.start()
        self.assertEqual(self.call("daemon.status")["state"], "idle")
        # Generations never repeat, so an old confirmation stays stale.
        self.call("safety.kill")
        self.assertEqual(self.call("daemon.status")["kill_generation"], gen + 1)

    def test_unreadable_lock_file_locks(self):
        folder = self.root / "state/bloody-stoopd"
        folder.mkdir(mode=0o700)
        for name, text, mode in (("junk", "what", 0o600), ("mode", "open 1", 0o644), ("huge", "locked 1 " + "x" * 9000, 0o600)):
            with self.subTest(name):
                f = folder / "kill-lock"
                f.write_text(text)
                f.chmod(mode)
                p = self.start()
                self.assertEqual(self.call("daemon.status")["state"], "killed")
                p.kill()
                p.wait()
                f.unlink()

    def test_parallel_starts_leave_one_daemon(self):
        for _ in range(5):
            started = [self.spawn() for _ in range(6)]
            time.sleep(1)
            self.assertEqual(self.call("daemon.status")["state"], "idle")
            alive = [p for p in started if p.poll() is None]
            self.assertEqual(len(alive), 1)
            alive[0].terminate()
            alive[0].wait(10)


if __name__ == "__main__":
    unittest.main()
