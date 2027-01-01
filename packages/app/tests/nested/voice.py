"""Real speech models in the private GNOME session. Microphone and loudspeaker
are stand-ins, so nothing is recorded and nothing makes a sound:

    MODELS=dir PIPER=dir session.sh python3 voice.py

MODELS holds the Parakeet, Silero and Piper files, PIPER the Piper runtime."""
import os
from pathlib import Path
import subprocess
import sys
import time

sys.path.insert(0, str(Path(__file__).parent))
from drive import *  # noqa: E402,F403

BIN = Path(os.environ.get("BIN") or Path(__file__).resolve().parents[4] / "target")
SHOTS = os.environ.get("SHOTS")
MODELS, PIPER = Path(os.environ["MODELS"]), Path(os.environ["PIPER"])
SHARE = ROOT / "home/.local/share/bloody-stoop"
FAKE = ROOT / "bin"
BAR = 37


def say(text, voice, file):
    """Speech as 16 kHz mono floats, with silence around it."""
    wav = ROOT / f"{file}.wav"
    subprocess.run([PIPER / "piper", "-m", MODELS / f"{voice}.onnx", "--espeak_data", PIPER / "espeak-ng-data",
                    "--noise_scale", "0", "--noise_w", "0", "-f", wav],
                   input=text, text=True, check=True, capture_output=True)
    raw = ROOT / f"{file}.raw"
    subprocess.run(["ffmpeg", "-y", "-nostdin", "-v", "error", "-i", wav, "-af", "adelay=1000,apad=pad_dur=2", "-ar", "16000", "-ac", "1", "-f", "f32le", raw],
                   check=True)
    return raw


def tool(name, body):
    f = FAKE / name
    f.write_text(f"#!/usr/bin/env python3\nimport sys, time\n{body}")
    f.chmod(0o755)


def recognised(text, voice, env):
    raw = say(text, voice, "speech")
    # Real time, like a microphone: 512 samples every 32 ms.
    tool("pw-record", f"""
d = open({str(raw)!r}, "rb").read(); t = time.monotonic()
for i in range(0, len(d), 2048):
    sys.stdout.buffer.write(d[i:i + 2048]); sys.stdout.buffer.flush()
    t += 0.032; time.sleep(max(0, t - time.monotonic()))
""")
    p = subprocess.Popen([BIN / "bloody-stoop-app", "voice"], env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    return p


FAKE.mkdir()
SHARE.mkdir(parents=True)
(SHARE / "models").symlink_to(MODELS)
(SHARE / "piper").symlink_to(PIPER)
env = dict(os.environ, PATH=f"{FAKE}:{os.environ['PATH']}")
played = ROOT / "played"
for player in ("pw-play", "pw-cat", "paplay", "aplay"):
    tool(player, f"open({str(played)!r}, 'ab').write(sys.stdin.buffer.read())\n")
settle_desktop()
app = subprocess.Popen([BIN / "bloody-stoop-app"], env=env)
state = lambda: subprocess.run([BIN / "bloody-stoop-app", "status"], env=env, capture_output=True, text=True).stdout
wait_for(lambda: any(w["title"] == "bloody-stoop" and w["h"] == 700 + BAR for w in windows()), 15, "window")
wait_for(lambda: "idle" in state() or "ready" in state(), 10, "daemon")

try:
    # The Voice tab reads aloud with Piper.
    # XWayland adopts the virtual pointer with the first event, which gets lost.
    move(640, 400)
    for _ in range(8):
        press("shift")
    w = next(w for w in windows() if w["title"] == "bloody-stoop")
    click(w["x"] + 260, w["y"] + BAR + 25)
    time.sleep(1)
    if SHOTS:
        shot(f"{SHOTS}/voice-tab.png")
    click(w["x"] + 332, w["y"] + BAR + 273)
    wait_for(lambda: played.exists() and played.stat().st_size > 20_000, 15, "sound from Piper")
    print(f"voice: preview played {played.stat().st_size} bytes", flush=True)

    # The self-test tells a muted microphone from speech and starts nothing.
    speech = str(say("Stoop, scroll down.", "en_US-amy-medium", "check"))
    for source, wanted, code in ((speech, "sound arrives", 0), ("/dev/zero", "only silence", 1)):
        tool("pw-record", f"sys.stdout.buffer.write(open({source!r}, 'rb').read(400_000)); sys.stdout.buffer.flush(); time.sleep(9)\n")
        t = time.monotonic()
        p = subprocess.run([BIN / "bloody-stoop-app", "voice", "--check"], env=env, capture_output=True, text=True, timeout=20)
        print(f"voice --check {time.monotonic() - t:.1f} s: {p.stdout.strip()}", flush=True)
        assert p.returncode == code and wanted in p.stdout and p.stdout.count(": present") == 2, p
    assert "busy" not in state(), state()

    # A spoken command goes through the same dialogs and ends in the same daemon.
    for text, voice in (("Stoop, scroll down.", "en_US-amy-medium"), ("Stoop, scrolle nach unten.", "de_DE-kerstin-low")):
        t = time.monotonic()
        p = recognised(text, voice, env)
        accept_share(timeout=25)
        out, _ = p.communicate(timeout=30)
        print(f"voice: {text} {time.monotonic() - t:.1f} s: {out.strip()}", flush=True)
        assert "heard=1 routed=1 errors=0" in out, out
finally:
    app.terminate()
print("voice OK")
