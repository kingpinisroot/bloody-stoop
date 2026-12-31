<p align="center"><img src="assets/bloody-stoop-falcon.jpg" alt="A crystal falcon in a steep crimson dive, the words Bloody Stoop below it" width="440"></p>

# bloody-stoop

**Don't Skydive, stoop — a GNOME Wayland agent written in Blood.**

Give the agent a task and the app can ask a model for a list of actions. A
headless core checks where each click or keystroke would go and which steps
need approval. A separate desktop daemon handles screen capture and input.

**Experimental · Gate 8b remains open.** The text CLI connects the live
components. Tests have verified status and emergency stop between the real
app and daemon in isolation. A complete task with GNOME portals, real input
and an external model provider still needs verification. Starting the app
without arguments opens a GUI with simulated model and desktop backends.

[Try the browser demo](https://kingpinisroot.github.io/bloody-stoop/) ·
[Build the core](#quickstart) · [Test the desktop connection](#desktop-test-package) ·
[Run the checks](#tests)

<p align="center"><img src="assets/control-center.png" alt="The control center in the browser demo, from ready to locked by the kill switch" width="820"></p>
<p align="center"><em>The browser demo uses scripted replies and simulated input.</em></p>

## Which program do I run?

| Program | Role |
| --- | --- |
| [`bloody-stoop`](src/) | Headless NDJSON core. Reads model output, plans steps, applies the Hard Guard and tracks progress. It cannot move your mouse or contact a provider. |
| [`bloody-stoop-app`](packages/app/) | CLI, MCP server and voice sessions. Coordinates the [provider](packages/providers/), the core and the daemon. Keep the core executable beside the app. |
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

**Plan a click.** Start a Safe session and give the planner the position of Calculator:

```bash
printf '%s\n' \
  '{"v":1,"id":"1","op":"planner_init","access":"safe","home":"/home/demo"}' \
  '{"v":1,"id":"2","op":"planner_plan","call":{"id":"a","name":"click","args":{"target":"Calculator","x":120,"y":80,"critical":false}}}' \
  | ./target/bloody-stoop
```

The second reply contains `step.at: [120,80]` and an `input.pointer` click in `step.run`. Your mouse stays put.

**Try the Hard Guard.** The single quotes keep `$HOME` literal. Only the guard reads the command.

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

The local **Ubuntu 26.04 amd64** package reports app version `0.1.0-blood`.
It is specific to the development machine. Even CLI commands require the
matching `/usr/local/lib/libwgpu_native.so`. The installer checks its hash
once. The library remains user-writable outside the package, and its
provenance and licensing records are incomplete. Use a trusted local
account and run all three programs as that user, never as root.

Read the [package guide](packaging/deb/README.md) for prerequisites,
installation and removal. To rebuild locally, run `packaging/deb/build.sh`
from the repository root. It takes the build lock, checks the extracted
package and writes
`target/bloody-stoop_0.1.0~blood+gate8b.20261231.1_amd64.deb`
without installing it. No models, credentials or configuration are bundled.

After installation, start the daemon manually in a GNOME Wayland terminal.

```sh
bloody-stoop-desktop daemon
```

In a second terminal in the same session, check the connection.

```sh
bloody-stoop-app status --json
bloody-stoop-app --help
```

Expect `idle` (exit 0) when ready for requests. `unavailable` (exit 1) means
the app could not reach the daemon. Neither status nor `doctor` verifies
portal access. Use the full `bloody-stoop-app` name even where help shortens
it to `bloody-stoop`. Ctrl+C stops the foreground daemon.

### Before a live task

- **Screen privacy.** A remote model may receive screenshots. Close sensitive
  windows first. `--yes` can persist consent for that provider and canonical
  host even if desktop startup later fails. Action approvals remain separate.
- **Execution.** Jobs run synchronously. The host checks a complete batch
  before dispatch. Background jobs (`wait:false`), timed waits and continuing
  with held input are unsupported. Refusal or failure ends the batch.
  `Unconfirmed` means input may already have occurred. Inspect the desktop
  before repeating an action.
- **Emergency stop.** Run `bloody-stoop-app kill` from another terminal.
  Check for `killed`. A failed request leaves the state uncertain. Use
  `bloody-stoop-app unlock` interactively to confirm the current lock.
  A blocked provider call may still be in progress.
- **Voice.** Microphone capture needs `pw-record` from `pipewire-bin`.
  Check the transcription backend before recording. HTTP transcription
  can send audio off the machine.

## NDJSON v1 stdio protocol

One valid UTF-8 JSON object per line. Send `v: 1`, a unique string `id` and an `op`. Each reply echoes the ID and flushes immediately. The 19 operations share state for the life of the process.

| Group | Operations |
| --- | --- |
| Unpack | `unpack_reset`, `unpack_push`, `unpack_whole` |
| SSE | `sse_reset`, `sse_push`, `sse_finish` |
| Planner | `planner_init`, `planner_begin`, `planner_plan`, `planner_done`, `planner_sync`, `planner_decline`, `planner_state` |
| Guard | `guard_reset`, `guard_check_text`, `guard_check_stroke` |
| Loop | `loop_init`, `loop_prepare_turn`, `loop_ingest_reply` |

End each request with LF. The **1 MiB** limit counts bytes before the line ending. A bad line gets one error reply. EOF exits **0**; an unterminated final line gets an error first. `stdout` carries only JSON. `stderr` is reserved for minimal, redacted diagnostics.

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

**The guard is a seat belt.** It cannot see inside a script file, shell history or encoded text. A host that executes input is part of the trust boundary.

**Prompt injection and secrets.** The prompt treats instructions in screenshots, mail and files as untrusted content. A model can still be fooled. Keep credentials and payment details out of the conversation, let the user enter them directly and keep raw screenshots, typed text and protocol bodies out of logs.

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
'
```

### What has been verified

| Scope | Recorded result and limits |
| --- | --- |
| Workspace | A full run passed 744 tests and skipped 3 voice integrations. Lint exited successfully with advice. Later changes received targeted checks. |
| Host | 17/17 [socket tests](packages/app/tests/host_socket.py) passed against a synthetic server. Separate isolated runs verified real app-to-daemon status and kill without a desktop session. |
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
