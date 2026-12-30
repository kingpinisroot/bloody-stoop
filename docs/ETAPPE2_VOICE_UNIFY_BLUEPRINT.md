# ETAPPE 2d Blueprint — Local Parakeet STT, Silero VAD, Piper TTS, Instant Commands, MCP Server & Unified Binary (Gate 8)

Compiler-verified pre-research blueprint for Astra 6.3 (Slot 1, builder) and the
read-only auditors (Slot 2 + Mistral). Every signature, CLI flag, tool name, and
host check below was read directly from disk on this host on 2026-12-30.
Zero invented APIs. If a name is not listed here with a file:line, do not guess
it — grep the cited file first.

## 0. Verification ledger (read 2026-12-30, this host)

| Source | Path | What was taken from it |
|---|---|---|
| Oracle voice (READ-ONLY) | `/home/leon211/Projects/cua-agent-turbo/ui/src/voice/{mod,words,piper,speak,stt,mic,segment}.rs` | Wake-word machine, Piper argv, players, `spd-say`, Parakeet/VAD/endpoint STT |
| Oracle voice UI/models | `/home/leon211/Projects/cua-agent-turbo/ui/src/{voices,models,management}.rs`, `ui/src/settings.rs` (Language) | 6-voice catalog, model pins, symlink read-only rules, DE/EN auto |
| Oracle agent (READ-ONLY) | `/home/leon211/Projects/cua-agent-turbo/agent/src/{instant,mcp,cli,main,loop,control,mcp-jobs}.ts` | Instant table, MCP 6 tools, `--yes`, `unlock`/`kill`/`doctor` dispatch |
| Blood sigs | `/home/leon211/.blood/toolchains/v0.0.26/share/skill/{std,pkg}.sig` | `std.sys.Process`/`Command`, `mcp.*`, `mcp.stdio.*`, `http.Client`, `std.sys.Fs.lstat`, `std.crypto.Sha256`, `audio.*`, `gguf.*` (line numbers cited inline) |
| Blood guides | `/home/leon211/.blood/toolchains/v0.0.26/share/guide/{packages,ffi}.md` | Entry-prefix rule (`packages.md:26`), caps/grants, FFI `Link`/`allow_ffi` |
| Core repo state | `package.blood`, `workspace.blood`, `src/{main,stdio,guard,planner}.blood`, `packages/gui/{package.blood,src/main.blood,src/services.blood,src/voices_catalog.blood}` | Root `caps: [.Stdio]` untouched; `serve()` is `priv` (see §2.5 blocker); `VoiceBackend` stub shape |
| Host audio tools | `command -v pw-play pw-record pw-cat paplay arecord aplay spd-say ffmpeg` + `--help` probes | All present except bare `piper` on PATH (§2.3) |
| Host models/piper | `~/.local/share/stoop/{models,piper}/`, `~/.t3/userdata/speech/models/` (`ls -la`, `readlink -f`) | Symlinks, sizes, pinned Piper binary (§1.4, §2.4) |
| transcribe.cpp disk | `~/.cargo/registry/src/index.crates.io-*/transcribe-cpp{,-sys,-types}-0.6.0/` (headers + Rust API) | C API exists on disk; no prebuilt lib (§2.4) |
| Replay corpus | `harness/replay_corpus_meta.json:30` (`"total": 823`) | 823/823 regression gate (§4) |

Files **not** read, by rule: any `.env`, API keys, tokens (env *names* only were
listed). Nothing was written outside this blueprint. No `blood pkg add`, no
commit, no push was performed for this blueprint.

### Headline verdicts

1. **Piper TTS is pure-`Process`, no FFI needed.** Oracle argv is one pinned
   binary + `--model/--config/--output_raw`, raw s16le stdout piped to a player
   argv. Blood `std.sys.spawn_io`/`spawn_stdin` + `IoChild` cover both pipes
   with argv arrays only (§2.1, §3).
2. **Local Parakeet/VAD inference has NO Blood package.** `gguf` (pkg.sig:3415ff)
   is a header parser only; `audio` (pkg.sig:529ff) has VAD *post-processing*
   over probabilities, no model runner. The real engine is `transcribe-cpp`
   0.6.0: full C++ source + C headers exist in the local Cargo cache, compilers
   (`gcc/g++/clang/cmake/glslc`) and Vulkan headers exist, but **no built
   library was found on disk**. Gate 8 therefore ships in two sub-steps:
   **8a** = Piper + `STOOP_STT_URL` HTTP endpoint + `pw-record` capture +
   Silero-probability segmenter logic (all `Process`/`http`, zero FFI);
   **8b** = thin C FFI bridge to a vendored/build-once `transcribe-cpp`
   (needs explicit Neon approval for vendoring + `ffi:` manifest, §2.4).
   Do not block 8a on 8b.
3. **MCP is feasible without inventing a protocol.** Blood ships `mcp` [pure]
   and `mcp.stdio` [Stdio] (`blood pkg search mcp`); `mcp.stdio.Runner`
   needs only `std.sys.Stdio` (pkg.sig:8721-8730). The 6 oracle tools map
   1:1 onto `mcp.Tool`/`mcp.Catalog` (§2.2, §3.4). Still **no `unlock` tool**.
4. **Unified binary needs two small, behavior-identical core/gui refactors
   first** (§2.5): (a) `src/stdio.blood:238` `serve()` is `priv` — expose a
   `pub` wrapper so `packages/app --stdio` can delegate with the *same*
   `HardGuard.Strict` + `AccessPolicy.Safe` layers; (b) extract gui
   `run_app()` from `packages/gui/src/main.blood:32` so both gui and app
   mains can `provide` the host layers. Root `package.blood`
   (`caps: [.Stdio]`, entry `bloody_stoop.main`) stays byte-identical.
5. **Spoken "yes" never approves.** Oracle maps approval-meaning speech
   during `Busy::Asking` to `Event::OnlyClicks` (`voice/mod.rs:715,739`,
   test `a_yes_does_not_answer_the_question` at mod.rs:995). Gate 8 must
   preserve this exactly; `--yes` permits screenshots only (§1.6).

---

## 1. Oracle behavior (strictly read-only evidence)

### 1.1 Piper TTS — exact invocation

Source: `ui/src/voice/piper.rs`, `ui/src/voice/speak.rs`.

- **Pinned runtime** (`piper.rs:31-40`): release `2023.11.14-2`,
  `piper_linux_x86_64.tar.gz`, 26,460,462 bytes,
  SHA-256 `a50cb45f355b7af1f6d758c1b360717877ba0a398cc8cbe6d2a7a3a26e225992`;
  executable inside: 4,999,768 bytes, SHA-256
  `12672a94ca6716e5a8f335cfa68bf43bd9a33284960e3f9d16b85090bf7aab6b`
  (`EXECUTABLE`, piper.rs:38). `IS_AVAILABLE` only on `x86_64` (piper.rs:41).
  Voice files pinned to revision `217ddc79818708b078d0d14a8fae9608b9d77141`
  (piper.rs:27) — newer retrained voices crash this binary, hence the pin.
- **Hosts paths**: runtime dir `~/.local/share/stoop/piper/` (verified on disk:
  `piper` 4,999,768 bytes, `espeak-ng` data, `libonnxruntime.so.1.14.1`);
  voices in `~/.local/share/stoop/models/` as `<id>.onnx` + `<id>.onnx.json`.
  `Piper::known()` (piper.rs:134ff): `$STOOP_MODELS` overrides the models dir
  (piper dir then sits beside it); `$STOOP_PIPER_BIN` overrides the program;
  `$STOOP_PIPER_BIN` empty is ignored (`filter(|p| !p.is_empty())`).
- **Own vs downloaded program**: `program()` (piper.rs:150ff) tries the user's
  own program first, then `<piper-home>/piper`. A bare `piper` from PATH is
  accepted only via `in_path()` (piper.rs:213ff): must not be the GNOME mouse
  tool (first 4096 bytes contain `gi.repository` → rejected) and must answer
  `--help` within 10 s (`PATIENCE`, piper.rs:44) with tokens `--model`,
  `--config`, `--output_raw` in its help; probed with
  `DISPLAY/WAYLAND_DISPLAY/WAYLAND_SOCKET/XDG_RUNTIME_DIR/DBUS_SESSION_BUS_ADDRESS`
  removed, stdin null, process-group kill afterwards (piper.rs:47,219ff).
  **On this host `command -v piper` = MISSING**, so only the downloaded
  `~/.local/share/stoop/piper/piper` (or `$STOOP_PIPER_BIN`) is usable.
- **Speak argv** (`Piper::command`, piper.rs:220ff) — the *only* synthesis call:

  ```text
  <program> --model <models>/<id>.onnx --config <models>/<id>.onnx.json --output_raw
  ```

  stdin = text line(s); stdout = raw 16-bit mono PCM. Sample rate is read
  from `<id>.onnx.json` → `audio.sample_rate`, default 22,050 Hz
  (`USUAL_RATE`, piper.rs:50; verified `--help` of the on-disk binary lists
  `-m/--model`, `-c/--config`, `--output_raw`, `-f/--output_file '-'`).
