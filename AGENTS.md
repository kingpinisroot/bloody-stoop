# AGENTS.md — `bloody-stoop`

Authoritative operating guide for all agents working on **`bloody-stoop`** (private R&D rewrite of `stoop` in **Blood**).

---

## 1. Project Identity & Paths

| Repo | Path | Role | Access |
|---|---|---|---|
| **`bloody-stoop`** | `/home/leon211/.t3/projects/bloody-stoop` | Private Blood rewrite (single native binary, Algebraic Effects) | Writable (assigned scope only) |
| **`stoop`** | `/home/leon211/Projects/cua-agent-turbo` (`feat/speed-round-low-risk` @ `b74bb2e`) | Public reference & test oracle (`speed3`) | **Strictly READ-ONLY** |
| **Blood toolchain** | `/home/leon211/.blood/bin/blood` (`blood 0.0.26`, `#9278c48e`, Clang `21.1.8`) | Compiler, checker, test runner, linter, builder | Read / execute only |

Before writing or auditing any `.blood` file, read [`BLOOD_CHEATSHEET.md`](./BLOOD_CHEATSHEET.md) (and [`docs/STDIO_PROTOCOL.md`](./docs/STDIO_PROTOCOL.md) once finalized at Gate 1). Do **not** invent Rust, Zig, or TypeScript syntax.

---

## 2. Scope & Roadmap

- **Etappe 1 (active):** Headless agent core only — `unpacker`, `planner`, `hard guard`, `loop`, prompt & context management — exposed over a deterministic NDJSON `stdin`/`stdout` interface (`docs/STDIO_PROTOCOL.md`). **Out of scope for Etappe 1:** Wayland, D-Bus, `libei`, AT-SPI, Piper TTS.
- **Final stage (post-Etappe 1):** Public GitHub Pages website modeled on `stoop`'s `docs/` site, adapted for `bloody-stoop` in a **blood-red ("blutig")** theme (penguin mascot/icon intact). Keep internal engineering specs (`docs/STDIO_PROTOCOL.md`, audit notes, etc.) strictly separated from public GitHub Pages site assets when publishing (e.g., dedicated site folder or clean Pages branch/build target so internal specs are never accidentally published).

---

## 3. Non-Negotiable Invariants (`stoop` @ `b74bb2e`)

`bloody-stoop` must match or exceed `b74bb2e` on every safety and behavioral rule (never looser anywhere):

1. **Simplified `speed3` click/type rule:** Track two clear boolean flags (`refusing`, `refused`) instead of complex stream-parser ID counters. Once a target is unclear or malformed, `type` (unplaced) and `Enter` stay locked until the model supplies exact coordinates (`x`, `y`) that are planned / actually run. No key exception (`super`, `Tab`, `ctrl+l`, etc.) clears the lock.
2. **Fail-closed on broken target types (`b74bb2e` parity + fresh-no-focus hardening):** In unplaced `type` / `focus` reuse (`tools.ts:268-283`, `tools.test.ts:454-488`), non-string `target` values (objects, arrays, numbers, `false`, `0`, `null`, whitespace, or unstringifiable values) never match a prior click and are hard-blocked (`refusing = refused = true`). Even when both `focus` and `refusing` are absent (`src/planner.blood:2031`), an **explicitly present** empty, whitespace, or non-string `target` on unplaced `type` is rejected fail-closed (`refusing = refused = true`), while an **absent** `target` with no `focus` remains allowed (`at_focus`). Safe-mode `""`/`undefined` with `focus` reuses `focus.at` only with the `unnamed` approval prompt (`tools.test.ts:481-488`); in `"full"` mode, `""`/`undefined` are also hard-blocked. Across all actions (`click`, `drag`, `type`, `release`), unstringifiable targets like `{"toString": 0}` fail closed deterministically (never crash with `TypeError`), falsy targets trigger the safe-mode `unnamed` approval prompt (`tools.ts:297-298`; `click`/`drag`/`placed type` are not rejected so `tools.test.ts:454-460` parity holds), and only boolean literal `false` counts as non-critical (`critical: "false"` or missing counts as critical).
3. **Launcher & focus rules (`b74bb2e` parity):** `super` + `type` with `target: "launcher"` without coordinates in the same action list stays allowed naturally because any `key` clears `focus` (so coordinate-less `type` goes to focus unless `refusing` is active). The system prompt instructs the model to click into the target before non-`super` `key` actions — do **not** invent an extra planner-level key-focus gate that would diverge from `b74bb2e`.
4. **Deterministic streaming unpacker:** Fragmented SSE and JSON chunks (including split escapes, UTF-8 boundaries, duplicate `actions` keys, and malformed items) must unpack deterministically with zero panics and zero silent data loss.
5. **Slim GNOME system prompt & working memory:** Runtime task is injected separately from the system prompt (with `previous` isolated/quoted); older screenshots are pruned (default `2`, clamped `1..=10`); sentence 1 of each reply acts as compact working memory; the final reply omits the "what I see" line (for fast TTS/bubble output).
6. **Non-bypassable Hard Guard (Algebraic Effect):** Catastrophic-command checks (`daemon/src/guard.rs` parity) are enforced via Blood services/layers and **cannot** be bypassed — not even in `"full"` access mode or after user approval.

---

## 4. Crew Roster & Model Routing

