<p align="center"><img src="assets/bloody-stoop-falcon.jpg" alt="A crystal falcon in a steep crimson dive, the words Bloody Stoop below it" width="440"></p>

# bloody-stoop

**Don't Skydive, stoop — rewritten in pure-std Blood.**

Pipe in a model’s reply. One native binary turns it into desktop steps, asks before risky ones and stops commands that could wipe your machine.

**[Try the demo in your browser](https://kingpinisroot.github.io/bloody-stoop/)** or build the headless core in the **[Quickstart](#quickstart)**.

```bash
flock /tmp/bloody-stoop-build.lock blood build bloody_stoop.main -o target/bloody-stoop
```

<p align="center"><img src="assets/control-center.png" alt="The bloody-stoop control center: ready, listening, acting on a calculator task and locked by the kill switch" width="820"></p>
<p align="center"><em>Stage 2 target: the GNOME Wayland control center, shown here in the browser demo.</em></p>

> **Stage 1 complete.** Blood 0.0.26 (`#9278c48e`), Clang 21.1.8. One 987 KB native binary, `caps: [.Stdio]`, zero external dependencies. Today the host supplies screenshots, talks to the model and delivers input. Wayland, D-Bus, `libei`, AT-SPI and Piper come in Stage 2.

## Quickstart

You need Blood 0.0.26, Bash and `flock`. From the repository root, run the checks and build under one lock:

```bash
flock /tmp/bloody-stoop-build.lock bash -c '
  blood load . &&
  blood check &&
  blood test --show-output &&
  blood lint &&
  mkdir -p target &&
  blood build bloody_stoop.main -o target/bloody-stoop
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

<details>
<summary><b>Compare with stoop: oracle replay, differential fuzzing and live smoke tests</b></summary>

The optional harness uses Node.js 24, `rustc` and a read-only checkout of stoop at `b74bb2e`. Check the absolute paths in [lib.mjs](harness/lib.mjs), [oracle_guard.rs](harness/oracle_guard.rs) and [smoke_live.mjs](harness/smoke_live.mjs) first. The runners overwrite their result files.

```bash
flock /tmp/bloody-stoop-build.lock node harness/run_replay.mjs
flock /tmp/bloody-stoop-build.lock node harness/fuzz.mjs --seqs 800000 --seed 20261230
```

The live run uses stoop’s configured DeepSeek provider. It sends recorded screenshots to the provider, may incur charges and mocks every desktop action.

```bash
flock /tmp/bloody-stoop-build.lock node harness/smoke_live.mjs
```

</details>

<details>
<summary><b>Stage 2: put the desktop in the same native binary</b></summary>

The plan is to use the GNOME Wayland portals over D-Bus: ScreenCast for pictures, RemoteDesktop with EIS and `libei` for input, and Clipboard for text — keeping AT-SPI off like stoop so desktop apps stay glitch-free. The control center, floating orb and Piper text-to-speech will share the binary with the core.

</details>

## What it does in numbers

| Stage 1 | Result |
| --- | --- |
| Native binary | **987 KB** · `caps: [.Stdio]` |
| Blood tests | **277/277** passed · **0** lint findings |
| Replay against stoop | **823/823** cases · **0** looser |
| Differential fuzzing | **800,000** sequences · **4,257,359** operations · **0** looser |
| Live streaming | **25/25** runs · **920 ms** median time to first token · **93.6 %** prompt cache hit rate |

See [Measured](#measured) for the conditions and breakdown.

## Architecture

```text
 Stage 1 host                    bloody-stoop · one native Blood binary
                          +------------------------------------------------+
 model stream, shot IDs   | caps: [.Stdio]                                 |
 and execution results -->| stdin -> stdio -> unpacker -> planner <-> loop |
                          |                                |               |
 plans, questions and  <--| stdout <- stdio       Algebraic Effects        |
 final answers            |                       HardGuard + AccessPolicy |
                          +------------------------------------------------+
 Stage 2 target: GNOME Wayland via ScreenCast, RemoteDesktop/EIS and Clipboard
```

- [main](src/main.blood) wires up the effects. [stdio](src/stdio.blood) reads and writes [NDJSON v1](docs/STDIO_PROTOCOL.md). The [package manifest](package.blood) caps host I/O at stdio.
- [unpacker](src/unpacker.blood) turns fragments of server-sent events (SSE) and `act` arguments into complete calls.
- [planner](src/planner.blood) maps screenshot coordinates to screen pixels, tracks focus and held keys, and checks each step with the [Hard Guard](src/guard.blood).
- [loop](src/loop.blood) prepares the next turn, reconciles streamed actions with the finished reply and checks [progress](src/reliability.blood) and [completion claims](src/claims.blood).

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

## Speed & loop reliability

- **Start before the reply ends.** A host can run a complete, checked action while the model is still writing the next one. The loop reconciles that prefix with the final reply so a click runs once. A broken stream disables early execution for the retry.
- **Keep the prompt small.** The slim GNOME system prompt stays separate from the task. The first user turn quotes `previous` as context. The loop keeps the newest two screenshots by default (`max_pictures`, clamped to `1..=10`) and returns the IDs it pruned.
- **Remember what matters.** The prompt asks for one short opening sentence as working memory on action turns. The final answer skips the “what I see” line so it fits a bubble and reads aloud quickly.
- **Know when to stop.** [reliability.blood](src/reliability.blood) spots repeated actions, unchanged screens and cycles. It suggests another approach, then stops a stalled run. [claims.blood](src/claims.blood) checks what the model says it did. Its Unicode NFC and case-folding checks matched V8 in **3,656/3,656** cases.

## Measured

Stage 1 used stoop `b74bb2e` as the reference. “Looser” means Blood allowed something the reference would have questioned or refused, or asked where it would have refused. The [replay results](harness/replay_results.json) distinguish stricter decisions from identical ones.

The [live smoke results](harness/smoke_results.json) cover DeepSeek streams with recorded screenshots and mock input. Times are per completed model reply, including the network. They don’t measure desktop latency.

| Check | Stage 1 result |
| --- | --- |
| Native build | **987 KB**, `caps: [.Stdio]`, zero external dependencies |
| Blood tests and lint | **277/277** passed, **0** lint findings |
| Oracle replay | **823/823**: 813 identical, 10 stricter, **0 looser** |
| Differential fuzzing, seed `20261230` | **800,000** sequences, 4,257,359 operations, **0 looser** |
| Unicode claims vs V8 | **3,656/3,656** matched |
| Hard Guard and mutation tests | **146/146** direct, **292/292** through the planner, **0** bypasses; **26/26** mutants caught |
| Live streams | **25/25** passed, 48 completed replies, 4/4 abort recoveries, 0 protocol errors, 0 crashes |
| Time to first token / total reply | First token: min 613 ms, **p50 920 ms**, p95 1,123 ms, max 1,196 ms. Total: p50 1,172 ms, p95 1,424 ms |
| Prompt cache | **93.6 %** hit rate, 202,617 / 216,498 input tokens |
| Independent read-only audits | **2/2** approved: code and security |

## Tests

Run from the root. The [Quickstart](#quickstart) runs the Blood checks in order and lists the optional harness prerequisites.

| Check | Command |
| --- | --- |
| Load | `flock /tmp/bloody-stoop-build.lock blood load .` |
| Type and ownership checks | `flock /tmp/bloody-stoop-build.lock blood check` |
| Unit and integration tests | `flock /tmp/bloody-stoop-build.lock blood test --show-output` |
| Lint | `flock /tmp/bloody-stoop-build.lock blood lint` |
| Native build | `mkdir -p target && flock /tmp/bloody-stoop-build.lock blood build bloody_stoop.main -o target/bloody-stoop` |
| [Replay](harness/run_replay.mjs) | `flock /tmp/bloody-stoop-build.lock node harness/run_replay.mjs` |
| [Fuzz](harness/fuzz.mjs) | `flock /tmp/bloody-stoop-build.lock node harness/fuzz.mjs --seqs 800000 --seed 20261230` |
| [Live smoke](harness/smoke_live.mjs) | `flock /tmp/bloody-stoop-build.lock node harness/smoke_live.mjs` |

## Known limits

- Stage 1 has no desktop session, microphone, speech output or model connection. The browser demo simulates those parts.
- The host supplies screen identities and step results. Stale IDs or incorrect confirmations can mislead the loop.
- The optional harness assumes a specific checkout layout. Live timing and cache hits vary with the provider and workload.

## Reference

Based on [stoop](https://github.com/kingpinisroot/stoop) at `b74bb2e`. [Try the bloody-stoop demo and Hard Guard playground](https://kingpinisroot.github.io/bloody-stoop/).