- **Zero idle processes**: module doc (piper.rs:3-5) — program/voice arrive
  only after a click; nothing runs while idle. A *warm* Piper is preloaded
  for one run only (`Speaker::warm`, speak.rs:129ff) and ends with it
  (`kill_on_drop(true)`); reuse requires same voice id + same program path
  (`WarmPiper::matches`), else discard + fresh spawn (speak.rs tests
  `warm_piper_is_reused…`/`…mismatch_discards…`/`…exited_early…`).
  Gate 8 may ship the simple spawn-per-utterance path first; warm reuse is
  an optimization, never a correctness requirement.
- **Failure behaviour**: text is whitespace-collapsed, capped at `LONGEST`
  chars (speak.rs:156ff); Piper stderr tail (last non-empty line) becomes
  the error string; timeout = `5000 + 100*chars` ms (`limit()`, speak.rs:55);
  endless output capped (`MOST`). Any Piper failure falls back to `spd-say`
  with the *whole* text (§1.2).

### 1.2 Playback players and `spd-say` fallback

Source: `ui/src/voice/speak.rs:95-103,187-260,322-333`.

- **Player discovery**: `$STOOP_AUDIO_PLAYER` (single explicit player) else
  PATH order `pw-play`, `paplay`, `aplay` (speak.rs:96). `is_ready(voice)`
  requires non-empty players **and** Piper ready (speak.rs:112).
- **Player argv** (`player_command`, speak.rs:323-333; test at speak.rs:868-875
  pins all three exactly):

  | Player | argv (rate = voice sample rate) |
  |---|---|
  | `pw-play` (and any unknown player) | `--raw --format s16 --channels 1 --rate <rate> -` |
  | `paplay` | `--raw --format=s16le --channels=1 --rate=<rate>` |
  | `aplay` | `-q -t raw -f S16_LE -c 1 -r <rate> -` |

  Player stdin = Piper stdout PCM, piped in chunks; if a player dies
  mid-stream, the *next* player restarts from the beginning (bytes are
  buffered, speak.rs:230-260). Player stdout/stderr = null.
- **System fallback** (`say_with_system`, speak.rs:187ff):

  ```text
  spd-say --wait --language <de|en> -- <text>
  ```

  stdin null; `--cancel` is sent (speak.rs:352) before a new utterance so
  the previous system text ends first. Missing `spd-say` → error string
  `"There is no speech output, spd-say is missing"`.
- **Plan choice** (`Speaker::plan`, speak.rs:121ff): language from
  `settings.spoken(text)` (§1.3 DE/EN auto); Piper voice used iff
  `speech_engine == Piper || !has_system()`, and the voice is ready;
  otherwise system voice in the same language. `can_speak` =
  has system **or** any ready DE/EN voice (speak.rs:117).

### 1.3 Wake-word & voice-command state machine (DE + EN)

Sources: `ui/src/voice/words.rs` (pure text rules, portable 1:1 to Blood),
`ui/src/voice/mod.rs` (engine), `ui/src/voice/segment.rs` (VAD framing),
`ui/src/settings.rs:15-86` (Language).

**Audio framing** (segment.rs + mod.rs constants):

- Capture is 16,000 Hz mono f32 (`mic::RATE`, mic.rs:17 — PipeWire
  `F32LE`, 1 channel, latency `512/16000`, app name `stoop`).
- VAD frame = 512 samples = 32 ms (`segment::FRAME`); start needs
  3 consecutive frames ≥ 0.5 (`START`); end needs `patience` silent
  frames (< 0.35 counts speech); < 5 voiced frames = `Noise` (knock);
  lead-in kept = 16 frames ≈ 0.5 s (`BEFORE`); max sentence 1875 frames
  = 60 s (`LONGEST`). Patience by state (mod.rs `patience()`):
  stop/pause/resume draft → `CHECK`=18 frames (0.6 s);
  unfinished draft → `UNFINISHED`=60; normal mine → `PATIENT`=28;
  alone-brief unknown → `ALONE`=22; else `APART`=10 (0.32 s).

**Name / addressing** (words.rs `after_name`, `NAME`/`CALL`/`LIKELY`/`GLUED`):

- A sentence is addressed to stoop iff it *starts* (after optional
  `CALL` words `hey/hi/hallo/hello/okay/ok/ja/yes/so`, max 3 iterations)
  with a name variant: clear set
  `stoop, stoops, stoup, stoob, zoop, zoup, shoop` (first 7, `CLEAR`=7)
  plus `stup, stupe, stub` accepted only when clear-name logic holds;
  likely set `stu, stew, soup, tube, tub, tup, dupe` counts **only**
  directly before an order verb (`ORDER` list, words.rs:73ff —
  `öffne/schreib/scrolle/klick/…/open/tell/type/click/search/…`);
  glued forms `stoopscroll…` split at the glued prefix except
  `NOT_NAME` (`stupid, stubb, stube, stupor, stupen, stups`).
  `is_clear_name`: a clear variant (or `stoop*`/`is_called`) within the
  first 3 words. Anything after the name is the command text with
  leading non-alphanumerics stripped.
- Push-to-talk bypasses the name: `obey(after_name(text).unwrap_or(text))`
  (mod.rs `finish_talk`), still `"stop` after the name discards the rest.

**Meaning** (words.rs `meaning()`, `Meaning::{Nothing,Stop,Pause,Resume,Approval,Command}`),
evaluated in this order:

1. `Pause` — only pause-words + filler (`PAUSE[0]=pause/paused/ause/phase/…/pausiere/warte/wait/moment/hold`,
   allowed `mach/eine/for/one/second/minute/sekunde/…`).
2. `Resume` — only resume-words + filler (`weiter/weitermachen/fortsetzen/continue/resume/unpause/go on/…`).
3. `Approval` — 1–4 words, all from `APPROVAL`
   (`ja/yes/yeah/yep/jo/allow/erlauben/erlaube/ok/okay/mach/genau/sure/do`)
   or `bitte/please/das/it/go/ahead`.
4. **`Stop` — any single word that is not approval/filler-harmful**
   (`1 => Meaning::Stop`, words.rs:363): the misheard-single-word rule.
   `Shop.`, `sep`, `Heißt`, `Top.` (Parakeet mishearings of `Stopp`)
   are pinned in the oracle test `stop_words_and_commands`.
5. `Stop` — `is_stop(text)`: first/last clause firm-stop, or last
   sentence halts-only without quoting verbs (`klick/click/drück/press/…`
   makes `"Klick auf Abbrechen"` a Command), or last word in
   `LAST=stop/stopp/halt/abbrechen/abbruch/cancel/abort` not preceded
   by `NO_STOP=bus/tram/train/next/nearest/don't/dont/non`
   (`"nearest bus stop"` stays a Command).
   Firm stop = `halts()` (`STOP` list, 37 words incl. mishearings
   `shop/schopp/stob/top/topp/chop/hop/hopp/stock`, only filler besides)
   with a `LAST`/`FIRM` word or `forbids()` (`nicht weitermachen`).
6. Else `Command`.

**Engine dispatch** (mod.rs `obey()` / `overhear()` — preserve verbatim):

- `Busy::{No,Agent,Asking,Paused,Speaking}` gates everything.
- While `Agent|Asking`: `is_urgent(text)` (firm stop as own clause/first/
  last word, `NO_STOP`-aware) → `Interrupt` immediately, even mid-sentence
  via periodic `glance()` transcription (≤ `WINDOW`=78 frames ≈ 2.5 s in;
  backend glance cadence 120 ms local / 700 ms endpoint, stt.rs `glance()`).
- **Approval while `Asking` → `Event::OnlyClicks`, never approval**
  (mod.rs:715,739): doc `/// Someone answered an approval prompt with
  "yes". That does not count.` (mod.rs:104). `Meaning::Approval` →
  `return false` (no event) in `obey`. Test
  `a_yes_does_not_answer_the_question` (mod.rs:995): `Ja`/`Yeah, eleven`/
  `Stoop ja mach das` while Asking → `[OnlyClicks]`; `Nein` → Interrupt.
- `Stop` (named/engine) → `Interrupt`; overheard single word → Interrupt
  only if `running && (is_only_stop || ended && is_odd)` (mod.rs:740).
- `Pause` → `Pause` (overheard only while `Agent`); `Resume` → `Resume`
  (overheard only while `Paused` **and** `is_clear_resume`: resume word,
  no `?`, no `und/and/du/you`).
- `Command` → `Heard(text-without-name)`.
- While `Speaking` (own TTS audible): everything ignored except urgent
  stop (`own_voice_is_ignored_except_for_stop`, mod.rs:1008).

**Unfinished / trailing wait** (words.rs `is_unfinished`):

```text
len(words)==1
|| text ends with ',' ':' '-' '…'
|| (no terminal '.!?') && last word ∈ OPEN (66 words: und/oder/aber/dass/…
   and/or/but/that/because/if/then/the/a/an/my/to/of/with/for/from/at/into/um/uh/so)
```