| Role | Provider & Model | Fallback | Write Scope |
|---|---|---|---|
| **Orchestrator Neon** | Coordinator (architecture, spec guardianship, gatekeeping) | — | Docs/specs/coordination only (no production Blood core code) |
| **Astra 6.3 — Slot 1 (Core Builder)** | `codex` · `gpt-6.3-astra` | `opencode` · `openai/gpt-6.3-astra` (if Codex quota/slots empty) | Assigned `src/*.blood` & `src/*_tests.blood` |
| **Astra 6.3 — Slot 2 (Code & Mutant Auditor)** | `codex` · `gpt-6.3-astra` | `opencode` · `openai/gpt-6.3-astra` (if Codex quota/slots empty) | **Strictly READ-ONLY** (checks syntax hallucinations, ownership/effect bugs, parser edge cases, 26 mutant patterns) |
| **Mistral 5 Flash (Security & Hardening Auditor)** | `opencode` · `openrouter/mistralai/mistral-5-flash` | — | **Strictly READ-ONLY** (adversarial guard/safe-mode/click-rule bypass attempts, prompt injection, effect isolation, secret hygiene) |
| **DeepSeek (Harness-Glue, Protocol & Smoke-Runner)** | `opencode` · `opencode/deepseek-v4.1-flash-free` | `opencode` · `deepseek/deepseek-flash` | Assigned harness/protocol/smoke files (`docs/STDIO_PROTOCOL.md`, TS/Bash oracle bridge) |
| **Muse Ember 1.1 (Fast-Track Helper)** | `muse` · `muse-ember-1.1` | — | Fast, bounded helper tasks, pre-research blueprints (`docs/PHASE*_BLUEPRINT.md`), & blood-red GitHub Pages styling |

**Quota-saving pre-research rule:** Before dispatching Astra 6.3 (Slot 1 or Slot 2), **Muse Ember 1.1** (`muse` · `muse-ember-1.1`) prepares structured, read-only research and implementation blueprints (`docs/PHASE*_BLUEPRINT.md` / `docs/ETAPPE2_*_BLUEPRINT.md`) containing exact oracle excerpts, tables, edge cases, mutant catalogs, and verified Blood `std` signatures — so Astra 6.3 spends its Codex/OpenCode quota strictly on writing, compiling, and auditing Blood code rather than searching files.

**Pre-research table-dumps rule (Muse Ember 1.1):** Whenever a stage requires complete lookup tables (e.g., XKB/keycodes, D-Bus/EIS mappings, protocol constants), Ember must extract the complete table programmatically via a small dump script directly from the host or oracle into the blueprint rather than hand-listing partial special cases.

**Neutral task wording rule (Astra 6.3):** Frame builder and audit briefs to Astra neutrally as *"Spec-Konformität / Zustands- & Randfall-Prüfung"* (avoiding offensive bypass/exploit phrasing) to prevent false-positive policy interruptions.

---

## 5. Phase Gates & Fix-Loop Protocol

- **Phase 1 / Gate 1:** `BLOOD_CHEATSHEET.md` + `AGENTS.md` + verified Blood `0.0.26` hello-world binary + finalized `docs/STDIO_PROTOCOL.md`.
- **Phase 2 / Gate 2:** Astra #1 implements `unpacker`, `planner`, `hard guard` (Algebraic Effects), stdio CLI, and unit tests. Parallel read-only audits by Astra #2 (code + 26 mutants) and Mistral 5 Flash (security/fail-closed/hardening). **Fix-Loop:** every finding MUST first be captured as a **red test**, then fixed by Astra #1, then re-approved by **both** Astra #2 and Mistral 5 Flash (`APPROVE`).
- **Phase 3 / Gate 3:** DeepSeek wires the compiled `bloody-stoop` binary against the `stoop` (`b74bb2e`) oracle for all recorded responses (0 deviations allowed) and differential fuzzing (100k–800k random multi-call sequences; 0 cases looser than `b74bb2e`). Orchestrator Neon personally inspects the diff log.
- **Phase 4 / Gate 4:** Astra #1 ports `loop` (system prompt, runtime task injection, screenshot pruning, working memory/reliability checks). DeepSeek runs 20–30 live streaming smoke runs with recorded screenshots and mock actions. Mistral 5 Flash performs the final full-repo read-only hardening audit (`APPROVE`).

---

## 6. Blood v0.0.26 Build, Test & Policy Rules

Always serialize heavy compile, check, test, lint, and fuzz runs with `flock`:

```bash
flock /tmp/bloody-stoop-build.lock bash -c '
  cd /home/leon211/.t3/projects/bloody-stoop &&
  blood load . &&
  blood check &&
  blood test --show-output &&
  blood lint &&
  mkdir -p target &&
  blood build bloody_stoop.main -o target/bloody-stoop
'
```

- **Pure-`std` Etappe 1:** No external Blood dependencies (`blood pkg add`) unless explicitly approved by Orchestrator Neon — keeps builds offline, deterministic, and fast.
- **Capability ceiling:** Keep `caps: [.Stdio]` and `test_caps: [.Stdio]` in `package.blood` for Etappe 1. Only `main` (and `provide { std.sys.Stdio.Capture, ... }` in tests) may demand `std.sys.Stdio`; core logic modules remain pure (plus custom `HardGuard`/`Policy` services).
- **No `/* */` comments, no `;` statement terminators, no `as` casts, no `@derive(Clone)`.** See `BLOOD_CHEATSHEET.md`.

---

## 7. Governance, Secret Hygiene & Git Safety

- **Evidence over claims:** Nothing counts as done without empirical compiler, test, oracle, and read-only audit output.
- **Disjoint parallel scopes:** Parallel agents receive strictly non-overlapping file paths. Never overwrite another running agent's file.
- **Secret hygiene:** Never read, print, log, cache, or commit `.env` files, API keys, tokens, or raw sensitive inputs. Stderr diagnostics must remain redacted/minimal.
- **Git safety:** Work exclusively inside `/home/leon211/.t3/projects/bloody-stoop`. **Do not `git commit` until Gate 4 passes.** **Only run `git push` on explicit user request.**
