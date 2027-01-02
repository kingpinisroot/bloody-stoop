<p align="center"><img src="assets/bloody-stoop-falcon.jpg" alt="A crystal falcon in a steep crimson dive, the words Bloody Stoop below it" width="440"></p>

# bloody-stoop

**A desktop agent for GNOME on Wayland, written in Blood.**

Give bloody-stoop a task in plain language. The app asks a model to propose
actions, the core checks each step against your access policy, and a separate
desktop daemon handles screenshots and input. You can also run the planner
offline to see what it would do without moving your mouse.

<p align="center">
  <a href="#desktop-test-package"><img alt="Platform: Linux amd64" src="https://img.shields.io/badge/Platform-Linux%20amd64-FCC624?style=for-the-badge&amp;logo=linux&amp;logoColor=black"></a>
  <a href="#which-program-do-i-run"><img alt="Desktop: GNOME Wayland" src="https://img.shields.io/badge/Desktop-GNOME%20Wayland-4A86CF?style=for-the-badge&amp;logo=gnome&amp;logoColor=white"></a>
  <a href="#quickstart"><img alt="Written in Blood" src="https://img.shields.io/badge/Written%20in-Blood-B91C35?style=for-the-badge"></a>
  <br>
  <a href="#desktop-test-package"><img alt="App version: 0.2.0-blood" src="https://img.shields.io/badge/Version-0.2.0--blood-007EC6?style=for-the-badge"></a>
  <a href="https://github.com/kingpinisroot/bloody-stoop/archive/refs/heads/main.zip"><img alt="Download source code as ZIP" src="https://img.shields.io/badge/Download-Source%20ZIP-238636?style=for-the-badge&amp;logo=github&amp;logoColor=white"></a>
  <a href="https://kingpinisroot.github.io/bloody-stoop/"><img alt="Website: bloody-stoop" src="https://img.shields.io/badge/Website-bloody--stoop-0F766E?style=for-the-badge&amp;logo=githubpages&amp;logoColor=white"></a>
</p>

> **Experimental.** The control center runs real tasks. The whole path, from
> GNOME's dialogs to typed text, passes in a private GNOME session with a
> scripted local model. One first multi-step task with DeepSeek worked on a real
> desktop. Broader testing there is still open.