While unfinished, patience = `UNFINISHED` (60 frames) instead of ending
the sentence — this is the trailing-comma/`and` wait. A single word is
also "unfinished" for framing but still resolves to `Stop` by meaning.

**DE/EN auto-detect** (words.rs `is_german`, settings.rs `spoken()`):

- `is_german(text)`: any `äöüßÄÖÜ` **or** > 1/6 of words in the 24-word
  German list (`der/die/das/und/ist/ich/nicht/ein/…/geöffnet/fertig/…`).
- `Settings.spoken(text)` (settings.rs:78ff):
  `(Auto,Auto)+is_german → De`; `(Auto,Auto) → En`;
  `(Auto,fixed) → fixed`; `(fixed,_) → fixed` (speech_language wins).
  Default fixed UI language is `Auto`; speech engine default `Piper`,
  speech language default `Auto` (settings.rs:158 test).
- Preview samples must contain no stop/name triggers (piper.rs test
  `a_preview_neither_calls_nor_stops_stoop`): DE
  `"Hallo, ich bin {name}. So klingt es, wenn ich dir ein Ergebnis vorlese."`,
  EN `"Hello, I am {name}. This is how I read a result to you."` (voices.rs).

**6-voice catalog** (`piper.rs:65-109`, `VOICES[6]`, first per language = default;
verified identical in `packages/gui/src/voices_catalog.blood`):

| id | name | lang | folder | model bytes | config bytes |
|---|---|---|---|---|---|
| `de_DE-kerstin-low` | Kerstin (DE default) | De | `de/de_DE/kerstin/low` | 63,104,526 | 4,158 |
| `de_DE-ramona-low` | Ramona | De | `de/de_DE/ramona/low` | 63,104,526 | 4,157 |
| `de_DE-eva_k-x_low` | Eva | De | `de/de_DE/eva_k/x_low` | 20,628,813 | 4,158 |
| `en_US-amy-medium` | Amy (EN default) | En | `en/en_US/amy/medium` | 63,201,294 | 4,882 |
| `en_US-kristin-medium` | Kristin | En | `en/en_US/kristin/medium` | 63,531,379 | 4,968 |
| `en_GB-alba-medium` | Alba | En | `en/en_GB/alba/medium` | 63,201,294 | 4,888 |

SHA-256 pins are in piper.rs:65-109 (copy exactly; do not re-derive).
On-disk now: only Kerstin + Amy (+configs) present in
`~/.local/share/stoop/models/` (sizes match the pins above).

### 1.4 Parakeet + Silero VAD + `STOOP_STT_URL` endpoint

Sources: `ui/src/voice/stt.rs`, `ui/src/models.rs:39-99`, `ui/Cargo.toml:17-31`.

**Local models** (`MODELS[3]` + `VAD`, models.rs:50-89; first = default):

| id | file | repository@revision | bytes | SHA-256 |
|---|---|---|---|---|
| `parakeet` (default) | `parakeet-ultra-Q8_0.gguf` | `parakeet-ultra-gguf@a1539be1b849ea7463b88343e5277b373d0c4ea9` | 740,363,168 | `007a59761e9258779f189df396b50d12b83bb5b79e66df4b955c230d2f2a0a59` |
| `whisper-turbo` | `whisper-large-v3-turbo-Q5_K_M.gguf` | `whisper-large-v3-turbo-gguf@18ada7…` | 619,628,096 | `06fc9923c09fb3ae878ea12c34d1be3ed18fad039ab14b4b045c7b6c40af56b2` |
| `whisper-small` | `whisper-small-Q8_0.gguf` | `whisper-small-gguf@4afdc79…` | 269,751,136 | `9b9c8811bbcc82a7766f0fb0925614bdacb0923b2cc630daeac17108b655b860` |
| `vad` | `silero-vad-v6.2-F32.gguf` | `silero-vad-v6.2-gguf@a9b2d61c20ae4ddf3644edb34969e8185a485448` | 1,241,056 | `0d871a800c420fdd5d1b17a3aea4296d1c39608f0ff4a9295eb76457eb1c88e6` |

Download URL shape: `https://huggingface.co/handy-computer/<repo>/resolve/<revision>/<file>`
(models.rs `Model::part`). On disk now (verified): both GGUFs are
**symlinks** in `~/.local/share/stoop/models/` →
`/home/leon211/.t3/userdata/speech/models/` (707 MiB + 1.2 MiB targets,
mode 600, each with a `.verified` sidecar). Voice ONNX files are regular
files. Gate 8 must treat that directory as **read-only evidence**, never a
write target (§3.3).

**Local engine** (stt.rs `mod local`, feature `local-stt` = default in
`ui/Cargo.toml:17`, dep `transcribe-cpp 0.6` default-features=false):

- `transcribe_cpp::{Backend, Model, ModelOptions, RunOptions, Session,
  SessionOptions, VadSession}`; one-time `disable_logging()` +
  `init_backends_default()` (`Once`).
- Transcriber: `weights(path, Backend::Auto)?.session_with(SessionOptions
  { n_threads: clamp(cpus-2, 2, 8) })`; Vulkan builds pre-warm with noise
  probes at 512…8192 ms (first-stop latency guard). `transcribe()` =
  `session.run(pcm, RunOptions{language: code})` → trimmed text.
  Whole-audio recompute per glance (no streaming: `Session::stream`
  returns `NotImplemented` for these models, stt.rs comment).
- VAD: `weights(path, Backend::Cpu)?.vad_session()`; per frame
  `stream_feed(frame)` → last prob; `stream_reset()` on reset.
  CPU-only by design ("for so little work the graphics card is not worth it").
- Without feature `local-stt`: `"Not included in this build"` error (§2.4
  decides the Blood equivalent).

**HTTP endpoint path** (stt.rs `Backend::all` / `Endpoint`):

- Enabled iff secret/env `STOOP_STT_URL` present; model =
  `STOOP_STT_MODEL` ?? `"whisper-1"`; display name = `STOOP_STT_NAME` ??
  `"My server"`; key = `STOOP_STT_KEY` (optional). (Names only were
  inspected; values were not read.)
- Request: `POST <url-trimmed>/audio/transcriptions`,
  multipart/form-data boundary `stoop-7f3a9c51e2d84b06`, fields in order
  `model`, `response_format=json`, `language=<de|en>` (omitted for Auto),
  `file=speech.wav` (44-byte WAV header, 16 kHz mono s16le, samples
  clamped ×32767). Header `Authorization: Bearer <key>` only if key set.
  Client: 10 s global timeout, **0 redirects** (a loopback endpoint must
  not redirect audio off-box), UA `stoop-ui`.
- Response: JSON `text` (trimmed) on 2xx; else
  `"Speech service: HTTP <status>, <error.message|no text in the answer>"`
  — the key is never interpolated into errors (pinned by stt test).
- `place()`: local models = `Local`; endpoint = `Local` iff loopback
  (`localhost` or loopback IP literal; userinfo/port/IPv6 handled,
  `localhost.evil.com`/`localhost@evil.com` are Cloud — stt.rs test
  `only_this_computer_counts_as_local`); else `Cloud`. Groq preset:
  `https://api.groq.com/openai/v1`, model `whisper-large-v3-turbo`,
  iff `GROQ_API_KEY` present. Gate 8 scope: `STOOP_STT_URL` endpoint only;
  no Groq preset unless Neon orders it.
- `glance()` cadence: local 120 ms, endpoint 700 ms (every glance = a request).

### 1.5 Instant commands (deterministic, no model)

Source: `agent/src/instant.ts` (130 lines, whole-file contract) +
`agent/src/loop.ts:175,230ff` + `agent/src/main.ts:57-58,108-109`.

- **Whole-text rule**: `instant(task)` normalizes NFC→lowercase→collapse
  whitespace→trim, strips optional `(hey|ok|okay) stoop[,:.!]? `,
  `bitte|please` politeness prefixes/suffixes and one trailing `.!`;
  the remainder must be **exactly one** table entry or one `pressed()`
  chord — anything longer/unclear returns `null` → model task.
- **Table** (`COMMANDS` + generated scroll forms): scroll half-page
  (amount 5) / page (10) / bit (2) in DE (`runter/nach unten/…`,
  verbs `scroll/schrolle/scrollen`, optional `etwas/ein bisschen/…`)
  and EN (`down/further down`, `scroll down a bit` etc.); tab keys
  `ctrl+PageDown/PageUp` (next/previous — ordered, not MRU),
  `ctrl+t` new tab; `F5` reload (terminal-safe choice, comment in source);
  `alt+Left/Right` back/forward; `ctrl+f` find; `ctrl+z` undo;
  `ctrl+shift+z` redo; `ctrl+plus/minus/0` zoom; `ctrl+Insert` copy
  (terminal-safe, comment in source); `ctrl+v` paste; `ctrl+a` select all;
  `Escape`/`Enter`/`space` (EN) / `eingabetaste/leertaste` (DE).
  Canonical examples: `"scroll down"`, `"nächster Tab"`, `"Strg+F"`.
