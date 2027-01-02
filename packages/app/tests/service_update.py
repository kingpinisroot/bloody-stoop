"""The window's watch worker after an update, with real services in a private runtime dir, no desktop needed:
it replaces an idle older service by itself, and only that."""
import json
import os
from pathlib import Path
import select
import shutil
import signal
import socket
import struct
import subprocess
import sys
import tempfile
import threading
import time
import unittest

BIN = Path(os.environ.get("BIN") or Path(__file__).resolve().parents[3] / "target").resolve()


SERVICE = """
import json, os, socket, sys
server = socket.socket(socket.AF_UNIX)
server.bind(sys.argv[1])
os.chmod(sys.argv[1], 0o600)
server.listen()
while True:
    client, _ = server.accept()
    with client, client.makefile("rb") as stream:
        for raw in stream:
            result = json.load(open(sys.argv[2]))
            client.sendall(json.dumps({"jsonrpc": "2.0", "id": json.loads(raw)["id"], "result": result}).encode() + b"\\n")
"""


def own_version():
    return subprocess.run([BIN / "bloody-stoop-desktop", "--version"], capture_output=True, text=True).stdout.split()[1]


class ServiceUpdate(unittest.TestCase):
    def setUp(self):
        self.root = Path(tempfile.mkdtemp(prefix="bsu."))
        for name in ("run", "home", "state", "old"):
            (self.root / name).mkdir(mode=0o700)
        self.sock = self.root / "run/bloody-stoopd/daemon.sock"
        self.env = {"PATH": "/usr/bin:/bin", "HOME": str(self.root / "home"), "XDG_RUNTIME_DIR": str(self.root / "run"),
                    "XDG_STATE_HOME": str(self.root / "state")}
        self.running = []

    def tearDown(self):
        for p in self.running:
            if p.poll() is None:
                p.kill()
            p.communicate()
        try:
            pid = self.service_pid()
            if pid != os.getpid():
                os.kill(pid, signal.SIGKILL)
        except OSError:
            pass
        shutil.rmtree(self.root)

    def old_service(self, version, state="idle"):
        """Stands in for the service of another package: Python under the service's name, with its status answer."""
        self.old_state(version, state)
        file = self.root / "old/bloody-stoop-desktop"
        shutil.copyfile(Path(sys.executable).resolve(), file)
        file.chmod(0o755)
        self.sock.parent.mkdir(mode=0o700, exist_ok=True)
        self.sock.unlink(missing_ok=True)
        p = subprocess.Popen([file, "-c", SERVICE, self.sock, self.root / "old/status"], env={**self.env, "PYTHONHOME": sys.prefix})
        self.running.append(p)
        self.until(lambda: self.status()["version"] == version)
        # As after a package update: the running program is no longer on the disk.
        file.unlink()
        return p

    def old_state(self, version, state):
        text = json.dumps({"state": state, "killed_by": "hotkey" if state == "killed" else None, "kill_generation": 4, "version": version})
        (self.root / "old/new").write_text(text)
        (self.root / "old/new").rename(self.root / "old/status")

    def watch(self):
        p = subprocess.Popen([BIN / "bloody-stoop-app", "--gui-worker", "watch"], env=self.env, stdin=subprocess.DEVNULL,
                             stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, bufsize=0)
        self.running.append(p)
        return p

    def states(self, p, seconds, until=None):
        """What the window is told during that time or until that state, without repetitions."""
        seen, end = [], time.monotonic() + seconds
        while (left := end - time.monotonic()) > 0 and (until is None or seen[-1:] != [until]):
            if select.select([p.stdout], [], [], left)[0]:
                event = json.loads(p.stdout.readline())
                if event["ev"] == "daemon" and seen[-1:] != [event["state"]]:
                    seen.append(event["state"])
        return seen

    def until(self, check, seconds=10):
        end = time.monotonic() + seconds
        while time.monotonic() < end:
            try:
                if check():
                    return
            except OSError:
                pass
            time.sleep(0.02)
        self.fail("timeout")

    def connect(self):
        s = socket.socket(socket.AF_UNIX)
        s.settimeout(5)
        try:
            s.connect(str(self.sock))
        except OSError:
            s.close()
            raise
        return s

    def service_pid(self):
        with self.connect() as s:
            return struct.unpack("3i", s.getsockopt(socket.SOL_SOCKET, socket.SO_PEERCRED, 12))[0]

    def call(self, method, params=None):
        with self.connect() as s, s.makefile("rb") as stream:
            s.sendall(json.dumps({"jsonrpc": "2.0", "id": 1, "method": method, "params": params or {}}).encode() + b"\n")
            line = stream.readline()
        if not line:
            raise ConnectionError("closed")
        reply = json.loads(line)
        return reply.get("result", reply.get("error"))

    def status(self):
        return self.call("daemon.status")

    def test_an_idle_older_service_is_replaced(self):
        for version in ("0.1.0", "0.2.1"):
            with self.subTest(version):
                old = self.old_service(version)
                worker = self.watch()
                self.assertEqual(self.states(worker, 10, "idle")[-2:], ["starting", "idle"])
                self.assertEqual(old.wait(1), -signal.SIGTERM)
                now = self.status()
                self.assertEqual((now["state"], now["version"]), ("idle", own_version()))
                worker.kill()
                os.kill(self.service_pid(), signal.SIGKILL)

    def test_a_service_at_work_or_locked_is_replaced_only_afterwards(self):
        for state in ("active", "busy", "killed"):
            with self.subTest(state):
                old = self.old_service("0.2.1", state)
                worker = self.watch()
                self.assertEqual(self.states(worker, 1.5), ["killed" if state == "killed" else "outdated"])
                self.assertIsNone(old.poll())
                self.old_state("0.2.1", "idle")
                self.assertEqual(self.states(worker, 10, "idle")[-2:], ["starting", "idle"])
                self.assertEqual(old.wait(1), -signal.SIGTERM)
                worker.kill()
                os.kill(self.service_pid(), signal.SIGKILL)

    def test_a_newer_service_is_left_alone(self):
        for version in ("0.10.0", "1.0.0", "", "0.2", "-1.0.0"):
            with self.subTest(version):
                other = self.old_service(version)
                worker = self.watch()
                self.assertEqual(self.states(worker, 1), ["outdated"])
                self.assertIsNone(other.poll())
                worker.kill()
                other.kill()
                other.wait()

    def test_only_the_own_program_is_ended(self):
        """Something else answers at the socket: here this test, which would not survive the signal."""
        self.sock.parent.mkdir(mode=0o700)
        with socket.socket(socket.AF_UNIX) as server:
            server.bind(str(self.sock))
            self.sock.chmod(0o600)
            server.listen()

            def serve():
                while True:
                    try:
                        client, _ = server.accept()
                    except OSError:
                        return
                    with client, client.makefile("rb") as stream:
                        for raw in stream:
                            result = {"state": "idle", "kill_generation": 0, "version": "0.2.0"}
                            client.sendall(json.dumps({"jsonrpc": "2.0", "id": json.loads(raw)["id"], "result": result}).encode() + b"\n")

            thread = threading.Thread(target=serve, daemon=True)
            thread.start()
            states = self.states(self.watch(), 2)
            server.shutdown(socket.SHUT_RDWR)
            thread.join(5)
        self.assertEqual(states[-1], "outdated")


if __name__ == "__main__":
    unittest.main()
