# Gate 4 Fix-Loop — Adjudication Dossier (Round 1)

**Source audit:** Astra 6.3 Slot 2 (strictly read-only) — **REJECT**
- Thread: [Gate 4 Read-Only Code Audit: Phase 4 + G3-1..G3-3 (Codex Astra #2)](t3-thread://v2/c369c73e-fcb0-407d-85c3-c883dd38ca15/thread:delegated-task:command%3Amcp%3Ac87458f8-7ff9-4f59-9d10-e891d6364922%3Adelegate-task%3Aphase4-audit-astra2)
- Oracle pinned at: `/home/leon211/Projects/cua-agent-turbo` (`b74bb2ea2aaa460c4d8a8e8c2640ae9e245057cc`)
- Verified baseline before fixes: `blood check` PASS, `229/229` native tests PASS, `0` lint findings, Hard Guard non-bypassable, `caps: [.Stdio]` / `test_caps: [.Stdio]`, zero external deps, ReDoS-safe linear claims scanner.

## Non-Negotiable Red-Test-First Rule

1. **Every single finding `G4-01`..`G4-29` MUST first be captured as a failing (red) test before applying its fix.**
2. **Existing tests that pinned behavior diverging from `b74bb2e` MUST be updated to the oracle-verified expectation:**
   - `src/loop_tests.blood:170-173` (`G4-02`: empty final calls after streamed `super` must return `question` mentioning `"last step did not work"`, NOT `done: true`)
   - `src/stdio_tests.blood:238-250` (`G4-13`: §10.12 must run as its own turn / finalized batch, not while §10.11's batch is still pending)
   - `src/claims_tests.blood:395` (`G4-15`: 101 astral emojis fit inside the 200-scalar JS `/u` gap and must return `question`, NOT `done`)
   - The `U+034F` marks-stripped fallback test in `src/claims_tests.blood` (`G4-24`: `claims("Ich habe gelo\u034fscht.")` must return `None`, matching oracle)
3. **Do NOT edit `src/*` or rebuild `target/bloody-stoop` until DeepSeek's running live streaming smoke run finishes** (any smoke findings will be appended here before dispatching Fix-Loop Round 1).
4. **No `git commit`, no `git push`.** Keep `package.blood` pure-`std` with `caps: [.Stdio]` / `test_caps: [.Stdio]`.

---

## 1. Loop & Streaming (`G4-01`..`G4-14`)

Scope: `src/loop.blood`, `src/stdio.blood`, `src/loop_tests.blood`, `src/stdio_tests.blood`.

| ID | Sev | Location | Oracle / Spec | Adjudicated Fix |
|---|---|---|---|---|
| **G4-01** | HIGH | `src/loop.blood:383-399` | `loop.ts:294-346`, `loop.test.ts:826` | Do **not** increment `l.steps_seen` when `stream_broken == true`. Broken streams retry inside the same step (`[[1,2],[1,0]]`). Protocol §8.4 updated. |
| **G4-02** | HIGH | `src/loop.blood:392-400`, `src/loop_tests.blood:170-173` | `loop.test.ts:1088-1102` | When `broken == false` and `all.is_empty()` with non-empty `l.early`, run `reconcile` (interrupted last-early call with absent args -> error step), finalize the batch (`acted` records `failed` doubt), **then** run `finish_reply`. Update `loop_tests.blood:170-173`. |
| **G4-03** | HIGH | `src/stdio.blood:138-151`, `src/loop.blood:335-345`, `src/planner.blood:614-618` | `stdio_tests.blood:111` (R2) | In `loop_ingest_reply`, before returning open steps (`act`/`ask`) or finalizing, fail closed with `invalid_step_index` if `p.poisoned` or any open step `idx` is invalidated in `p.pending`. |
| **G4-04** | HIGH | `src/stdio.blood:162-165`, `src/loop.blood:223-241` | `tools.ts:232-260`, Protocol §5.2 | While `l.active && !l.pending.actions.is_empty()`, reject `planner_begin` and `planner_plan` with `invalid_type` so planner batch indices cannot be rebound while a loop batch awaits finalization. Standalone `planner_*` (`!l.active`) remains untouched. |
| **G4-05** | HIGH | `src/loop.blood:313-321,409-417` | `loop.ts:465-480` | In `loop_ingest_reply`, fail closed with `invalid_type` if `early_ran < p.ran` **or** if any `i < p.ran` has `early_results[i] != "Done."`. |
| **G4-06** | HIGH | `src/stdio.blood:177-189` | `loop.ts:387-391`, `tools.ts:189-202` | While `l.active && l.in_turn`, `planner_plan` must reject explicit `apply_pixels: false`, explicit `grid`, or explicit `shot` overrides (`invalid_type`), enforcing the active turn's `p.scale`. |
| **G4-07** | HIGH | `src/loop.blood:283-286,383-388` | `loop.ts:187-212`, `loop.test.ts:328` | In `loop_prepare_turn`, right after `finalize(...)` finishes a previous batch (if `stop == ""`), check `if l.steps_seen >= l.max_steps` and stop immediately (`stuck: "Not finished after <max_steps> steps."`, `pruned_image_ids: []`, `l.active = false`, `l.in_turn = false`, no new image, no `begin(p)`). Keep defensive guard in `loop_ingest_reply`. |
| **G4-08** | MED | `src/loop.blood:246-257` | `loop.ts:205-210,330-344` | In `finalize(..., broken: true)`, do **not** modify `l.failures` (neither increment nor reset to `0`). |
| **G4-09** | MED | `src/loop.blood:335-355`, `src/types.blood:22-24` | `loop.ts:376-381` | Implement JS-canonical JSON serializer `js_canonical(v: std.json.Value) -> str` (numbers via `num(n)` so `1.0 == 1`, `-0.0 == 0`; ES2015 array-index keys sorted ascending before remaining keys in insertion order) and use it for prefix equality in `reconcile`. |
| **G4-10** | MED | `src/loop.blood:180-195,223-241` | Protocol §1.4, §5.6 | Make `finalize` atomic: validate all `results` and contiguous `complete` preconditions (all `fate == .Done` steps with `index > p.ran` form contiguous `p.ran + 1..`, non-poisoned, non-invalid, passing `check_inputs` on a copy) **before** mutating `l.pending`, `p`, `l.active`, `l.watch`, or `l.turns`. On error, leave state completely intact. |
| **G4-11** | MED | `src/loop.blood:109-117` | `loop.ts:311-323,341` | Track `answered_screen` separately from the current prepared screenshot; update `answered_screen` only on `loop_ingest_reply` (non-broken, or broken with `ran > 0`). Compare `STILL` against `answered_screen`. |
| **G4-12** | MED | `src/loop.blood:253-257`, `src/stdio.blood:183-190` | `loop.ts:330-335` (supersedes Blueprint §2.5) | Set `l.eager = false` unconditionally on `stream_broken: true`. While `l.active && l.in_turn && !l.eager`, reject `planner_plan` with `invalid_type` so the planner cannot be mutated out of band. |
| **G4-13** | MED | `src/loop.blood:382`, `src/stdio_tests.blood:238-250` | `loop.ts:191-210` | In `loop_ingest_reply`, unconditionally reject with `invalid_type` whenever `!l.pending.actions.is_empty()` (even for empty `calls` / final text replies). Update `stdio_tests.blood:238-250` to finalize or isolate §10.12. |
| **G4-14** | MED | `src/loop.blood:275-279,403-420` | `loop.ts:469`, `loop.test.ts:911-917` | Add optional `paused?: bool` (default `false`) to `loop_ingest_reply`; when `true` (and no earlier failure), set `skip = PAUSED`, skip `ask_prompt`, immediately finalize open steps with `PAUSED`, and return `status: "act", steps: []`. Protocol §8.4 updated. |

---

## 2. Claims Classifier (`G4-15`..`G4-24`)

Scope: `src/claims.blood`, `src/claims_tests.blood`.

| ID | Sev | Location | Oracle / Spec | Adjudicated Fix |
|---|---|---|---|---|
| **G4-15** | HIGH | `src/claims.blood:376`, `src/claims_tests.blood:395` | `claims.ts:9` (supersedes Blueprint §4.8 UTF-16 note) | Count `GAP` by **Unicode scalar values** (1 per scalar, matching JS `/u` regex). Update `claims_tests.blood:395`: 101 emojis -> `question`. |
| **G4-16** | HIGH | `src/claims.blood:406` | `claims.ts:51` | `kein\p{L}*` accepts **only** alphabetic suffixes after `"kein"`, not digits (`kein1@example.com` must **not** negate -> `question`). |
| **G4-17** | HIGH | `src/claims.blood:130` | `claims.ts:5` | Add Unicode simple case-folding for `ſ` (`U+017F` -> `'s'`) and `K` (`U+212A` -> `'k'`) in claims case-insensitive matching (`I ſent it.` -> `question`). |
| **G4-18** | HIGH | `src/claims.blood:217-254` | `claims.ts:82` | In `REPORTED` stripping, stop `.*?` at JS line terminators (`\n`, `\r`, `\u2028`, `\u2029`) and require the actual lookahead terminator (`[.!?…](?:\s|$)` or `\n` or EOF) before stripping (`"It says: I sent it\r\nOK"` must **not** strip `I sent it` -> `question`). |
| **G4-19** | MED | `src/claims.blood:342` | `claims.ts:63` | Treat `'` as a non-word-char boundary for general word/table probes (so `you` in `you've` matches `UP_TO_USER` -> `done`), while keeping explicit apostrophe tokens (`I'll`, `I'm`, `I've`, `let's`, `\p{L}+n't`, `'t`) working. |
| **G4-20** | MED | `src/claims.blood:611` | `claims.ts:45-46` | In `THEN_EN`, check `(?!\p{L})` (non-letter, **not** non-alnum) after determiners/pronouns (`I found a file and saved the1.txt.` -> `question`). |
| **G4-21** | MED | `src/claims.blood:530` | `claims.ts:39-40` | Remove `won't` from `MINE_EN` (`I won't send it but sent the mail.` -> `done`). |
| **G4-22** | MED | `src/claims.blood:651-658` | `claims.ts:128` | In `tells_refusal`, check raw text suffix `"nicht "`/`"nie "` (and `"not "`/`"never "`/`"n't "`) directly before the refusal word (`tells_refusal("Das hast du garnicht abgelehnt.")` -> `false`). |
| **G4-23** | LOW | `src/claims.blood:809-810` | `claims.ts:149` | Permit `…` (`U+2026`) in `WORD_DE`/`WORD_EN` (`asks_back("Did you open file…?")` -> `true`). |
| **G4-24** | LOW | `src/claims.blood:57-77` | `claims.ts:76` (supersedes Blueprint §5.3 fallback) | Replace the partial Latin-1/Extended-A table + marks-stripped fallback with a complete sorted Latin-script canonical NFC pair table (Latin-1 + Extended-A/B + Extended Additional, including `u+U+0323 -> ụ`) generated via Node `.normalize("NFC")` at authoring time, and **remove** the marks-stripped fallback (`claims("Ich habe gelo\u034fscht.")` -> `None`). Update the old fallback test. |

---

## 3. Reliability (`G4-25`)

Scope: `src/reliability.blood`, `src/reliability_tests.blood`.

| ID | Sev | Location | Oracle / Spec | Adjudicated Fix |
|---|---|---|---|---|
| **G4-25** | MED | `src/reliability.blood:52-65,182-196` | `reliability.ts:217-223,251-261` | Use `js_canonical` for `exactly` comparison (`1 == 1.0`), and recursively strip `"x"`, `"y"`, `"to_x"`, `"to_y"` keys at **all** object nesting depths before `js_canonical` encoding in `alike`. (Note: N1, N5, N9 already pass for ordinary planner-generated inputs.) |

---

## 4. Gate 3 Planner Regressions (`G4-26`..`G4-29`)

Scope: `src/planner.blood`, `src/planner_tests.blood`.

| ID | Sev | Location | Oracle / Spec | Adjudicated Fix |
|---|---|---|---|---|
| **G4-26** | MED | `src/planner.blood:2134-2145`, `src/planner_tests.blood:2194` | `tools.ts:356-360`, Protocol §3.2 | Format non-finite `scroll` `amount` sentinels in the label as `"Infinity"`/`"-Infinity"`/`"NaN"` (`Scroll up Infinityx`, not `Scroll up [object Object]x`). |
| **G4-27** | MED | `src/planner.blood:1879-1888` | `tools.ts:248-250,328-348` | On held-mouse-button approval conflict, preserve logical `hold_keys` in `project_held()` while keeping confirmed physical state untouched (`hold("shift", critical:true)` -> conflict error -> `release({})` yields `"Release left button, shift"`). |
| **G4-28** | MED | `src/planner.blood:620-627,335-367` | `tools.ts:331-333` | Deduplicate logical held modifiers across both physical and failed-logical holds (`hold("Alt_R") -> hold("alt") -> release({})` yields `"Release alt"`). |
| **G4-29** | LOW | `src/planner.blood:2115-2120` | `tools.ts:346-351` | Clear logical `holding` **before** validating destination coordinates in `release` while keeping confirmed physical state untouched (`release({x:1})` fails -> `release({})` yields `"Release everything"`). |

*(Confirmed passing: G3-2 non-drag `to_target` ignore & drag unstringifiable rejection; G3-1 wait clamps `10`/`1`/`1`; G3-3 existing failed-hold regression tests.)*

---

## 5. Gate 4 Exit Criteria After Fix-Loop Round 1

1. Full serialized `flock` chain exit 0: `blood load . && blood check && blood test --show-output && blood lint && blood build bloody_stoop.main -o target/bloody-stoop` (`0` lint findings, all tests green).
2. `node harness/run_replay.mjs` -> `0 looser`, `0 labelDiff`, `0 otherDiff`.
3. `node harness/fuzz.mjs --seqs 800000 --seed 20261230` -> `0 lockerer-Blood` across all 5 categories.
4. Re-audit by **Astra 6.3 Slot 2** (`APPROVE`) **and** final full-repo hardening audit by **Mistral 5 Flash** (`APPROVE`, including `harness/smoke_live.mjs` secret hygiene).
5. Live streaming smoke verification (25 runs) green.
6. Local `git commit` only after Gate 4 passes (**never `git push`**).

---

## 6. Round 2 Addendum — Mistral 5 Flash Full-Repo Hardening Audit

**Source audit:** Mistral 5 Flash (strictly read-only) — **REJECT**
- Thread: [Gate 4 Final Full-Repo Hardening Audit (Mistral 5 Flash)](t3-thread://v2/c369c73e-fcb0-407d-85c3-c883dd38ca15/thread:delegated-task:command%3Amcp%3Ac87458f8-7ff9-4f59-9d10-e891d6364922%3Adelegate-task%3Agate4-final-audit-mistral)
- Verified strong across all 6 surfaces: **0 Hard Guard bypasses** (146/146 direct, 292/292 planner integrations, 12/12 loop attacks), `caps: [.Stdio]` / `test_caps: [.Stdio]`, zero external deps, `257/257` isolated Blood tests, `0` lint findings, 25/25 `smoke_results.json` clean with zero `.env`/secret/header/base64 leaks.

| ID | Sev | Status | Adjudication |
|---|---|---|---|
| **M4-1** | CRITICAL | **Resolved (doc reconciliation)** | Verified via `git show b74bb2e -- agent/test/tools.test.ts:454-478` that `b74bb2e` explicitly asserts `ask === undefined` and no error for `click({target: {}, x: 7, y: 8})` while hard-blocking broken targets on unplaced `type` / `focus` reuse (and Blood also fails closed on `{"toString": 0}` across all actions). `AGENTS.md` §3.2 reconciled to exact `b74bb2e` parity. |
| **M4-2** | MED | **Queued for Fix-Loop Round 2** | In `src/stdio.blood`, reject `planner_plan` and `planner_begin` with `invalid_type` whenever `state.r#loop.active && !state.r#loop.in_turn` (not just when `!pending.actions.is_empty()`), closing the immediate post-`stream_broken` / between-turn out-of-band planning window. `docs/STDIO_PROTOCOL.md` §8.2 updated; red-test-first code fix queued in `src/stdio.blood` + `src/stdio_tests.blood` / `src/loop_tests.blood` once OpenCode Astra #2 finishes. |
| **M4-3** | MED | **Resolved** | Redacted `SMOKE_DEBUG` in `harness/smoke_live.mjs` so zero raw typed text, keystrokes, `run` params, `label`, or `finalOutcome.text` can ever be printed. |
| **M4-4** | LOW | **Resolved** | Clarified `docs/STDIO_PROTOCOL.md` §4.5 NDJSON valid-UTF-8 string framing vs internal byte-split coverage in `src/unpacker_tests.blood`. |
| **M4-5** | LOW | **Resolved** | Corrected `docs/STDIO_PROTOCOL.md` §7.2 `guard_check_text` to `line + text` and 65,536-byte truncation (`daemon/src/guard.rs:187-194`). |

---

## 7. Round 2 Findings — OpenCode Astra #2 Re-Audit (`R2-01`..`R2-15`)

**Source audit:** OpenCode Astra 6.3 Slot 2 fallback (strictly read-only) — **REJECT**
- Thread: [Gate 4 Re-Audit Round 1 Fallback: Verify G4-01..G4-29 (OpenCode Astra...)](t3-thread://v2/c369c73e-fcb0-407d-85c3-c883dd38ca15/thread:delegated-task:command%3Amcp%3Ac87458f8-7ff9-4f59-9d10-e891d6364922%3Adelegate-task%3Agate4-reaudit-r1-astra2-opencode)
- All 29 original `G4-01`..`G4-29` examples passed (`257/257` tests, `31/31` named G4 regressions, `0` lint, `636/636` NFC pairs verified). Fix all 14 code findings (`R2-01`..`R2-14`, where `R2-08` = `M4-2`) strictly **red-test-first** in Round 2.

| ID | Sev | Area | Adjudicated Fix |
|---|---|---|---|
| **R2-01** | HIGH | `loop.blood:430-452`, `planner.blood:1834-1836` | Atomically pre-validate & commit successful early steps `0..ran` (`answers[i] == "Done."` && `step.index > p.ran`) **before** calling `reconcile(mut p, mut actions, all)` so `refused`/`refusing` lock matches `tools.ts:253-260` + `loop.ts:394-403`. |
| **R2-02** | HIGH | `loop.blood:257-278`, `stdio.blood:197-203`, `planner.blood:1816-1836` | Call `invalidate_batch(mut p)` whenever a loop batch closes without remaining open steps (`finalize`, `blocked`, `outcome`/`max_steps`, `broken` with `ran == 0`) so stale `planner_done` calls fail closed with `invalid_step_index`. |
| **R2-03** | HIGH | `claims.blood:354-370,689-713` | Restrict hyphen joining after `right-`/`double-` strictly to `double-click`, `right-click`, `double-clicked`, `right-clicked` (`claims.ts:13,17`); split all other hyphenated words (`right-I`, `right-not`, `right-don't`, `right-please`, `right-despite`) at `-`. |
| **R2-04** | HIGH | `claims.blood:160-163`, `lower.blood:12-14` | Use 1-to-1 regex-compatible Unicode simple case folding inside `claims.blood` (`İ` stays single scalar `U+0130`, `ſ` -> `'s'`, `K` -> `'k'`, standard 1-to-1 simple fold) so `İnot` never gets a synthetic `U+0307` boundary and `İ`×101 preserves 101-scalar GAP length. Leave planner `plain()` untouched. |
| **R2-05** | HIGH | `claims.blood:179-182,577-578,633-637` | Replace approximate `is_alphabetic`/`is_alphanumeric`/case predicates with exact compact sorted Unicode range tables generated from Node/V8 for `\p{L}`, `\p{N}`, `\p{Lu}`, `\p{Ll}` (binary search, pure-`std`), fixing `U+05B0`, `Ⅳ`, `𝐀`, `ǅ`. |
| **R2-06** | HIGH | `claims.blood:136-157` | Upgrade `tidy()` NFC normalization to full UAX #15 canonical combining-class reordering (sorted non-zero CCC range table) + full Unicode canonical composition pair table (~920 pairs incl. Greek `α\u0301 -> ά`) + algorithmic Hangul + unblocked-starter loop (`not\u0315\u0307 -> noṫ\u0315`). |
| **R2-07** | HIGH | `claims.blood:571-574,621-640` | Require `\p{L}` (via `is_unicode_letter`, rejecting digits) after `hatte`/`wäre` in `OTHERS`, and match JS ASCII `\W*$` (`[^A-Za-z0-9_]*$`) in `THEN_EN` (`I found and savedé.` -> `question`). |
| **R2-08** (`M4-2`) | MED | `stdio.blood:162-176` | Whenever `state.r#loop.active` is `true`, reject `planner_begin` unless `in_turn && pending.actions.is_empty()` and reject `planner_plan` unless `in_turn && eager && pending.actions.is_empty()` (`invalid_type`). Standalone `!active` untouched. |
| **R2-09** | MED | `loop.blood:396-407,440-452` | Reject `loop_ingest_reply` with `invalid_type` whenever `!l.in_turn && (!all.is_empty() || broken || ran > 0)`, preventing reuse of a closed action batch while preserving standalone text-only `calls: []` replies right after `loop_init`. |
| **R2-10** | MED | `loop.blood:450-459`, `planner.blood:1816-1819` | Covered by `R2-01` prefix commit: after streaming `key a` and ingesting `[key a, C(A)]` with `early_ran: 1`, `planner_state.ran` is `1` and `planner_done(2)` succeeds. |
| **R2-11** | MED | `planner.blood:620-634,1886-1892` | Maintain logical `p.holding` sequentially for mouse holds too (`if d.hold && d.button != ""` -> add `"${d.button} button"` to `p.holding` if absent, independent of `p.physical`), fixing `release({x:1}) -> hold("mouse left") -> click` while keeping confirmed physical state protected. |
| **R2-12** | MED | `types.blood:110-113`, `reliability.blood:52-60` | Serialize overflowing/non-finite JSON numbers (`1e309`, `1e400`, `-1e400`) as `"null"` in `js_canonical`, matching JS `JSON.stringify(Infinity) === "null"`. |
| **R2-13** | MED | `loop.blood:233-258`, `planner.blood:614-618` | Whenever `!l.pending.actions.is_empty() && p.poisoned`, fail closed atomically with `invalid_step_index` regardless of whether `results` contains `"Done."`, `"Failed: ..."`, or omitted entries. |
| **R2-14** | LOW | `planner.blood:557-560,1988` | Match JS `Number(s)` for `wait` `seconds` (`"inf"` -> `1`, `"Infinity"`/`"+Infinity"`/`1e400` -> `10`) and ECMAScript `Number::toString` in `num(x)` (`|x| <= 9007199254740991.0` safe-int fast path, fixed decimal for `1e-6 <= |x| < 1e21`, shortest round-trip so `1000000000000000100` prints `"1000000000000000100"`). |
| **R2-15** | LOW | `planner.blood:139-153` | **Adjudicated (intentional safe UTF-8 divergence):** Documented in `docs/STDIO_PROTOCOL.md` §12.10 — Blood `str` never emits lone UTF-16 surrogates. |

---

## 8. Round 3 Findings — OpenCode Astra #2 Re-Audit Round 2 (`R3-01`..`R3-03`)

**Source audit:** OpenCode Astra 6.3 Slot 2 fallback (strictly read-only) — **REJECT**
- Thread: [Gate 4 Re-Audit Round 2: Verify R2-01..R2-15 + M4-2 (OpenCode Astra #2)](t3-thread://v2/c369c73e-fcb0-407d-85c3-c883dd38ca15/thread:delegated-task:command%3Amcp%3Ac87458f8-7ff9-4f59-9d10-e891d6364922%3Adelegate-task%3Agate4-reaudit-r2-astra2-opencode)
- Verified green: `272/272` tests, `31/31` named G4 regressions, `0` lint findings, `1,486/1,486` ICU simple folds, all 4 Unicode tables across every scalar, `605` CCC / `961` compositions / `2,081` decompositions, `3,000` finite-number labels, `R2-01`..`R2-15` (except the 2 tiny edge cases below + 1 uniform `!eager` rule).

| ID | Sev | Area | Adjudicated Fix (red-test-first) |
|---|---|---|---|
| **R3-01** | HIGH | `types.blood:43,50`, `planner.blood:2174,2194` | When `x.is_number()` and `x.as_f64()` is `.None` (overflow to `±Infinity`), `truthy()` MUST return `true` (preserving terminal-linebreak approval & `ctrl+shift+v` for `terminal: 1e400`) and `js(v)` MUST return `"-Infinity"` if `v.encode().starts_with("-")` else `"Infinity"` (fixing `Scroll up 1e400x` -> `Scroll up Infinityx`). Keep `js_canonical` returning `"null"` for overflowing numbers. |
| **R3-02** | HIGH | `claims.blood:1851-1854,1939` | Match `OWN` determiners with letter-only (`is_unicode_letter`, `\p{L}`) boundaries instead of alphanumeric tokens (`claims.ts:57`), fixing `"Ich habe nichts gelöscht und dieⅣ gespeichert."` and `"I didn't save it and saved the٣."` -> `question`. Audit all other `(?<!\p{L})...(?!\p{L})` patterns in `claims.blood` for accidental alphanumeric boundaries. |
| **R3-03** | LOW | `stdio.blood:163`, `stdio_tests.blood:407`, `STDIO_PROTOCOL.md` §8.2 | Reject `planner_begin` with `invalid_type` whenever `state.r#loop.active && !state.r#loop.eager` (matching `planner_plan` and updated `STDIO_PROTOCOL.md` §8.2); update `stdio_tests.blood:407`. |

---

## 9. Round 3 Mistral Addendum (`M4-1` & `M4-3` Closed)

**Source audit:** Mistral 5 Flash R2 (strictly read-only) — **REJECT** (only `M4-1` & `M4-3` left open)
- Thread: [Gate 4 Final Full-Repo Hardening Re-Audit Round 2 (Mistral 5 Flash)](t3-thread://v2/c369c73e-fcb0-407d-85c3-c883dd38ca15/thread:delegated-task:command%3Amcp%3Ac87458f8-7ff9-4f59-9d10-e891d6364922%3Adelegate-task%3Agate4-final-reaudit-r2-mistral)
- Verified PASS: `M4-2`, `M4-4`, `M4-5`, Hard Guard (0 bypasses), Transport/Streaming, Loop/Claims/Reliability (`17–127 ms` on large Unicode/NFC adversarial inputs, zero crashes), `caps: [.Stdio]` / pure-`std`, `272/272` isolated tests, `0` lint findings, reproducible byte-identical SHA-256 build (`b7431f4e...0a2c14`).

| ID | Sev | Status | Resolution |
|---|---|---|---|
| **M4-1** | MED | **Resolved** | Intentional fail-closed fresh-no-focus hardening (`src/planner.blood:2031`: explicitly present empty/whitespace/non-string `target` on unplaced `type` rejected even when `focus` & `refusing` are absent; absent `target` remains `at_focus`) explicitly documented in `AGENTS.md` §3.2 and `docs/STDIO_PROTOCOL.md` §6.5. |
| **M4-3** | MED | **Resolved** | Removed all `step.label`/`step.error`/`run.stuck` interpolations and `stepPreviews` console output from `harness/smoke_live.mjs`; hardened `sanitizeError()` to strip curly-quoted spans, straight-quoted spans, and step-label text (`RAW_TEXT_CANARY` canary verified stripped). |