- **`pressed()` chords**: DE `drück(e|en) (auf )?(die )?(taste )?X`,
  EN `(press|hit) (the )?X( key)?`, or bare `X` **only if** X is a chord
  containing `+` (single letter alone = sentence start, rejected).
  Modifiers DE/EN: `ctrl/control/strg/steuerung→ctrl`, `alt→alt`,
  `shift/umschalt/umschalttaste→shift`, `super/windows→super`.
  Key names table incl. `page up/bild hoch`, arrows DE/EN, `f1..f12`,
  `ctrl++` = plus key. Output order always `ctrl,alt,shift,super`.
  **Blocked chords**: `LEAVES = ^(ctrl+alt+.*|super+l)$` → `null`
  (session-leaving/locking combos never run instantly).
- **Scope** (`Scope = "all" | "scroll"`, instant.ts:92-99):
  `at_once(task, scope)` returns the command iff scope=all or the action
  is scroll. CLI interactive terminal forces `scope="scroll"`
  (main.ts:57 `is_interactive() ? "scroll" : "all"`) — rationale in
  source: *"scroll is for a terminal: it has the focus, so keys would
  end up there."* MCP/jobs use `"all"` (mcp-jobs.ts:88).
- **Same rules/Hard Guard**: `loop.ts perform()` plans the instant action
  through the *same* `plan()` (planner rules incl. speed3 click/type
  lock), `ask()` approval and daemon Hard Guard as model actions;
  scroll gets screen-centre coordinates (`floor(w/2),floor(h/2)`),
  keys get `critical:false`; a model/key/provider is never consulted,
  no screenshot is taken for input-only keys, and `BLOCKED` guard
  errors surface identically. Port rule for Gate 8: instant matching is
  pure Blood (`packages/voice/instant.blood`, §3), execution always via
  core planner+guard — never a shortcut around them.

### 1.6 MCP tool surface (6 tools, explicitly NO `unlock`) + `--yes`

Sources: `agent/src/mcp.ts`, `agent/src/cli.ts`, `agent/src/control.ts`,
`agent/src/mcp-jobs.ts`.

- **Tools** (`mcp.ts:15-37`, exact names/descriptions):

  | Tool | Schema | Semantics |
  |---|---|---|
  | `stoop_run_task` | `task*` (nonempty), `access∈{safe,full}` def safe, `provider∈PROVIDERS`, `turbo:bool`, `monitor:1..99|"all"`, `window:bool`, `wait:bool` def true; `not:{window∧monitor, turbo∧provider}` | One task at a time; instant commands need no key/screenshot; approvals+Hard Guard stay in force; "Never supply secrets" |
  | `stoop_task_status` | `job_id*` | Current/last task, steps, outcome — **without screenshots**; ID must match |
  | `stoop_cancel_task` | `job_id*` | Cancel running task, release input+capture without locking stoopd; ID must match |
  | `stoop_kill` | `{}` | Emergency stop for **all** stoopd input incl. other clients; locks stoopd; *"Only a human can unlock in the terminal or control center"* |
  | `stoop_status` | `{}` | stoopd state + this server's current/last task; starts no session |
  | `stoop_providers` | `{}` | Providers, active selection, key presence, screenshot consent; **never returns credentials, never connects** |

  Task prompt mapping: `run_task→stoop_run_task`, `task_status→stoop_task_status`,
  `cancel_task→stoop_cancel_task`, `kill→stoop_kill`, `status→stoop_status`,
  `providers→stoop_providers`. **There is no `stoop_unlock` tool and Gate 8
  must not add one** (negative test §4).
- **Protocol** (mcp.ts `protocol()`): JSON-RPC 2.0, one JSON per stdin line;
  notifications never execute tools; `initialize` negotiates
  `2025-11-25|2025-06-18|2025-03-26|2024-11-05` (fallback first), requires
  `notifications/initialized` before `tools/list|call`; `ping` → `{}`;
  batches only for `2025-03-26`; errors `-32700/-32600/-32601/-32602`;
  unknown tool/arg keys/type violations → invalid params (strict allow-list
  per tool schema). Server info `{name:"stoop", version}`.
- **`--yes` permits screenshots only** (cli.ts:24,47ff, main.ts:77-78):
  *"Agrees that screenshots go to the provider. It never answers an
  approval prompt."* (`stoop mcp [--yes]` help: *"--yes permits provider
  screenshots only"*). Consent check: `yes || !is_interactive()` passes,
  else a human must agree in terminal/control-center. Lifetimes: CLI task,
  `--json --yes`, MCP `--yes` — all screenshot-consent only.
- **`unlock` is human-terminal-only** (control.ts `unlock`): no daemon →
  "no lock" code 0; not killed → "not locked" code 0; locked + no human
  confirmer → code 1 with *"Run stoop unlock in a terminal, a human has to
  confirm it"*; confirmer declines → code 1; else `daemon.reset`.
  `kill` (control.ts): socket `safety.kill` (1 s patience), SIGUSR1
  fallback to same-uid/same-`XDG_RUNTIME_DIR` `stoopd` pids via /proc.
  CLI commands enum (cli.ts:5): `demo|doctor|status|providers|unlock|kill|mcp`
  (+ implicit `run`, `help`, `version`); single-word-only command rule
  (`"kill the terminal"` quoted is a task). Unified dispatch in §3.4 mirrors
  this table plus `--stdio` (Etappe-1 NDJSON, §2.5) and the GUI default.

### 1.7 Symlink read-only protection (models/management)

Sources: `ui/src/models.rs:131ff,186-330`, `ui/src/management.rs:52-72`.

- `Part.allow_link=true` only for the two speech GGUFs (external models may
  be **read** through a link — symlink or hard-link `nlink>1` — **never
  written through one**). Piper voice parts + runtime archive:
  `allow_link=false`.
- `inspect()`: `symlink_metadata` first; linked snapshot records
  (link stamp + target path, target stamp). `Verified` requires SHA-256
  match **and** unchanged snapshot (size, inode, nlink, mtime/ctime,
  link target) — any swap (re-point, unlink+recreate, hard-link add)
  invalidates verification (management.rs tests enumerate 9 swap cases).
- `may_replace()` (models.rs:313ff): replacement allowed only onto a
  *free* slot — missing, or regular file with `nlink==1`, or (archive)
  own-marker dir (`.stoop-piper` marker file, regular, nlink==1) / empty
  dir. Anything foreign → `foreign()` error, file stays.
- `download()/repair()`: writes `<path>.part` only (claimed via
  `claim()`, resume by prefix hash, 206/416 handling), SHA-256+size check,
  then atomic `rename` onto the final name; `repair` truncates the
  `.part` prefix under lock, final name kept until success.
- `remove()`: removes `.part` then final file only if regular nlink==1
  (or own-marker archive dir); else `foreign()` error.
- Management gate (management.rs `Entry::allows`): **linked entries allow
  only `Verify`** — `Download/Repair/Remove` refused even after a bad
  digest. `perform()` re-inspects + re-checks stamps before acting;
  concurrent change → `"The files changed. Check the model list again."`
- Gate 8 transplant: same invariants in Blood via `Fs.lstat` (no-follow
  stat) vs `Fs.stat` (follow), `nlink` from `std.sys.Stat` (std.sig:5366),
  SHA-256 via `std.crypto.Sha256` (std.sig:1371ff), atomic publish via
  `Fs.rename`. bloody-stoop's own dirs (§3.3) start empty; the stoop dirs
  are never written, repaired, or removed — only `Verify`/read access
  *may* be offered there, and only if Neon approves reading them at all.

---

## 2. Blood 0.0.26 host/API feasibility (grep-verified)

Line numbers below are `std.sig` / `pkg.sig` lines in
`/home/leon211/.blood/toolchains/v0.0.26/share/skill/` unless stated.

### 2.1 `std.sys.Process` — argv-only spawning, NO shell interpolation

- Service (std.sig:5256): `shareable service std.sys.Process default
  std.sys.SystemProcess` with ops `run_status(cmd)`, `self_path()`,
  `pid()`, `kill(pid,sig)`, `ignore_sigpipe()`, `exit(code)`
  (std.sig:5256-5262). Layer `std.sys.SystemProcess` (std.sig:6114);
  test layer `std.sys.Process.Test` (std.sig:6115) — unit tests for
  Piper/player argv must use the Test layer (assert argv, spawn nothing).
- Command value (std.sig:5240): `struct std.sys.Command { program: str,
  args: Vec<str>, cwd: str, env: Option<Vec<str>>, stdout: Stream,
  stderr: Stream, timeout_ns: u64, raw_win_args: Option<str> }`;
  builders `std.sys.command(program)` + `std.sys.arg(mut cmd, a)` +
  `std.sys.in_dir` + `std.sys.timeout` (std.sig:5241-5244);
  `std.sys.argv_command(argv)` (std.sig:6126) builds from a full argv vec.
- **Shell escape hatch exists — Gate 8 forbids it**: `std.sys.shell_command`
  / `shell_command_for` / `raw_shell_command_for` (std.sig:6130-6132) and
  `Command.win_shell` (std.sig:5242) must never be called by voice/app code.
  Audit: `rg 'shell_command|win_shell' packages/voice packages/app` = 0 hits
  (test §4). Every spawn is `Command{program, args:[…]}` or `RawCommand`.