[Quickstart](#quickstart) · [Desktop setup](#desktop-test-package) ·
[Security](#security) · [Protocol](#ndjson-v1-stdio-protocol) · [Tests](#tests)

<p align="center"><img src="assets/native-app.png" alt="Left: the native control center with a card that says Done, 4 seconds, 1 step. Right: a GNOME notification asks to allow or deny a step, with the floating orb in the corner" width="820"></p>
<p align="center"><em>The native app in a private GNOME test session with a scripted model. Left: a finished task. Right: a step waiting for approval.</em></p>

## Which program do I run?

| Program | Role |
| --- | --- |
| [`bloody-stoop`](src/) | Headless NDJSON core. Reads model output, plans steps, applies the Hard Guard and tracks progress. It cannot move your mouse or contact a provider. |
| [`bloody-stoop-app`](packages/app/) | Control center, CLI, MCP server and voice sessions. Without arguments it opens the window. Coordinates the [provider](packages/providers/), the core and the daemon. Keep the core executable beside the app. |
| [`bloody-stoop-desktop`](packages/desktop/) | GNOME Wayland daemon. Handles portal sessions, PipeWire capture, EIS input, clipboard, approvals and the kill switch over a private Unix socket. |

The workspace also includes the [control center](packages/gui/) and
[voice tools](packages/voice/) for microphone capture, local or HTTP
transcription and speech output. The core uses only Blood’s standard library
with `caps: [.Stdio]`. The desktop stack also needs native libraries and C bindings.

## Quickstart

Try the planner offline, without a desktop session or provider credentials.
From the repository root, use Blood 0.0.26 (`#9278c48e`), Bash and `flock`.
The workspace needs its local package cache. See the
[build prerequisites](packaging/deb/README.md) for the full native stack.

```bash
flock /tmp/bloody-stoop-build.lock bash -ec '
  umask 022
  blood load .
  mkdir -p target
  blood build bloody_stoop.main -o target/bloody-stoop
  chmod 0755 target/bloody-stoop
'
```

### Plan a click

Start a Safe session and give the planner the coordinates of the Calculator icon.

```bash
printf '%s\n' \
  '{"v":1,"id":"1","op":"planner_init","access":"safe","home":"/home/demo"}' \
  '{"v":1,"id":"2","op":"planner_plan","call":{"id":"a","name":"click","args":{"target":"Calculator","x":120,"y":80,"critical":false}}}' \
  | ./target/bloody-stoop
```

The second reply contains `step.at: [120,80]` and an `input.pointer` click in `step.run`. Your mouse stays put.

### Try the Hard Guard

The single quotes keep `$HOME` literal. Only the guard reads the command.

```bash
printf '%s\n' \
  '{"v":1,"id":"1","op":"guard_reset","home":"/home/demo"}' \
  '{"v":1,"id":"2","op":"guard_check_text","text":"rm -rf $HOME/"}' \
  | ./target/bloody-stoop
```

```json
{"v":1,"id":"1","ok":true}
{"v":1,"id":"2","ok":true,"blocked":true,"reason":"it would delete the system or a home folder"}
```

`ok` means the request succeeded. `blocked` tells you what the guard decided.

## Desktop test package

The local **Ubuntu 26.04 amd64** package reports app version `0.2.0-blood`.
It is specific to the development machine. Even CLI commands require the
matching `/usr/local/lib/libwgpu_native.so`. The installer checks its hash
once. The library remains user-writable outside the package, and its
provenance and licensing records are incomplete. Use a trusted local
account and run all three programs as that user, never as root.

Read the [package guide](packaging/deb/README.md) for prerequisites,
installation and removal. To rebuild locally, run `packaging/deb/build.sh`
from the repository root. It takes the build lock, checks the extracted
package and writes
`target/bloody-stoop_0.2.0~blood+local.20270102.2_amd64.deb`
without installing it. No models, credentials or configuration are bundled.

After installation, open **bloody-stoop** from the app menu.

1. The window starts the daemon, or uses the one already running. After an
   update it replaces an older one as soon as that is idle and not locked, so
   closing and reopening the window is enough.
2. Set up a provider under **Providers**. Keys stay in
   `~/.config/bloody-stoop/.env`.
3. Type a task. Before the first screenshot goes to a remote provider, the
   window names the recipient and asks. You can withdraw that under Providers.
4. In GNOME's dialog, switch on **Allow Remote Interaction**, choose a screen
   and press Share.

The text CLI talks to the same daemon. Without the window, start it yourself
with `bloody-stoop-desktop daemon`.

```sh
bloody-stoop-app status --json
bloody-stoop-app --help
```

Expect `idle` (exit 0) when ready for requests. `unavailable` (exit 1) means
the app could not reach the daemon. Neither status nor `doctor` verifies
portal access.

### Before a live task

- **Screen privacy.** A remote model may receive screenshots. Close sensitive
  windows first. `--yes` can persist consent for that provider and canonical
  host even if desktop startup later fails. Action approvals remain separate.
- **Execution.** One task at a time. The host checks a complete batch
  before dispatch. Background jobs (`wait:false`) and holding keys across
  steps are unsupported. The model is told so, and nothing from that batch is
  sent. Refusal or failure ends the task.
  `Unconfirmed` means input may already have occurred. Inspect the desktop
  before repeating an action.
- **Screen sharing hangs.** `xdg-desktop-portal` 1.21.1 can block itself if
  another program leaves D-Bus while a session starts. The window then says
  that GNOME’s screen sharing service did not respond. No input is sent. Try
  again, and if it keeps happening, log out and back in.
- **Emergency stop.** Press **Stop everything** or Ctrl+K in the window, or
  run `bloody-stoop-app kill` and check for `killed`. The lock outlives the
  window and the daemon. Lift it in the window or with
  `bloody-stoop-app unlock`. A failed request leaves the state uncertain.
  `bloody-stoop kill` does nothing: that program is the core.
- **The result.** The window steps aside while a task runs. A notification
  then says Done, Answered, Cancelled, Stopped or Failed. Click it to open the
  window. Done means the model reported success after at least one step that
  ran, so check what matters to you.
- **The orb.** It stays on the desktop as long as the window runs, also while
  the window is minimised. Drag it anywhere and it keeps that place. A click
  opens the window, or ends the speech. While a task runs, only its stop
  reacts. The **Orb** switch turns it off and is remembered, but a task that
  shares the whole screen always shows it for the stop.
- **Copy and paste.** A right click pastes into the task field. Drag over the
  history to select it, then press Ctrl+C or right-click to copy.
- **Timings.** `bloody-stoop-app timings` shows where the last tasks spent
  their time. The log stays on this computer and holds numbers only, no task,
  text, host or picture. `BLOODY_STOOP_TIMINGS=0` turns it off.
- **Voice.** The window reads replies aloud but does not listen. Speak to
  `bloody-stoop-app voice` instead and start with the name: “Stoop, scroll
  down”. It recognises speech locally and needs `pw-record` plus
  `parakeet-ultra-Q8_0.gguf` and `silero-vad-v6.2-F32.gguf` in
  `~/.local/share/bloody-stoop/models`. Links to existing files work.
  `bloody-stoop-app voice --check` lists what is missing and listens for three
  seconds to tell you whether sound arrives. It saves and sends nothing.

## NDJSON v1 stdio protocol

One valid UTF-8 JSON object per line. Send `v: 1`, a unique string `id` and an `op`. Each reply echoes the ID and flushes immediately. The 19 operations share state for the life of the process.

| Group | Operations |
| --- | --- |
| Unpack | `unpack_reset`, `unpack_push`, `unpack_whole` |
| SSE | `sse_reset`, `sse_push`, `sse_finish` |
| Planner | `planner_init`, `planner_begin`, `planner_plan`, `planner_done`, `planner_sync`, `planner_decline`, `planner_state` |
| Guard | `guard_reset`, `guard_check_text`, `guard_check_stroke` |
| Loop | `loop_init`, `loop_prepare_turn`, `loop_ingest_reply` |

End each request with LF. The **1 MiB** limit counts bytes before the line ending. A bad line gets one error reply. At EOF, the core reports any unterminated final line as an error before exiting with code **0**. `stdout` carries only JSON. `stderr` is reserved for minimal, redacted diagnostics.

See the [wire contract](docs/STDIO_PROTOCOL.md) for request fields, error codes and the order in which to report completed steps.

## Security

<p align="center"><img src="assets/hard-guard.png" alt="bloody-stoop Hard Guard blocking rm -rf $HOME/ across Hard guard, Safe mode and Full Access" width="820"></p>

Blood’s Algebraic Effects separate two decisions. `AccessPolicy` decides when to ask. `HardGuard` checks text and keystrokes together, remembering what was typed since Enter. Both access modes use `HardGuard.Strict`. **Full Access and user approval cannot override a block.**

| Action | Safe | Full Access |
| --- | --- | --- |
| Ordinary named click | Asks if flagged | Usually proceeds |
| Send, publish or install | Asks | Usually proceeds |
| Delete, format, reset, buy or pay | Asks | Asks |
| Risky command such as `sudo` | Asks | Asks |
| Command caught by the Hard Guard | Blocks | Blocks |

Only the JSON boolean `false` clears the model’s critical flag. A host must stop on `step.error` or `hard_guard_blocked`, get approval for `ask` and report only steps that actually ran via `planner_done`.

**Where will the text go?** If the field doesn’t match the last click, the [planner](src/planner.blood) locks coordinate-free `type` and Enter. Planning a click or placed `type` with exact `x`, `y` clears `refusing`. Confirming that it ran clears `refused`. No key, including Super, Tab or Ctrl+L, clears the lock.

With no remembered focus and no lock, omitting `target` allows typing at the current focus. Explicitly sending an empty, whitespace-only or non-string target sets both flags. With remembered focus, only Safe can reuse that spot for an omitted target or `""`, and it asks first.

**Guard limitations.** The guard cannot inspect a script file, shell history or encoded text. A host that executes input is part of the trust boundary.

**Prompt injection and secrets.** The prompt treats instructions in screenshots, mail and files as untrusted content. A model can still be fooled. Keep credentials and payment details out of the conversation, let the user enter them directly and keep raw screenshots, typed text and protocol bodies out of logs. Free model text appears only in the local window, without control characters and never in a log. The CLI, MCP and voice print fixed messages.

## How a task moves through the core

1. The [unpacker](src/unpacker.blood) assembles streamed SSE and JSON fragments.
   The [planner](src/planner.blood) maps screenshot coordinates to screen
   pixels and checks each step with the [guard](src/guard.blood).
2. The app requests any necessary approval before the first input and reports
   the results in order. Streaming a reply does not trigger early input.
3. The [loop](src/loop.blood) keeps two screenshots by default
   (`max_pictures` ranges from 1 to 10). The opening sentence on action turns
   serves as working memory. [Progress checks](src/reliability.blood) catch
   repeated actions and stalled screens. [Claim checks](src/claims.blood)
   look for premature reports of success.

## Tests

With the native dependencies installed, build the core first using the
[Quickstart](#quickstart). Provider tests require a current core with safe
permissions. Run the following from the repository root.

```bash
flock /tmp/bloody-stoop-build.lock bash -ec '
  umask 022
  blood check
  blood build bloody_stoop_app.main -o target/bloody-stoop-app
  blood build bloody_stoop_desktop.main -o target/bloody-stoop-desktop
  blood test --show-output
  blood lint
  python3 packages/app/tests/host_socket.py -v
  python3 packages/app/tests/daemon_lock.py -v
  python3 packages/app/tests/service_update.py -v
'
packages/app/tests/nested/session.sh python3 packages/app/tests/nested/window.py task
```

### What has been verified

| Scope | Recorded result and limits |
| --- | --- |
| Workspace | A full run passed 811 tests and skipped 3 voice integrations. Those 3 passed separately with the real speech models. Lint exited successfully with advice. |
| Host | 17/17 [socket tests](packages/app/tests/host_socket.py) passed against a synthetic server, and 3/3 [lock tests](packages/app/tests/daemon_lock.py) against the real daemon. 4/4 [update tests](packages/app/tests/service_update.py) replaced a stand-in for an older daemon with the real one. |
| Control center | [Scenarios](packages/app/tests/nested/window.py) in a private headless GNOME session passed with the real window, daemon and GNOME dialogs: task, timed wait, instant command, denial, missing permission, emergency stop, closing mid-task, restart, setup, consent, changing keys, the result notification, the orb on the desktop and its stop, copy and paste, and taking over from the daemon of the previous package. The model was a scripted local server. |
| Package | Upgrade, removal, fresh install and start from the app menu passed in a disposable copy of the system. |
| Voice | Synthetic German and English speech ran a command through the real recognition models, and the microphone check told speech from silence. No microphone was used. |
| Core vs [stoop](https://github.com/kingpinisroot/stoop) at `b74bb2e` | [823 replays](harness/replay_results.json) produced 813 identical and 10 stricter results. No looser decisions in 800,000 fuzz sequences across 4,257,359 operations. |
| Earlier [DeepSeek streaming checks](harness/smoke_results.json) | 25/25 runs passed with recorded screenshots and mock input. These measured model replies through the core, leaving the live desktop path untested. |

<details>
<summary><b>Repeat the optional core comparisons</b></summary>

Use Node.js 24, `rustc` and a read-only stoop checkout at `b74bb2e`.
Check local paths in [lib.mjs](harness/lib.mjs) and
[oracle_guard.rs](harness/oracle_guard.rs) first. The runners overwrite
their results.

```bash
flock /tmp/bloody-stoop-build.lock node harness/run_replay.mjs
flock /tmp/bloody-stoop-build.lock node harness/fuzz.mjs --seqs 800000 --seed 20261230
```

The optional [live harness](harness/smoke_live.mjs) sends recorded screenshots
to a configured provider and can incur charges.

</details>

## Reference

Based on [stoop](https://github.com/kingpinisroot/stoop) at `b74bb2e`. [Try the bloody-stoop demo and Hard Guard playground](https://kingpinisroot.github.io/bloody-stoop/).
