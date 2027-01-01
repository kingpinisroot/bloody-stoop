"""Run under the project build lock, using only private synthetic endpoints."""
import json
import os
from pathlib import Path
import select
import socket
import subprocess
import tempfile
import threading
import unittest

APP = Path("target/bloody-stoop-app").resolve()


def start_info_reply(capture):
    """The real daemon session.start success payload (desktop start_info):
    empty monitors are only valid for input-only sessions."""
    monitors = [{"x": 0, "width": 1600, "height": 900,
                 "desktop": {"x": 0, "y": 0, "width": 1600, "height": 900}}] if capture else []
    return {"width": 1600, "height": 900, "monitors": monitors,
            "token_used": False, "clipboard": False, "portal_ms": 3, "start_ms": 2}


class SocketTest(unittest.TestCase):
    def run_case(self, mode=0o600, stall=False, symlink=False, command="kill", runtime_mode=0o700, malformed=False, reject_start=False, invalid_start=False, dimensions=None, input_reply=None):
        with tempfile.TemporaryDirectory(dir=".") as rt, socket.socket(socket.AF_UNIX) as server:
            root = Path(rt).resolve()
            root.chmod(runtime_mode)
            directory = root / "bloody-stoopd"
            if symlink:
                (root / "other").mkdir(mode=0o700)
                directory.symlink_to(root / "other")
            else:
                directory.mkdir(mode=0o700)
            path = directory / "daemon.sock"
            server.bind(str(path))
            path.chmod(mode)
            server.listen()
            server.settimeout(0.5)
            methods = []
            sessions = []
            stopped = threading.Event()

            def run():
                try:
                    client, _ = server.accept()
                except TimeoutError:
                    return
                with client, client.makefile("rb") as stream:
                    for raw in stream:
                        request = json.loads(raw)
                        methods.append(request["method"])
                        if request["method"] == "session.start":
                            sessions.append(request["params"])
                        if stall:
                            stopped.wait(6)
                            return
                        result = {"state": "killed", "closed": True, "kill_ms": 1}
                        if request["method"] == "session.start":
                            result = start_info_reply(bool(request["params"].get("capture", False)))
                            if dimensions is not None:
                                result.update(width=dimensions[0], height=dimensions[1])
                        if request["method"].startswith("input."):
                            result = {"input_ms": 1}
                        if request["method"] == "safety.confirm":
                            result = {"allowed": False, "changed": False, "held": []}
                        if request["method"] == "session.stop":
                            result = {"stopped": True}
                        if request["method"] == "daemon.status":
                            result = {"state": "idle"}
                        if malformed:
                            result = {"state": "idle"}
                        if invalid_start and request["method"] == "session.start":
                            result = {"state": "killed", "closed": True, "kill_ms": 1}
                        reply = dict(jsonrpc="2.0", id=request["id"], result=result)
                        if input_reply is not None and request["method"].startswith("input."):
                            reply = dict(jsonrpc="2.0", id=request["id"], **input_reply)
                        if reject_start and request["method"] == "session.start":
                            reply = dict(jsonrpc="2.0", id=request["id"],
                                         error={"code": -32003, "message": "synthetic-private"})
                        client.sendall((json.dumps(reply) + "\n").encode())

            thread = threading.Thread(target=run)
            thread.start()
            try:
                proc = subprocess.run([APP, command], timeout=5, capture_output=True,
                                      stdin=subprocess.DEVNULL, env={"XDG_RUNTIME_DIR": str(root), "HOME": str(root)})
            finally:
                stopped.set()
                thread.join()
            if command == "scroll down":
                self.assertEqual(len(sessions), 1)
                self.assertIs(sessions[0]["input"], True)
                self.assertIs(sessions[0]["capture"], False)
            if command == "press delete":
                self.assertIn(b"declined", proc.stdout)
                self.assertNotIn(b'"done":true', proc.stdout)
            if reject_start:
                self.assertIn(b"Allow Remote Interaction", proc.stdout)
                self.assertNotIn(b"synthetic-private", proc.stdout + proc.stderr)
                self.assertNotIn(b"approval unavailable", proc.stdout)
            if invalid_start:
                self.assertEqual(len(sessions), 1)
                self.assertIn(b"session start was not confirmed", proc.stdout)
                self.assertNotIn(b'"done":true', proc.stdout)
            if input_reply is not None:
                self.assertIn(b'"result":"Unconfirmed."', proc.stdout)
                self.assertIn(b'Unconfirmed:', proc.stdout)
                self.assertNotIn(b'Not executed', proc.stdout)
                self.assertNotIn(b'synthetic-private', proc.stdout + proc.stderr)
            return proc.returncode, methods

    def test_zero_input_region(self):
        for dims in [(0, 0), (0, 900), (1600, 0)]:
            with self.subTest(dims=dims):
                self.assertEqual(self.run_case(command="scroll down", dimensions=dims),
                                 (1, ["session.start"]))

    def test_uncertain_input_replies(self):
        for reply in [{"result": {"state": "killed"}}, {"result": {"held": []}},
                      {"error": {"message": "synthetic-private"}},
                      {"error": {"code": -32005, "message": "synthetic-private"}}]:
            with self.subTest(reply=reply):
                code, methods = self.run_case(command="scroll down", input_reply=reply)
                self.assertEqual(code, 1)
                expected = ["session.start", "input.pointer"]
                # Malformed envelopes close the connection immediately.
                if "error" not in reply or "code" in reply["error"]:
                    expected.append("session.stop")
                self.assertEqual(methods, expected)

    def test_instant_session_rejected(self):
        self.assertEqual(self.run_case(command="scroll down", reject_start=True), (1, ["session.start"]))

    def test_instant_invalid_start_ok_rejected(self):
        self.assertEqual(self.run_case(command="scroll down", invalid_start=True),
                         (1, ["session.start"]))

    def test_unlock_terminal_requires_confirmed_reset(self):
        for state, answer, reset, code, generation in [
            ("idle", None, None, 0, 7),
            ("unknown", None, None, 1, 7),
            ("killed", b"n", None, 1, 7),
            ("killed", b"", None, 1, 7),
            ("killed", b"yes", "busy", 1, 7),
            ("killed", b"yes", "stale", 1, 7),
            ("killed", b"yes", "killed", 1, 7),
            ("killed", b"yes", "idle", 0, 7),
            ("killed", b"yes", "idle", 0, 2**64 - 1),
            ("killed", None, None, 1, None),
        ]:
            with self.subTest(state=state, answer=answer, reset=reset), \
                    tempfile.TemporaryDirectory(dir=".") as rt, socket.socket(socket.AF_UNIX) as server:
                root = Path(rt).resolve()
                directory = root / "bloody-stoopd"
                directory.mkdir(mode=0o700)
                path = directory / "daemon.sock"
                server.bind(str(path))
                path.chmod(0o600)
                server.listen()
                server.settimeout(1)
                master, slave = os.openpty()
                try:
                    with subprocess.Popen([APP, "unlock"], stdin=slave, stdout=slave,
                                          stderr=subprocess.PIPE, env={"HOME": rt, "XDG_RUNTIME_DIR": str(root)}) as job:
                        try:
                            client, _ = server.accept()
                            with client, client.makefile("rb") as stream:
                                client.settimeout(2)
                                def reply(method, result):
                                    req = json.loads(stream.readline())
                                    self.assertEqual(req["method"], method)
                                    if method == "daemon.reset":
                                        self.assertEqual(req["params"], {"expect": generation})
                                    else:
                                        self.assertEqual(req["params"], {})
                                    msg = dict(jsonrpc="2.0", id=req["id"])
                                    if result == "busy":
                                        msg["error"] = {"code": -32007, "message": "synthetic-private"}
                                    elif result == "stale":
                                        msg["error"] = {"code": -32010, "message": "synthetic-private"}
                                    else:
                                        payload = {"state": result}
                                        if method == "daemon.status" and result == "killed":
                                            payload["kill_generation"] = generation
                                        msg["result"] = payload
                                    client.sendall((json.dumps(msg) + "\n").encode())

                                reply("daemon.status", state)
                                if answer is not None:
                                    self.assertTrue(select.select([master], [], [], 2)[0])
                                    self.assertIn(b"[y/N]", os.read(master, 4096))
                                    self.assertFalse(select.select([client], [], [], 0)[0])
                                    os.write(master, answer + b"\n")
                                if reset:
                                    reply("daemon.reset", reset)
                                self.assertEqual(stream.readline(), b"")
                                _, err = job.communicate(timeout=2)
                                self.assertEqual(job.returncode, code)
                                self.assertTrue(select.select([master], [], [], 1)[0])
                                out = os.read(master, 4096)
                                if generation is None:
                                    self.assertNotIn(b"[y/N]", out)
                                self.assertNotIn(b"synthetic-private", out + err)
                                self.assertEqual(b"Unlocked" in out, reset == "idle")
                                self.assertFalse(select.select([server], [], [], 0)[0])
                        finally:
                            if job.poll() is None:
                                job.kill()
                finally:
                    os.close(slave)
                    os.close(master)

    def test_unlock_without_tty_never_connects(self):
        self.assertEqual(self.run_case(command="unlock"), (1, []))

    def test_kill_while_approval_pending(self):
        with tempfile.TemporaryDirectory(dir=".") as rt, socket.socket(socket.AF_UNIX) as server:
            root = Path(rt).resolve()
            directory = root / "bloody-stoopd"
            directory.mkdir(mode=0o700)
            path = directory / "daemon.sock"
            server.bind(str(path))
            path.chmod(0o600)
            server.listen()
            server.settimeout(3)
            env = {"XDG_RUNTIME_DIR": str(root), "HOME": str(root)}

            def answer(sock, request, result):
                reply = dict(jsonrpc="2.0", id=request["id"], result=result)
                sock.sendall((json.dumps(reply) + "\n").encode())

            with subprocess.Popen([APP, "press delete"], env=env, stdin=subprocess.DEVNULL,
                                  stdout=subprocess.PIPE, stderr=subprocess.PIPE) as job:
                client, _ = server.accept()
                with client, client.makefile("rb") as stream:
                    client.settimeout(3)
                    start = json.loads(stream.readline())
                    self.assertEqual(start["method"], "session.start")
                    self.assertTrue(start["params"]["capture"] and start["params"]["input"])
                    answer(client, start, start_info_reply(start["params"].get("capture", False)))
                    prompt = json.loads(stream.readline())
                    self.assertEqual(prompt["method"], "safety.confirm")
                    with subprocess.Popen([APP, "kill"], env=env, stdout=subprocess.PIPE,
                                          stderr=subprocess.PIPE) as kill:
                        emergency, _ = server.accept()
                        with emergency, emergency.makefile("rb") as control:
                            emergency.settimeout(3)
                            request = json.loads(control.readline())
                            self.assertEqual(request["method"], "safety.kill")
                            answer(emergency, request, {"state": "killed", "closed": True})
                        kill.communicate(timeout=3)
                        self.assertEqual(kill.returncode, 0)
                    error = dict(jsonrpc="2.0", id=prompt["id"],
                                 error={"code": -32000, "message": "synthetic-private"})
                    client.sendall((json.dumps(error) + "\n").encode())
                    stop = json.loads(stream.readline())
                    self.assertEqual(stop["method"], "session.stop")
                    answer(client, stop, {"stopped": False})
                out, err = job.communicate(timeout=3)
                self.assertEqual(job.returncode, 1)
                self.assertNotIn(b"synthetic-private", out + err)
                self.assertNotIn(b"declined", out)
                self.assertNotIn(b'"done":true', out)

    def test_kill(self):
        self.assertEqual(self.run_case(), (0, ["safety.kill"]))

    def test_stalled(self):
        self.assertEqual(self.run_case(stall=True), (1, ["safety.kill"]))

    def test_scroll_without_capture(self):
        self.assertEqual(self.run_case(command="scroll down"),
                         (0, ["session.start", "input.pointer", "session.stop"]))

    def test_real_core_denied(self):
        self.assertEqual(self.run_case(command="press delete"),
                         (1, ["session.start", "safety.confirm", "session.stop"]))

    def test_unconfirmed_kill(self):
        self.assertEqual(self.run_case(malformed=True), (1, ["safety.kill"]))

    def test_status(self):
        self.assertEqual(self.run_case(command="status"), (0, ["daemon.status"]))

    def test_status_unavailable_cli_missing_socket_and_refused_connection(self):
        expected_json = '{"state":"unavailable","killed_by":null,"version":null}\n'
        with tempfile.TemporaryDirectory(dir=".") as rt:
            root = Path(rt).resolve()
            root.chmod(0o700)
            env = {"XDG_RUNTIME_DIR": str(root), "HOME": str(root),
                   "XDG_CONFIG_HOME": str(root / "cfg")}
            directory = root / "bloody-stoopd"
            directory.mkdir(mode=0o700)
            path = directory / "daemon.sock"
            for mode in ("missing", "refused"):
                if mode == "refused":
                    stale = socket.socket(socket.AF_UNIX)
                    stale.bind(str(path))
                    stale.close()
                    path.chmod(0o600)
                text = subprocess.run([APP, "status"], timeout=5, capture_output=True,
                                      text=True, stdin=subprocess.DEVNULL, env=env)
                self.assertEqual(text.returncode, 1, text)
                self.assertEqual(
                    text.stdout.strip(),
                    'unavailable: daemon is not reachable. If it is not running, open bloody-stoop from the app menu, or run "bloody-stoop-desktop daemon".',
                )
                as_json = subprocess.run([APP, "status", "--json"], timeout=5,
                                         capture_output=True, text=True,
                                         stdin=subprocess.DEVNULL, env=env)
                self.assertEqual(as_json.returncode, 1)
                self.assertEqual(as_json.stdout, expected_json)

    def test_runtime_mode(self):
        self.assertEqual(self.run_case(runtime_mode=0o755), (1, []))

    def test_bad_mode(self):
        self.assertEqual(self.run_case(mode=0o660), (1, []))

    def test_symlink(self):
        self.assertEqual(self.run_case(symlink=True), (1, []))


if __name__ == "__main__":
    unittest.main()