- Capture/run: `Process.run(cmd) -> Output` fails `{IoError, Nonzero}`
  (std.sig:6113); `run_bytes(cmd, limit) -> BytesOutput{status,stdout:
  Vec<u8>,stderr, truncated, timed_out, elapsed_ms, spawn}` (std.sig:6178);
  `run_argvs(argvs, width)` (std.sig:6125).
- **Piped stdin/stdout (the Piper pipeline)**: `std.sys.spawn_stdin(cmd)
  -> PipeChild` (std.sig:6136) + `PipeChild.write_all(bytes)` /
  `read_some` / `close() -> Output` / `abort()` (std.sig:6137-6170);
  `spawn_stdin_raw(RawCommand, SpawnOptions)` (std.sig:6140) for byte argv;
  `spawn_io(cmd, SpawnOptions.piped()) -> IoChild` (std.sig:6142-6143) with
  `write_all/write_some`, `read_stdout_some/within`, `read_stderr_*`,
  `try_wait/wait_within/wait/close/abort/detach` (std.sig:6144-6160);
  `spawn_stdout_raw` + `run_raw_inherit` (std.sig:6172-6176) for players
  fed from a pipe. `SpawnOptions{stdin,stdout,stderr,own_group,
  reset_sigpipe,detached}` (std.sig:5239) — use `own_group:true` for
  Piper/player so `abort` kills the group (oracle kills process groups).
- `which(prog, mode)` / `which_for` (std.sig:6128-6129) for player/Piper
  discovery without PATH shell syntax. Caps: needs `.Process` in the
  owning package's `caps`/`Dep.caps` (guide/packages.md:28).

### 2.2 `mcp` + `mcp.stdio` (pkg.sig) — the MCP server is a library, not a reimplementation

`blood pkg search mcp` (verified): `mcp (early) [pure]`, `mcp.stdio (early)
[Stdio]` — both addable; neither is in `package.lock` yet (Gate 8 step 1,
Neon approval required, same as gui's ui deps). Exact signatures (pkg.sig):

- Catalog: `mcp.Catalog.Spec{tools,resources,resource_templates,prompts}`
  (pkg.sig:8655), `mcp.Catalog.new(spec) fails {Error}` (8657),
  `mcp.Catalog.tools` (8658). Tool validation rejects empty/duplicate
  names (`Error.Kind` pkg.sig:8663).
- Tool: `mcp.Tool{name,title?,description?,input_schema:Schema,
  output_schema?,annotations?}` (pkg.sig:8732);
  `mcp.Tool.new(name,description,input_schema)` (8733),
  `with_output_schema/with_annotations/with_title` (8734-8736);
  `mcp.Schema.empty_object()/parse/from_value` (8681-8683);
  `mcp.Tool.Call{id,name,arguments_raw,meta}` + `decode<T>()` (8690-8691);
  `mcp.Tool.Result.text/error/structured` (8741-8743), `Content` enum
  (8738), `Annotations{read_only_hint,destructive_hint,…}` (8731).
- Session: `mcp.Session.Config.new(name,version)` (8689),
  `mcp.Session.new(config,catalog)` (8701), `feed(message) -> Option<Event>`
  (8706), `Event.CallTool{call}` etc. (8695),
  `reply_tool(id,result) -> ReplyStatus` (8710), `reply_error` (8715),
  `take_outbound/has_outbound` (8719-8720), `notify_progress/log` (8716-8718).
- **Stdio runner**: `mcp.stdio.Config{read_chunk_bytes=65536}` (pkg.sig:8722),
  `mcp.stdio.Runner.new(config)` (8727),
  `Runner.next(mut r, mut session) -> Option<mcp.Event> needs
  { std.sys.Stdio } fails { Error }` (8730),
  `Runner.flush(...) needs { std.sys.Stdio }` (8729),
  `StopReason::{Running,Eof,BrokenPipe}` (8725).
- Protocol versions: `mcp.Version::{V2025_06_18,V2025_11_25,V2026_07_28}`,
  `latest()`, `latest_handshake()` (pkg.sig:8763-8769); line framing
  `mcp.LineFramer` max default 4 MiB (`DEFAULT_MAX_MESSAGE_BYTES`,
  pkg.sig:8661). Gate 8 maps oracle tools 1:1; where Blood defaults differ
  from oracle's 4-version negotiation, keep oracle-visible behaviour
  (initialize→ready→tools/list/call gating is the *session* layer's job:
  verify `feed` enforces initialized-phase before `CallTool`; if it does
  not, app layer must gate — spike test in §4).
- Caps: `mcp` = pure (no caps), `mcp.stdio` = `[Stdio]` — both fit under
  app's caps without widening core. `Dep { name:"mcp", source:.Blood }`
  etc. printed by `blood pkg add`; lock with `blood pkg lock`.

### 2.3 Host audio tools (verified on this machine, 2026-12-30)

| Tool | `command -v` | Oracle use | Gate-8 use |
|---|---|---|---|
| `pw-play` | `/usr/bin/pw-play` | player #1 | Piper PCM out (argv §1.2) |
| `paplay` | `/usr/bin/paplay` | player #2 | fallback player |
| `aplay` | `/usr/bin/aplay` | player #3 | fallback player |
| `spd-say` | `/usr/bin/spd-say` | system TTS | fallback argv §1.2 |
| `pw-record` | `/usr/bin/pw-record` | — (oracle uses PipeWire API) | capture candidate (below) |
| `pw-cat` | `/usr/bin/pw-cat` | — | alternate capture candidate |
| `arecord` | `/usr/bin/arecord` | — | last-resort capture |
| `ffmpeg` | `/usr/bin/ffmpeg` | — | resample/transcode if needed |
| `piper` (PATH) | **MISSING** | probed only | never required; use §1.1 discovery |
| `~/.local/share/stoop/piper/piper` | present, 4,999,768 B | pinned runtime | read-only reference; bloody-stoop downloads its own copy (§3.3) |

Capture facts: `pw-record --help` (verified) accepts `--rate`,
`--channels`, `--format` (default `s16`), `--container`, `-` (stdout).
Oracle needs 16 kHz mono **f32** frames (512 samples). Gate 8a capture =
`pw-record --format f32 --rate 16000 --channels 1 -` spawned via
`spawn_stdout_raw`/`IoChild` and read in 2048-byte frames — *verify the
exact container flag for raw stdout in the Gate-8 spike* (`--container raw`
exists per help listing `--list-containers`; do not guess: run `--list-containers`
and pin the observed token). There is **no PipeWire Blood package**
(`blood pkg search pipewire` = no match; no `pipewire` symbols in
std.sig/pkg.sig) — native PipeWire capture would be an FFI project (§2.4, 8b).
`audio` pkg capture: none (pure DSP, pkg.sig:529ff).

### 2.4 Running Parakeet + Silero on this host — options, disk findings, verdict

Disk findings (all verified this session):

- **Cargo cache has full `transcribe-cpp` 0.6.0 sources**:
  `~/.cargo/registry/src/index.crates.io-*/transcribe-cpp-0.6.0/` (Rust API:
  `Session`, `VadSession::stream_feed`, `Model::load_with`, …),
  `transcribe-cpp-sys-0.6.0/` (`src/*.cpp` engine + `include/transcribe.h`
  2914 lines + `include/transcribe/vad.h`, `parakeet.h`, …),
  `transcribe-cpp-types-0.6.0/`. Oracle pins exactly `transcribe-cpp = "0.6"`
  (`ui/Cargo.toml:31`).
- **C API surface** (header-verified): `transcribe_init_backends_default()`
  (transcribe.h:885), `transcribe_model_load_file(path,params,&model)`
  (1676), `transcribe_model_free` (1685), `transcribe_session_init` (1700),
  `transcribe_session_free` (1716), `transcribe_run(session,pcm,…)` (1787),
  `transcribe_full_text(session)` (2594, borrowed ptr — copy before next run),
  VAD: `transcribe_vad_session_init/free`, `transcribe_vad_stream_feed`,
  `transcribe_vad_stream_flush/reset`, `transcribe_vad_probs` (vad.h:104-172).
  Threading law (header:22-48): model load thread-safe, sessions not
  thread-safe, **at most one concurrent compute per model** → Blood layer
  must serialize STT+VAD calls (single voice thread / mutex-equivalent).
  All param structs are size-aware: init via `*_params_init()` first
  (`struct_size==0` rejected, header:88ff).
- **No prebuilt library found**: `find …/cua-agent-turbo/target -name
  '*transcribe*'` and `find ~/.cargo -name 'libtranscribe*'` = empty.
  Building it is a CMake C++ build (oracle: `local-stt` "Needs CMake";
  Vulkan feature additionally needs glslc + Vulkan headers — both present:
  `/usr/bin/cmake`, `/usr/bin/glslc`, `/usr/include/vulkan/vulkan.h`,
  clang 21.1.8, gcc/g++ present).
- **Blood `gguf` pkg is NOT an inference engine**: `gguf (early) [pure]`
  = "GGUF model headers, metadata and tensor tables" (pkg.sig:3415-3488:
  `inspect/find_tensor/get_str/…`). Useful only to validate a GGUF header
  offline; it cannot run Parakeet. Do not plan STT on it.
- **Blood `audio` pkg VAD is post-processing only**: `audio.VadParams.
  silero_default()` + `audio.vad_probs_to_segments(probs,…)` +
  `audio.LiveVadEndpoint.step(prob)` (pkg.sig:~900). It consumes
  probabilities; it does not load `silero-vad-*.gguf`. Usable in 8a as the
  segment-endpoint logic *if* a prob source exists (HTTP endpoint returns
  text, not probs — so 8a VAD = energy/segmenter port from §1.3 with
  prob=endpoint-independent fallback, or defer live VAD to 8b; decide in
  spike, §3.2 note).
- **Blood FFI is real but gated**: `extern service` + `ffi: Ffi{symbols}`
  and `Link{c_sources,include_dirs,c_flags,libs,lib_dirs,ld_flags}` in the
  owning package; external deps need `Dep{allow_ffi:true}` or a root
  `Grant` (guide/ffi.md:3-5). A transcribe FFI therefore needs: vendored
  or externally-built `libtranscribe` + headers in a `packages/voice/vendor/`
  (new, Neon-approved), `allow_ffi` on the app→voice dep chain, `std.Unsafe`
  only inside `voice transcribe_opaque` layer.

**Verdict (two sub-steps, no guessing)**:

- **Gate 8a (ship first, zero FFI)**: Piper TTS (`Process`), `spd-say`
  fallback, `pw-record` capture → segmenter (§1.3 logic) → STT via
  `STOOP_STT_URL` OpenAI-compatible HTTP (`http` pkg, §2.6) → wake-word
  machine → instant commands → MCP (`mcp.stdio`) → unified dispatch.
  Local GGUFs are *detected/read-verified only* (pins §1.4) and reported
  as "present, engine pending 8b" — never silently claimed as working STT.
- **Gate 8b (separate Neon-approved step)**: build `transcribe-cpp` 0.6.0
  from the cached sources with CMake (CPU first; Vulkan optional), vendor
  the built lib + `transcribe.h`/`vad.h` headers, wire the thin extern
  layer (§3.2 `transcribe_ffi`), serialize compute, re-run §4 with local
  fixtures. If the CMake build fails on this host, 8b stops — 8a already
  delivers voice UI + endpoint STT; do not improvise another engine.

### 2.5 Unified binary — entry-prefix rule + two required refactors

Rule (guide/packages.md:26, verbatim gist): *a member in `deps` can't
`provide { std.sys.Host }` in `main` or carry `needs` in a binary-entry
`main` unless at `.` or its `name` equals or is the longest dot-segment
prefix of root `package.blood`'s `entry` (no `-`→`_` folding); its
`entry` is only a default.* Root entry is `bloody_stoop.main`
(`package.blood`, unchanged).

Current facts (verified):

- Root: `package.blood` = `bloody_stoop`, entry `bloody_stoop.main`,
  `caps:[.Stdio]`, `test_caps:[.Stdio]`; `src/main.blood` provides
  `{HardGuard.Strict, AccessPolicy.Safe}` and calls `serve()`.
- `src/stdio.blood:238`: `priv fn serve() needs { std.sys.Stdio,
  HardGuard, AccessPolicy }` — **private**. `HardGuard` service at
  `src/guard.blood:11`, `AccessPolicy` at `src/planner.blood:3` (both pub).
- Gui: `packages/gui/package.blood` (`bloody_stoop_gui`, deps core
  `caps:[.Stdio]`, `ui`/`ui.app` allow_ffi, `ui.tokens`; `test_caps:
  [.Stdio,.Fs,.Env]`); `packages/gui/src/main.blood:32`
  `pub fn main() needs { std.sys.Fs, std.sys.Env, bloody_stoop.HardGuard }`
  provides `{ui.WindowHost, ModelBackend.Stub, DesktopBackend.Stub,
  VoiceBackend.Stub, ConfigStore.Fs}`. `VoiceBackend` service shape is
  already frozen in `packages/gui/src/services.blood`
  (`backends/speak(stop)/preview(stop_preview)`, Stub fails closed).

**Design that respects the rule** (mirrors the gui precedent — gui binary
is built by its *own* entry, never through the root entry):

- New member `packages/app` named **`bloody_stoop_app`** (dot-segment
  `bloody_stoop_app` ≠ prefix of `bloody_stoop.main`, so `bloody_stoop_app`
  must be built by its own entry `bloody_stoop_app.main` — exactly like
  `bloody_stoop_gui.main`). It depends one-way on core (`caps:[.Stdio]`),
  `packages/voice`, `packages/gui`. **No member is added to core's deps;
  root `package.blood`/`workspace.blood` `members` gains only
  `"packages/voice"`, `"packages/app"` lines** (workspace.blood edit is
  part of Gate 8, reviewed like gui's addition).
- **Refactor R1 (core, behaviour-identical)**: rename priv `serve()` →
  keep as-is + add `pub fn serve_stdio() needs { std.sys.Stdio, HardGuard,
  AccessPolicy } fails { std.sys.IoError } { serve() }` in
  `src/stdio.blood`; `src/main.blood` unchanged (still calls priv serve
  via the wrapper or directly). Regression gate: 823/823 replays (§4)
  before/after must be byte-identical.
- **Refactor R2 (gui)**: extract `pub fn run_app() -> u8 needs {…same…}`
  (body of current main minus argv `--preview` branch, which stays in
  gui.main) in `packages/gui/src/main.blood`; gui.main keeps providing
  Stub layers for standalone gui builds.
- `bloody_stoop_app.main` is the *only* place that provides the union of
  host layers for the unified binary (incl. `VoiceBackend.Live` from
  voice pkg, `std.sys.Process`, `http.Client` layer, …) and dispatches
  argv[0..] (`std.sys.Env.arg(i)`, std.sig:5632 — arg 0 is the *first*
  CLI arg, not program name) per §3.4. Spike must confirm `blood check`
  accepts app.main's `needs`/`provide` when built as
  `blood build bloody_stoop_app.main` (gui precedent says yes); if the
  checker rejects it under the workspace root entry, fallback = build
  app from `packages/app` as its own root (`blood load packages/app`)
  and document that invocation — **never** weaken root caps to satisfy it.

### 2.6 HTTP STT endpoint via Blood `http` pkg

`blood pkg search http`: `http [Clock,Fs,Net,Process,Random,Scheduler]`,
`http.tls` same caps. Client sigs (pkg.sig): `shareable service
http.Client` (pkg.sig:5307), `http.Client.open(req) -> OpenedResponse`
(5308), `http.ClientRequest.post(url)` (5254), `.with_header` (5259),
`.with_bearer` (5261), `.with_bytes_body` (5265), `.with_timeout` (5266);
response `.bytes()/.text()/status` (5271-5276). Multipart body is built
as bytes by voice code (boundary + fields §1.4; WAV via `audio` pkg
`encode_wav_mono_i16` pkg.sig:548 or hand-rolled 44-byte header as in
stt.rs `wav()`). Loopback determination = port of `is_loopback` (§1.4);
redirects: http.Client has no oracle-style `max_redirects(0)` knob in the
cited sigs — **spike item**: if the client follows redirects, Gate 8 must
treat any 3xx as error for STT (check `status` before reading body) to
keep the no-redirect-off-box invariant. Caps: app/voice deps grant
`.Net` (and `.Clock/.Fs/.Process/.Random/.Scheduler` only as `http`
requires — paste exactly what `blood pkg add http` prints, per
packages.md:30 grant rules; do not pre-invent Grant lines).

---

## 3. `packages/voice` + `packages/app` design

### 3.1 Module map

```text
packages/voice/                      name: bloody_stoop_voice
  package.blood                      deps: core(caps [.Stdio]) via app only*
  src/
    words.blood                      §1.3 pure text rules (Meaning, after_name,
                                     is_stop/is_urgent/is_unfinished/is_german…)
    instant.blood                    §1.5 pure matcher (instant/at_once/chord)
    segment.blood                    §1.3 Segmenter (512-sample frames, probs in)
    catalog.blood                    §1.4 model pins + §1.3 voice pins (bytes/sha/url)
    paths.blood                      XDG/STOOP_* dirs (§3.3), lstat inspect/verify
    download.blood                   .part → sha256 → atomic rename (§1.7); http dep
    piper.blood                      Piper discovery + argv builders (pure: returns
                                     Command values; spawning behind Process layer)
    speak.blood                      Speaker: plan/say pipeline, player fallback chain
    stt_http.blood                   STOOP_STT_URL endpoint (§1.4/§2.6), loopback test
    stt_local.blood                  8a: presence/verify only · 8b: transcribe FFI (§2.4)
    mic.blood                        pw-record capture → frames (§2.3 spike-pinned argv)
    engine.blood                     Busy/Meaning dispatch (§1.3 obey/overhear/glance)
    voice_live.blood                 VoiceBackend.Live layer for packages/gui
    transcribe_ffi.blood             8b ONLY, behind ffi flag; absent in 8a builds
    *_tests.blood                    §4 matrix (Process.Test / http test doubles)
packages/app/                        name: bloody_stoop_app, entry: bloody_stoop_app.main
  package.blood                      deps: bloody_stoop(core,.Stdio), bloody_stoop_voice,
                                     bloody_stoop_gui, mcp, mcp.stdio, http(+tls if added)
  src/
    main.blood                       argv dispatch (§3.4); the only union-provide site
    cli.blood                        cli.ts parse port (commands/options/--yes rules)
    mcp_server.blood                 §1.6 6-tool catalog + handlers (§3.4 mapping)
    jobs.blood                       mcp run/status/cancel bookkeeping (1 task slot)
    control.blood                    status/kill/unlock/doctor/providers (§1.6 semantics)
    *_tests.blood                    §4 matrix (dispatch, MCP surface, --stdio gate)
```

\* Voice must not depend on gui (one-way: gui/app → voice). `VoiceBackend`
service itself stays defined in gui (`services.blood`, frozen); voice
provides `VoiceBackend.Live: bloody_stoop_gui.VoiceBackend` — if the
checker forbids a non-gui package layering another package's service
(spike), the Live layer lives in `packages/app/voice_live.blood` instead
and voice exports plain `speak/capture/transcribe` fns. Decide by spike,
not by preference. Refactors R1/R2 (§2.5) are prerequisites, landing as
their own red→green commits before any voice/app code uses them.

### 3.2 Components (exact behaviours to implement)

- **words/instant**: pure ports. Blood notes: no regex engine claim —
  implement matchers as explicit prefix/table code like the oracle
  (oracle regexes are fixed literals; see instant.ts `pressed/LEAVES`
  and words.rs lists). NFC normalization: oracle uses JS NFC; Blood std
  has no cited NFC API in the grepped sigs — spike: either `std` unicode
  normalization exists (grep `normalize` in std.sig at build time) or
  Gate 8 implements the needed subset (lowercase + whitespace collapse +
  strip) and documents the NFC deviation as a known gap with a test.
  Do not silently claim NFC parity without the spike result.
- **segment**: port `Segmenter.push(frame, prob, patience) -> Edge`
  verbatim (§1.3 constants). 8a prob source: `pw-record` frames have no
  Silero probs — use RMS energy mapped to [0,1] with the same 0.5/0.35
  thresholds **labelled as energy-VAD in code/docs**, until 8b supplies
  real probs; never label energy frames as Silero. (If Neon prefers,
  8a may instead ship push-to-talk-only capture; hands-free without VAD
  probs must not pretend to be oracle-equivalent.)
- **piper/speak**: argv builders return `std.sys.Command` values (§2.1);
  `speak` runs Piper→player pipeline via `spawn_io(piped, own_group)`:
  write text+`\n` to Piper stdin, stream stdout chunks to player stdin,
  drain stderr tail (cap), timeouts per §1.1; on any Piper failure run
  `spd-say` argv (§1.2). Player chain order + per-player argv exactly
  §1.2; restart-from-beginning on player death requires buffering —
  cap buffer (oracle `MOST`); if cap hit, error → spd-say fallback.
  `stop_speaking`: abort child group + `spd-say --cancel` spawn.
  Zero idle: no pre-spawned Piper except within one `say` (warm reuse
  deferred; if implemented, same-voice+same-program match rule §1.1).
  Discovery: `$STOOP_PIPER_BIN` → `which("piper-tts")` → own download ->
  `which("piper")` **only after** `--help` probe (10 s, env-scrubbed
  session vars, group-kill) + mouse-tool check (§1.1) — probe itself is
  a `Process` spawn with argv `["--help"]`, stdin null.
- **stt_http**: §1.4/§2.6 exactly (boundary, field order, WAV, bearer,
  10 s timeout, 3xx=error spike rule, key never in errors/logs,
  loopback `place()`). Env read via `std.sys.Env.var` (std.sig:5629);
  values never logged/echoed (secret hygiene: errors carry status+server
  message only, as oracle).
- **mic**: `pw-record` argv spike-pinned (§2.3) via `spawn_stdout_raw`;
  frames of 512 f32 = 2048 bytes LE; EOF/stall (3 s silence like oracle
  `DEAF`) → `Failed` event. Process must be aborted on engine stop
  (zero idle capture).
- **engine**: port `Busy` dispatch (§1.3) as pure-ish state machine over
  `Transcriber` service results; `Event::{Heard,Interrupt,Pause,Resume,
  OnlyClicks,NotUnderstood,Failed,…}` shapes mirror oracle (names may be
  Blood-idiomatic; semantics/ordering may not change). Glance cadence
  700 ms endpoint (8a), 120 ms local (8b).
- **stt_local (8b)**: externs exactly §2.4 (`transcribe.h`/`vad.h` lines);
  `@repr(C)` param structs initialized via their C `*_init` exports;
  CStr paths via `std.ffi.CStr` (ffi.md:15); copy `transcribe_full_text`
  bytes before any next run; serialize all compute (one session active);
  `std.Unsafe` confined to this file; `ffi.symbols` list = the exact
  extern names used. No other file may touch unsafe pointers.

### 3.3 Filesystem policy (bloody-stoop dirs; stoop dirs read-only)

- bloody-stoop homes (XDG, mirroring gui ConfigStore style 0700/0600,
  `packages/gui/src/services.blood`):
  data `~/.local/share/bloody-stoop/{models,piper}/` (or `$XDG_DATA_HOME`),
  config `~/.config/bloody-stoop/` (existing). Env overrides mirror
  oracle names but namespaced: `BLOODY_STOOP_MODELS`/`…_PIPER_BIN`/
  `…_AUDIO_PLAYER`/`…_STT_URL|MODEL|NAME|KEY` — **decision for Neon**:
  also honour oracle `STOOP_*` names read-only for endpoint/player?
  (Reading `STOOP_STT_URL` etc. is behaviour the task orders; writing
  anywhere under `~/.local/share/stoop/` is forbidden regardless.)
- **Never write** under `~/.local/share/stoop/` (rule + §1.7). Downloads
  target bloody-stoop dirs only: `.part` in target dir → SHA-256+size
  vs §1.4/§1.3 pins → `Fs.rename` publish; resume/repair semantics §1.7;
  linked/foreign targets refuse (lstat `kind==Symlink` or `nlink!=1` →
  Verify-only, exactly management.rs `allows`). Archive (Piper tar.gz):
  own-marker check (`.bloody-stoop-piper` marker, nlink==1 regular file)
  before replace; extractor must reject absolute/`..` members (mirror
  oracle `unpack` guards — spike the Blood tar path at build time; if
  no std tar extractor is cited, download task is deferred with a clear
  `Failed`/"runtime download pending" state, never a shell `tar` spawn).
- Presence probe of stoop dirs (for doctor/reporting only, if Neon
  approves): `lstat`+size+`read_link` display, zero mutation, zero
  follow-write. Default Gate-8 posture: do not even probe stoop dirs
  from app code; doctor reports bloody-stoop dirs (§3.4).

### 3.4 Unified dispatch + MCP wiring (`packages/app/src/main.blood`)

`bloody_stoop_app.main(): u8` provides the union layer set once
(`HardGuard.Strict` always — never a weaker layer; `AccessPolicy.Safe`
for `--stdio` task path parity, `VoiceBackend.Live`, `std.sys.Process`
SystemProcess, `http.Client` live layer, `std.sys.Stdio` for mcp/stdio)
and switches on argv (first arg via `std.sys.Env.arg(0)`):

| argv | Route | Notes |
|---|---|---|
| *(none)* | GUI default | `bloody_stoop_gui.run_app()` (R2); Stub backends replaced by Live where provided (§3.1 spike) |
| `--stdio` | Etappe-1 NDJSON | `bloody_stoop.serve_stdio()` (R1) under `{HardGuard.Strict, AccessPolicy.Safe}` — byte-identical wire (docs/STDIO_PROTOCOL.md) |
| `mcp [--yes]` | MCP stdio server | §2.2 Runner + §1.6 catalog; `--yes` = screenshot consent only |
| `doctor [--json]` | host report | GNOME/portal/PipeWire/tools/models (bloody dirs)/providers; no secrets |
| `status [--json]` | daemon/job status | §1.6 `report` semantics; never starts a session |
| `providers [--json]` | provider list | active + key *presence* only; never credentials/connect |
| `kill` | emergency stop | §1.6 socket-then-signal logic ported to Gate-7 daemon client when present; pre-daemon: fail-closed message, exit ≠ success-machine |
| `unlock` | human unlock | **terminal confirmer required** (stdin TTY prompt fn injected only here); no confirmer → code 1 (§1.6) — never reachable via MCP |
| `<task…>` / flags | CLI task run | cli.ts parse port; interactive terminal ⇒ instant scope `"scroll"` (§1.5); consent via `--yes`-or-human; Hard Guard always |
| `--help/-h`, `--version/-V` | text | cli.ts HELP shape, `bloody-stoop` name |

MCP handlers map to jobs state machine (1 running task):
`stoop_run_task→jobs.start` (instant fast-path via voice `at_once`
scope `"all"`, else task slot; `wait:false` returns `job_id`),
`stoop_task_status→jobs.status`, `stoop_cancel_task→jobs.cancel`
(ID must match else tool error), `stoop_kill→control.kill`,
`stoop_status→control.report+jobs`, `stoop_providers→providers list`.
Strict arg validation mirrors mcp.ts `call()` (allow-list keys, types,
ranges, mutual exclusions `window∧monitor`, `turbo∧provider`).
Catalogue annotations: `kill` destructive, `status/providers` read-only
hints. **No unlock handler exists in the catalog type** — the §4 test
asserts `tools/list` names == the 6 above.

---

## 4. Test matrix (18 named tests, all mandatory; red-first per fix-loop)

Conventions: pure modules tested with `Process.Test` (std.sig:6115) /
scripted transcribers — no real audio devices in unit tests; live-audio
checks are separate ignored/manual smokes (like oracle `real_voices`).
Build/test always under `flock /tmp/bloody-stoop-build.lock` (AGENTS.md §6).

| # | Test name | Asserts (oracle pin) |
|---|---|---|
| 1 | `wake_word_de_en_after_name` | `Stoop, öffne Firefox` / `Hey Stoop open the calculator` → Heard without name; `Tube scroll down` (LIKELY+ORDER) Heard; `Tube strikes are back` → Nothing; `Stupide Idee` mid-word → not addressed (words.rs NAME/LIKELY/NOT_NAME) |
| 2 | `misheard_single_word_stop` | Each of `Shop. sep Heißt Top. Chopstop Council.` alone while Agent running → Interrupt/Stop; `Öffne den Shop` → Command (not stop) |
| 3 | `trailing_and_comma_wait` | `Stoop öffne und` / `…Firefox,` drafts → `is_unfinished`=true, patience UNFINISHED (no early dispatch); completed `…Firefox.` dispatches |
| 4 | `spoken_yes_never_approves` | Busy=Asking: `Ja`, `Yes please`, `Stoop ja mach das`, `Yeah, eleven` → OnlyClicks, **zero** approval events; `Nein` → Interrupt (mod.rs:995) |
| 5 | `stop_pause_resume_meaning_table` | §1.3 meaning table: Pause (`Mach mal kurz Pause`), Resume (`Du kannst weitermachen`), Stop (`Hör jetzt bitte auf damit`, `Mach Schluss!`), Command exclusions (`Klick auf Abbrechen`, `Show me the nearest bus stop`, `Mach Bluetooth aus`) |
| 6 | `piper_argv_and_player_argv` | Piper argv == `--model <m>.onnx --config <m>.onnx.json --output_raw`; players pw-play/paplay/aplay argv == §1.2 table at rate 22050 (and 16000 config override); Test-layer spawn capture, no shell token anywhere |
| 7 | `spd_say_fallback_chain` | Piper missing/fails/player fails → `spd-say --wait --language <de|en> -- <text>` whole text; `--cancel` before new utterance; no-system+no-voice → error string, no spawn |
| 8 | `piper_discovery_mouse_tool_rejected` | Fake `piper` help with/without `--model/--config/--output_raw`; `gi.repository` script rejected; silent helper leaves no child (group-kill) — oracle piper.rs tests ported to Test layer |
| 9 | `de_en_auto_language_and_voice_pick` | `is_german` hot/cold cases; `(Auto,Auto)` DE-text→Kerstin, EN-text→Amy; fixed speech_language overrides text; preview sample texts trigger no stop/name (piper.rs test) |
| 10 | `symlink_readonly_refusal` | Temp bloody-stoop fixture: symlink + hardlink targets → only Verify allowed; Download/Repair/Remove refuse, target bytes+link unchanged; regular nlink==1 file → download/repair/remove allowed (management.rs tests) |
| 11 | `atomic_download_publish` | `.part` resume + SHA-256 wrong → refuse, final name absent/unchanged; correct → atomic rename, Verified; interrupted `.part`-only state = Partial (§1.7) |
| 12 | `instant_de_en_exact_match` | DE: `runter`, `eine Seite nach unten`, `nächster Tab`, `suchen`; EN: `scroll down`, `page down`, `next tab`, `reload`; longer sentences (`scroll down and tell me…`) → null; `Strg+F` → `ctrl+f` |
| 13 | `instant_interactive_terminal_scroll_only` | scope `"scroll"`: `next tab`/`Strg+F` → null (model path), `scroll down` → instant; scope `"all"` (MCP): both instant (§1.5) |
| 14 | `instant_leaves_and_chord_rules` | `ctrl+alt+t`, `super+l`, bare single letter `f`, duplicated modifier `ctrl+ctrl+f` → null; `press ctrl+l` (non-leaves) → instant; canonical order `ctrl+shift+z` |
| 15 | `hard_guard_blocks_instant` | Instant action fed through core planner+`HardGuard.Strict`: catastrophic-typed instant path (e.g. paste-into-terminal pattern via planner) blocked identically to model action; guard refusal text = core's, in `full` access too (loop.ts perform parity) |
| 16 | `mcp_six_tools_no_unlock` | `tools/list` == exactly `{stoop_run_task,stoop_task_status,stoop_cancel_task,stoop_kill,stoop_status,stoop_providers}`; `stoop_unlock` call → invalid/error; pre-initialize call rejected; notification `tools/call` executes nothing (§1.6) |
| 17 | `mcp_yes_is_screenshots_only` | With `--yes`: screenshot consent passed, approval prompt still requires human click (spoken/click-channel approval ≠ consent); providers tool returns presence booleans, no key material in any reply bytes |
| 18 | `unified_stdio_regression_823` | `packages/app --stdio` replay corpus `harness/replay_corpus_meta.json` total **823/823, 0 deviations, 0 looser than oracle**; root `bloody_stoop.main --stdio` behaviour identical after R1 (before/after diff empty); root `package.blood` byte-identical (`git diff` empty) |

Plus standing greps (CI-style, §4b): `rg 'shell_command|win_shell' packages/` = 0;
`rg '\.local/share/stoop' packages/app/src packages/voice/src` hits only in
read-only probe/docs paths (or zero); `blood lint` clean on new packages;
`blood check` green for `bloody_stoop.main`, `bloody_stoop_gui.main`,
`bloody_stoop_app.main` under flock.

### 4b. Spike list (resolve before/at Gate-8 start; each = 1 test or probe)

1. `pw-record` raw-stdout container token (`--list-containers` on host) + f32 frame sanity (8a mic argv).
2. `mcp.Session.feed` initialize-gating (§2.2): pre-init `tools/call` must not yield `CallTool`.
3. `http.Client` redirect behaviour for STT (§2.6): 3xx must surface as error status, not followed audio upload.
4. NFC availability in Blood std (§3.2) — grep `normalize` in std.sig; document deviation if absent.
5. VoiceBackend.Live placement (§3.1): voice-pkg layer of gui service vs app-local layer.
6. App-entry build shape (§2.5): `blood build bloody_stoop_app.main` from workspace root vs `packages/app` root.
7. Tar extraction path for Piper runtime (§3.3): std extractor exists? else defer runtime download.
8. `blood pkg add mcp mcp.stdio http` printed Dep/Grant lines — paste verbatim, lock, re-check (§2.2/§2.6).

## 5. Build order for Gate 8 (Astra Slot 1; audits after each step)

1. **R1+R2 refactors** (§2.5) with test 18 green before/after. No behaviour change.
2. **Spikes §4b** (1–8) — record results in this blueprint's errata; adjust §3 pins.
3. **`packages/voice` pure core**: words, instant, segment, catalog, paths
   (tests 1–5, 9, 12–14). No Process/http deps yet.
4. **Piper/speak + Process.Test argv** (tests 6–8), then live `say` wiring.
5. **STT endpoint + mic + engine** (tests 3–5 engine paths with scripted
   transcriber; endpoint with local fake server like oracle stt test;
   loopback/key-leak assertions §1.4).
6. **Downloads/inspect** (tests 10–11) into bloody-stoop dirs only.
7. **`packages/app`**: cli/control/mcp/jobs/dispatch (tests 13, 15–18),
   VoiceBackend.Live, `--stdio` delegation.
8. **8b (separate approval)**: transcribe CMake build → vendor → FFI layer
   → local STT/VAD fixtures; re-run full matrix + live smoke clips
   (oracle `STOOP_CLIPS` pattern). If build fails: stop, report, 8a stands.

Auditors (Slot 2 code/mutants + Mistral security) re-approve after the
fix-loop; Gate 8 passes only with both `APPROVE` + tests 1–18 green +
823/823 replay + root-package diff empty. No commit before Gate 4 rules
are lifted by Neon; no `blood pkg add` output is committed without the
§4b-8 diff review.
