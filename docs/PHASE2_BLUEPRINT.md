# Phase 2 Implementation Blueprint — `bloody-stoop` (Etappe 1, Gate 2)

Copy-paste-ready spec for Astra 6.3 Slot 1 (Core Builder). Every string, table,
transition, and signature below is transcribed verbatim from the oracle at
`stoop` `feat/speed-round-low-risk` @ `b74bb2e`
(`/home/leon211/Projects/cua-agent-turbo`, strictly read-only) or verified
line-by-line against `/home/leon211/.blood/toolchains/v0.0.26/share/skill/std.sig`.
Zero guessing. If this blueprint and the oracle disagree, the oracle wins — file
a red test, never silently "fix" toward looser behavior.

Oracle files this blueprint is derived from (read-only, do not modify):
`agent/src/partial.ts`, `agent/src/tools.ts`, `agent/src/chat.ts`,
`agent/src/loop.ts`, `daemon/src/guard.rs`, `agent/test/partial.test.ts`,
`agent/test/tools.test.ts`.

Blood rules (see `BLOOD_CHEATSHEET.md`): no `/* */` comments (use `//`),
no trailing `;` except bodiless `service` op signatures, no `as` casts
(use `.to_u64()` etc.), no `@derive(Clone)` (use `@derive(Copy)` /
`linear struct`), `let` is mutable by default, repeat `mut`/`move` at call
sites, helpers shared with tests must be free `priv fn` (not
`priv fn Type.method`), every item is `pub` or `priv` (bare = lint
`unwired_export`). Serialize all `blood` runs with
`flock /tmp/bloody-stoop-build.lock` (exact command in `AGENTS.md` §6).
`package.blood` stays exactly:

```blood
Package {
    name: "bloody_stoop"
    entry: "bloody_stoop.main"
    toolchain: "0.0.26"
    caps: [.Stdio]
    test_caps: [.Stdio]
}
```

---

## 1. Module Architecture & Blood Algebraic Effects Layout

### 1.1 Concrete file split (pure-`std`, `caps: [.Stdio]`)

| File | Namespace | Contents | `std.sys.Stdio`? |
|---|---|---|---|
| `src/types.blood` (optional; inline in `planner` if preferred) | `bloody_stoop` | `Call`, `Step`, `Access` (`safe`/`full`) value types | No |
| `src/unpacker.blood` | `bloody_stoop` | `Items` scanner (§2.1), `unpack`/`single`/`unpacker` (§2.2), SSE line assembler (§2.3) | No |
| `src/guard.blood` | `bloody_stoop` | Pure `Guard` struct + shell lexer (§4), `HardGuard` service + Strict layer (§1.2) | No |
| `src/planner.blood` | `bloody_stoop` | `pixels`, `plain`, `short`, `split`, all regex-equivalents, `Planner` state machine (§3), `AccessPolicy` service + layers (§1.2) | No |
| `src/stdio.blood` | `bloody_stoop` | NDJSON line loop only: `StdinLineReader`/`StdoutWriter` wiring, request dispatch to pure core | **Yes** (`needs { std.sys.Stdio }` on its entry fns only) |
| `src/main.blood` | `bloody_stoop` | `pub fn main() -> u8` entry; wires `provide { HardGuard.Strict, AccessPolicy.Safe|Full, std.sys.Stdio }` (default `std.sys.SystemStdio` applies when only `needs { std.sys.Stdio }` is listed) | **Yes** |
| `src/unpacker_tests.blood`, `src/planner_tests.blood`, `src/guard_tests.blood`, `src/stdio_tests.blood` | `bloody_stoop` | `test "..." { provide { ... } { ... } }` blocks; stdio tests add `std.sys.Stdio.Capture` | Tests only via `Capture` |

Hard rule: core logic modules (`unpacker`, `guard`, `planner`) declare **no**
host services in `needs` — no `std.sys.*`, no `std.os.Libc`. The only host
effects in core are the two project services below. `src/main.blood` is the
sole composition root (today it holds a placeholder `GuardCheck` service —
replace it with §1.2; do not keep both).

### 1.2 Service / layer design (exact Blood v0.0.26 shapes)

```blood
namespace bloody_stoop

// --- Non-bypassable hard guard: checked for EVERY text/stroke, in BOTH
// access modes, even after user approval. There is deliberately NO
// "allow everything" layer for this service. The only layer is Strict.
pub service HardGuard default HardGuard.Strict {
    fn check_text(text: str) -> bool;
    fn check_stroke(stroke: Stroke) -> bool;
}

pub layer HardGuard.Strict: HardGuard {
    fn check_text(text: str) -> bool {
        // delegate to pure Guard in guard.blood; false == blocked
        guard_text_ok(text)
    }
    fn check_stroke(stroke: Stroke) -> bool {
        guard_stroke_ok(stroke)
    }
}

// --- Access policy: safe vs full, plus the objection hook surface.
pub service AccessPolicy default AccessPolicy.Safe {
    fn is_full() -> bool;
    fn ask_reason(step: Step) -> Option<str>;
}

pub layer AccessPolicy.Safe: AccessPolicy {
    fn is_full() -> bool { false }
    fn ask_reason(step: Step) -> Option<str> {
        // planner-internal rules already filled step.ask in describe();
        // this op only adds the external objection() result (§3.6)
        external_objection(step)
    }
}

pub layer AccessPolicy.Full: AccessPolicy {
    fn is_full() -> bool { true }
    fn ask_reason(step: Step) -> Option<str> {
        external_objection(step)
    }
}
```

Wiring rules Astra must honor:

- `HardGuard` is called from `planner` (every `type` text, every `key`
  stroke sequence via `Guard.text`/`Guard.stroke` parity, §4) **and** from
  `stdio` (paste path). `AccessPolicy.Full` must never skip, wrap-around,
  or shadow `HardGuard.Strict`: provide both layers side by side,
  `provide { HardGuard.Strict, AccessPolicy.Full } { ... }`. A wrapping
  layer (`layer S.Wrap: S needs { S } { ... .. }`) over `HardGuard` is
  forbidden in this design.
- Default-layer trap: a root `main` listing `needs { HardGuard }` without
  `provide` silently gets `HardGuard.Strict` (the `default` layer). That
  is safe here (Strict is the only layer), but `main` must still list
  `provide { HardGuard.Strict, ... }` explicitly so audits can grep it.
- `objection()` (§3.6) depends on loop-owned mutable state (`declined`,
  `declined_texts`, `was_declined`). Do **not** hide that state inside a
  layer. Keep it in the pure planner/loop struct; the service op
  `ask_reason` is only the call-site seam: `describe()` fills `step.ask`
  from fixed rules first, then `plan()` does
  `if (!step.error) step.ask ??= objection(step)` (oracle semantics —
  own rules always win over the objection; error steps never ask).
- Stateful `Guard` (home/folder/line memory, §4): implement as a pure
  struct with `mut` methods in `guard.blood`; the Strict layer delegates
  to pure functions over an explicit `Guard` value passed by the caller.
  Compile the service stub first and run `blood check` before writing
  bodies — if a stateful-layer signature fights the checker, keep the
  pure struct as the real API and make the layer a thin
  `view`-parameter wrapper. Never widen a layer op's `fails` row beyond
  the service op's row.
- Tests: pure tests need no `provide` for core fns. Service tests use
  `provide { HardGuard.Strict, AccessPolicy.Safe } { ... }`; stdio tests
  additionally use `provide { std.sys.Stdio.Capture, ... }` with
  `std.sys.Stdio.Capture.feed_text("...\n")` /
  `std.sys.Stdio.Capture.stdout_text()?`.

---

## 2. Complete `unpacker` + SSE Spec (`partial.ts`, `tools.ts`, `chat.ts`)

### 2.1 `Items("actions")` — exact state and char-by-char transitions

Verbatim oracle (`partial.ts`, whole file):

```ts
export class Items {
  #key: string;
  #text = "";
  #read = 0;
  #depth = 0;
  #string = -1;
  #name = "";
  #listed = false;
  #start = -1;

  constructor(key: string) {
    this.#key = key;
  }

  push(piece: string): unknown[] {
    const found: unknown[] = [];
    this.#text += piece;
    for (; this.#read < this.#text.length; this.#read++) {
      const at = this.#read, letter = this.#text[at];
      if (this.#string >= 0) {
        if (letter === "\\") {
          if (at + 1 === this.#text.length) break;
          this.#read++;
        } else if (letter === '"') {
          if (this.#depth === 1) this.#name = this.#text.slice(this.#string + 1, at);
          this.#string = -1;
        }
      } else if (letter === '"') {
        this.#string = at;
      } else if (letter === "{" || letter === "[") {
        this.#depth++;
        if (this.#depth === 2) this.#listed = letter === "[" && this.#name === this.#key;
        if (this.#depth === 3 && this.#listed) this.#start = at;
      } else if (letter === "}" || letter === "]") {
        if (this.#depth === 3 && this.#listed) {
          try {
            found.push(JSON.parse(this.#text.slice(this.#start, at + 1)));
          } catch {
            this.#listed = false;
          }
        }
        this.#depth--;
      }
    }
    return found;
  }
}
```

State variables (Blood: keep `#text` as `std.bytes.Bytes`, scan bytes —
see UTF-8 rule in §2.3; `#string`/`#start` use `-1` sentinel, in Blood use
`Option<u64>` or `i64` with `-1`, never an unchecked cast):

| Var | Init | Meaning |
|---|---|---|
| `#key` | ctor arg (`"actions"`) | Top-level key whose list is unpacked |
| `#text` | `""` | All pieces concatenated so far |
| `#read` | `0` | Next unscanned index into `#text` |
| `#depth` | `0` | `{`/`[` nesting outside strings |
| `#string` | `-1` | Start index of current string, `-1` = not in string |
| `#name` | `""` | Last completed depth-1 string (raw slice, escapes NOT decoded) |
| `#listed` | `false` | Current depth-2 container is the wanted list |
| `#start` | `-1` | Start index of current candidate item |

Transition table (per char at `at`, `letter = text[at]`, loop increments
`#read` each iteration unless noted):

| Condition | Action |
|---|---|
| `#string >= 0` and `letter == '\\'` | If `at + 1 === text.length`: **`break`** (stop scanning; `#read` stays on the backslash — the `for` increment does NOT run on `break`, so the next `push` rescans the same backslash and then skips its escaped char). Else `#read++` (skip escaped char; loop increment advances past it). |
| `#string >= 0` and `letter == '"'` | If `#depth === 1`: `#name = text[#string+1 .. at]` (raw, still-escaped slice). `#string = -1`. |
| `#string >= 0`, any other char | Nothing. |
| `#string < 0` and `letter == '"'` | `#string = at`. |
| `#string < 0` and `letter` is `{` or `[` | `#depth++`. If `#depth === 2`: `#listed = (letter === "[") && (#name === #key)`. If `#depth === 3 && #listed`: `#start = at`. |
| `#string < 0` and `letter` is `}` or `]` | If `#depth === 3 && #listed`: try `found.push(JSON.parse(text[#start .. at+1]))`; on parse error `#listed = false` (halting: nothing more is collected from this list; comment: "Something is wrong from here on. The end of the reply clears it up." — in practice a fresh `Items` is created per call id per reply, §2.2). Then `#depth--` (always, even on parse success/failure). |
| otherwise | Nothing. |

Consequences Astra must reproduce exactly (all covered by
`partial.test.ts`, chunk sizes `1, 2, 3, 7, TEXT.length` must deep-equal):

- Depth 1 = top object, depth 2 = value of a top-level key, depth 3 =
  item inside that value. Only depth-3 closings inside a `#listed`
  depth-2 `[` emit items. Nested `{...}` inside an item (depth 4)
  neither emits nor resets `#start`.
- `#name` is only set by strings closing at depth 1, and `#listed` is
  recomputed at **every** depth-2 open. Duplicate `"actions"` keys: the
  **last** depth-1 `"actions"` string before a `[` wins for that list;
  a second `"actions": [...]` later in the same object re-arms
  `#listed=true` and its items are emitted too (items already emitted
  from the first list stand). A decoy string such as
  `{"note": "mit \"actions\": [{\"falsch\": 1}] im Text", ...}` never
  sets `#name="actions"` at depth 1 (its quotes are inside a string;
  the outer key is `"note"`), and `other: [{x:1}]` has
  `#name="other"` so `#listed=false`.
- Non-list shapes emit nothing: `{"actions": {"action": {"x": 1}}}`,
  `{"actions": "click"}`, `{"actions": [1, "a", null]}`, `[{"actions": [{}]}]`,
  `""`, `{"actions": [{"x": }, {"y": 1}]}` (malformed first item →
  `#listed=false`, so `{"y": 1}` is NOT emitted either).
- Emission timing: an item is returned by the `push` that supplies its
  closing `}` — never earlier, never speculative. Test: pushing up to
  `end-1` (where `end = TEXT.indexOf(',{"action":"key"')`) returns `[]`;
  pushing the char at `end-1` returns `[ACTIONS[0]]` before item 2 starts.
- `partial.test.ts` fixture (verbatim): `ACTIONS = [{ action: "type", text: 'Er sagt: "]}" \\ {[', nested: [{ a: 1 }] }, { action: "key", keys: "Enter" }, {}]` and `TEXT = JSON.stringify({ note: 'mit "actions": [{"falsch": 1}] im Text', other: [{ x: 1 }], actions: ACTIONS, after: [{ y: 2 }] })`. The first item's text contains escaped quotes, `]`, `}`, `\\`, `{`, `[` — string/escape/depth handling must not be fooled by any of them, at every chunk size.

### 2.2 `unpack` / `single` / streaming `unpacker` (`tools.ts`)

Verbatim oracle:

```ts
export function unpack(call: Call): Call[] {
  if (call.name !== "act") return [call];
  const list = (call.args as { actions?: unknown } | null | undefined)?.actions;
  if (!Array.isArray(list) || !list.length) return [{ ...call, args: undefined }];
  return list.map((item) => single(call.id, item));
}

function single(id: string, item: unknown): Call {
  if (typeof item !== "object" || item === null) return { id, name: "act", args: undefined };
  const { action, ...args } = item as Record<string, unknown>;
  return { id, name: String(action), args };
}

export function unpacker(): (...piece: Parameters<Listen>) => Call[] {
  const lists = new Map<string, Items>();
  let foreign = false;
  return (id, name, piece) => {
    foreign ||= name !== "act";
    if (foreign) return [];
    if (!lists.has(id)) lists.set(id, new Items("actions"));
    return lists.get(id)!.push(piece).map((item) => single(id, item));
  };
}
```

Exact edge semantics:

- `foreign |= (name !== "act")` is **sticky for the lifetime of one
  `unpacker()` instance (one reply)** and checked on every piece before
  any scanning: once any piece arrives with a name other than `"act"`,
  every later piece — including `"act"` pieces — returns `[]`. Items
  already returned before the foreign piece stand (loop `complete()`
  reconciliation, §3.7, handles the rest). One `Items` per call `id`
  (`Map<string, Items>`), created lazily on first `"act"` piece.
- `unpack(call)`: non-`"act"` passes through untouched (same object).
  For `"act"`: `args` absent/`null`/non-object → `?.actions` is
  `undefined` → exactly one call `{...call, args: undefined}`.
  `actions` missing, non-array (`"click"`, `{}`, `5`), or empty array
  `[]` → same single error call. Non-empty array → `single(id, item)`
  per element, same `id` for all.
- `single(id, item)`: non-object or `null` item (`7`, `"a"`, `null`,
  `true`, `5`) → `{id, name: "act", args: undefined}`. Object item →
  destructure `action` out, rest is `args`, name is `String(action)`:
  missing `action` → name `"undefined"` (planner then errors
  `There is no action named undefined.`); `action: {}` →
  `"[object Object]"`; `action: 5` → `"5"`; `action: null` → `"null"`.
  **Blood trap:** do not reproduce JS `String()` coercion by stringifying
  arbitrary JSON nodes for `target`/`critical` (§3.5 is fail-closed
  there). For the action *name* slot only, map: Str → itself,
  missing → `"undefined"`, Null → `"null"`, Bool/Number → their JSON
  text, Array/Object → `"[object Object]"` (object) / JS array join —
  simplest faithful rule: use the node's raw JSON text for
  Bool/Number/Null, `"[object Object]"` for Array/Object, `"undefined"`
  for missing. Planner default branch prints the name verbatim, so any
  deviation is observable.
- Planner landing zone (all become one error step, never silent drop):
  `args: undefined` → error `"The arguments are not a valid JSON object."`;
  name `"undefined"` → `"There is no action named undefined."`
  (test: `unpack({actions:[{x:1}]})[0]`). Verified in
  `tools.test.ts` "zerlegt eine Liste…" for args in
  `[undefined, null, {}, {actions: []}, {actions: "click"}, {actions: [7]}, {actions: [null]}]`.

### 2.3 OpenAI SSE framing (`chat.ts` `#ask` / `read`)

Verbatim core (`chat.ts` lines 98–119, 132–148, 150–158):

```ts
let text = "", rest = "", finish = "connection lost", ttft_ms = 0, usage: any;
const calls: ToolCall[] = [];

const read = (line: string) => {
  if (!line.startsWith("data: ") || line === "data: [DONE]") return;
  watchdog.refresh();
  const data = JSON.parse(line.slice(6));
  if (data.error) throw new Error(`${name}: ${data.error.message}`);
  const { delta = {}, finish_reason } = data.choices?.[0] ?? {};
  if (delta.content || delta.tool_calls) ttft_ms ||= ms();
  text += delta.content ?? "";
  for (const part of delta.tool_calls ?? []) {
    const { index = calls.length, function: piece, ...extra } = part;
    const call = (calls[index] ??= { ...extra, type: "function", function: { name: piece.name, arguments: "" } });
    call.function.arguments += piece?.arguments ?? "";
    if (piece?.arguments) listen(call.id, call.function.name, piece.arguments);
  }
  finish = finish_reason ?? finish;
  usage = data.usage ?? usage;
};

// transport:
for await (const chunk of response) {
  const lines = (rest + decoder.decode(chunk, { stream: true })).split("\n");
  rest = lines.pop()!;
  lines.forEach(read);
}
```

Rules, in order:

1. **Byte-chunk reassembly:** arbitrary byte splits (mid-line, mid-UTF-8,
   mid-escape) must be invisible. Oracle uses `TextDecoder` with
   `{stream: true}` (incomplete trailing UTF-8 bytes are held inside the
   decoder) + `rest` carry for the partial last line (`lines.pop()`).
   Blood equivalent: accumulate raw bytes in `Bytes`, split only on
   `\n` (`0x0A` — safe: `\n` never occurs inside a multi-byte UTF-8
   sequence), and decode each complete line; a trailing incomplete
   UTF-8 tail stays buffered (`std.bytes.utf8_rewind_incomplete`,
   §6). Never decode a partial chunk with a failing `to_str()?` and
   never slice `str` at a non-boundary (`utf8_boundary` trap).
2. **Line gate:** a line is processed only if it starts with exactly
   `"data: "` (7 chars incl. space) **and** is not exactly
   `"data: [DONE]"`. Everything else is ignored: `: keep-alive`
   comments, `event:` lines, blanks, `data:[DONE]` without space.
   **Trap:** `watchdog.refresh()` runs *after* this gate — keep-alive
   lines do not refresh the watchdog (`silence_ms`, default `30000`).
3. **Payload parse:** `JSON.parse(line.slice(6))` — note: slice at 6,
   keeping one leading space in the JSON text (harmless whitespace).
   Broken JSON on a `data: ` line throws and propagates (no per-line
   catch). `data.error` truthy → throw `` `${name}: ${data.error.message}` ``
   immediately (even on a chunk with no `choices`).
4. **Delta extraction:** `data.choices?.[0]` may be absent/null →
   `delta = {}`, `finish_reason = undefined`. `ttft_ms` set-once
   (`||=`) when `delta.content` or `delta.tool_calls` is truthy.
   `text += delta.content ?? ""` (non-string content would coerce in JS;
   Blood: Str only, else empty). Per `tool_calls` part:
   - `index` defaults to `calls.length` — Gemini sends unindexed whole
     calls, so each piece **appends a new call**; indexed providers
     (OpenAI/DeepSeek) accumulate `arguments` string pieces into
     `calls[index]`.
   - `...extra` fields (e.g. Gemini `extra.signature`) are preserved on
     the call and must round-trip into raw history.
   - New call shape: `{...extra, type: "function", function: {name: piece.name, arguments: ""}}`.
   - `arguments += piece?.arguments ?? ""`; streaming `listen(id, name, piece.arguments)` fires **only if `piece.arguments` is truthy** (empty-string pieces extend history but do not stream — they cannot complete an `Items` item anyway, but the `seen`/timing difference is observable in loop tests).
5. **Finish/usage:** `finish = finish_reason ?? finish` (initial
   `"connection lost"`); `usage = data.usage ?? usage` (last non-null
   wins; usage commonly arrives on a final chunk without `choices`).
6. **End validation:** after EOF, if
   `(!usage && !usage_optional) || finish ∉ {"stop", "tool_calls", "length", "content_filter"}`
   → throw `` `${name} cut off the answer (${finish})` ``.
   (`length`/`content_filter` still count as completed answers.)
7. **Argument finalization:** per call, `JSON.parse(arguments)`; on
   error, `arguments` is **replaced with `"{}"` in the raw history**
   (comment: "Broken JSON in the history could make the next request
   fail.") and `args` stays `undefined` (→ planner invalid-object error
   via `unpack`, §2.2 — note `unpack` re-reads `args.actions`, and
   `undefined` args yield the single error call, not a crash).
   `raw = {role: "assistant", content: text, tool_calls: calls.length ? calls : undefined}`;
   tokens default `0` per field (`prompt_tokens`,
   `completion_tokens`, `prompt_cache_hit_tokens ??
   prompt_tokens_details.cached_tokens ?? 0`).

---

## 3. Complete `pixels` + `planner` + `objection` Spec (`tools.ts`, `loop.ts`)

### 3.1 `pixels()` — exact arithmetic

Verbatim (`tools.ts` 189–203): if `call.args` is not an object or is
`null`, return `call` unchanged. Copy args shallowly. Axes in order
`x`, `y`, `to_x`, `to_y`; for `x`/`to_x`: `size = shot.width`,
`shown = shot.image_width`; for `y`/`to_y`: `size = shot.height`,
`shown = shot.image_height`. Per axis, only when `typeof value === "number"`
(non-numbers untouched):

- Out of range → `NaN`: `value < 0 || (grid ? value > grid : value >= shown)`.
  So grid mode allows `value == grid` (right/bottom edge, clamped below);
  pixel mode rejects `value == shown`.
- Grid mode else-branch: `min(round(value * size / grid), size - 1)`.
- Pixel mode else-branch (small-picture center):
  `floor((value + 0.5) * size / shown)`.

Verified vectors (`tools.test.ts`, shot `1600x900`, image `1600x900`,
grid `1000`): `{500,500}→{800,450}`; `{0,0}→{0,0}`, `{1000,1000}→{1599,899}`,
`{999,999}→{1598,899}`; pixel `{1200,5}→{1200,5}`, `{0,899}→{0,899}`;
half-size image `800x450`: `{0,449}→{1,899}`, `{799,100}→{1599,201}`;
grid ignores image size: `{500,500}` grid→`{800,450}` even at `800x450`.
Out-of-range → `{x: NaN, y: NaN}` for `{1200,-5}` grid, `{1600,900}`
pixel, `{900,450}` at `800x450` pixel. Non-number/odd args pass through:
`{keys:"Tab"}`, `undefined`, `null`, `{x:"7"}` unchanged.

**Blood note:** JS `Math.round(v)` for `v >= 0` equals
`std.f64.floor(v + 0.5)`. Planner re-rounds axes after the finiteness
check (`a[axis] = Math.round(a[axis])` — for negative halves JS rounds
toward +∞: `Math.round(-0.5) == -0`, `Math.round(-1.5) == -1`; negatives
cannot reach there because `pixels` already made them `NaN` and the
finiteness check rejects `NaN`/`±Infinity` first — but an un-`pixels`-ed
call can carry them, so implement `round_half_up(x) =
floor(x + 0.5)` on the raw f64 and only then convert with clamp:
`max(n, 0).to_u64()` per cheatsheet float→int trap). `NaN` in Blood:
`std.f64.is_nan`; produce it via `0.0/0.0` equivalent the toolchain
accepts or keep an explicit `Option<f64>`/`invalid` flag internally —
observable behavior must be identical: conversion to daemon params never
happens for `NaN` (planner errors first).

### 3.2 Verbatim tables: `CLICKS`, `WHEEL`, `ALIASES`, `split`, `plain`, `short`

```ts
const CLICKS: Record<string, [string, string, number]> = {
  left: ["Click", "left", 1], double: ["Double-click", "left", 2], triple: ["Triple-click", "left", 3],
  right: ["Right-click", "right", 1], middle: ["Middle-click", "middle", 1],
};
const WHEEL: Record<string, [number, number]> = { up: [0, -1], down: [0, 1], left: [-1, 0], right: [1, 0] };
const ALIASES: Record<string, string> = { control: "ctrl", strg: "ctrl", option: "alt", win: "super", windows: "super", meta: "super", cmd: "super" };
const split = (keys: string) => keys.toLowerCase().split("+").map((key) => key.trim().replace(/_[lr]$/, "")).map((key) => (Object.hasOwn(ALIASES, key) ? ALIASES[key] : key));
const HELD_BUTTON = /^(left|right|middle) button$/;
export const plain = (text: string) => text.trim().replace(/\s+/g, " ").toLowerCase();
```

- `split`: Unicode lower-case, split on `+`, trim each part, strip one
  trailing `_[lr]` (so `Control_L`→`control`→`ctrl`, `KP_Enter` keeps
  `kp_enter` — no suffix match), alias lookup is own-property only
  (`constructor` stays `"constructor"` — prototype pollution must not
  create an alias; modifier validation then rejects it).
  Empty string → `[""]`. `"Alt + f4"` → `["alt","f4"]`.
- `plain`: trim, collapse every whitespace run (`\s+`, Unicode) to one
  space, lower-case. Used for target equality, `objection` text keys.
- `short(text, max)` verbatim:

```ts
export function short(text: string, max: number): string {
  const line = text.trim().replace(/\s+/g, " ");
  if (line.length <= max) return `“${line}”`;
  const half = Math.floor(max / 2);
  return `“${line.slice(0, half)} […] ${line.slice(-half)}” (${text.length} characters)`;
}
```

Note: quotes are U+201C/U+201D, ellipsis literal ` […] `, length counts
the **original** untrimmed `text.length`. Verified:
`short(" a\n b ", 10) == "“a b”"`;
`short("harmlos ".repeat(100) + "rm -rf ~", 60)` matches
`/^“harmlos .* \[…\] .*rm -rf ~” \(808 characters\)$/`.
Blood: `line.slice(-half)` on UTF-8 — slice by code points/bytes with
boundary guards (`floor_char_boundary`), never raw byte cuts mid-char.

- `flagged` / `place` / `unnamed` (computed once per `describe`, §3.3):
  `flagged = a.critical === false ? undefined : "The model marks this as critical."`;
  `place = a.target ? short(String(a.target), 60) : "an unnamed spot"`;
  `unnamed = a.target ? undefined : "The model does not say what is there."`
  (`a.target` truthiness is JS: `0`/`""`/`false`/`null`/missing falsy;
  `[]`/`{}` truthy — see matrix §3.5. In Blood evaluate truthiness by
  JSON kind: Null/Bool-false/Number-0/Str-"" are falsy; everything else
  incl. empty Array/Object truthy.)

### 3.3 `planner` state machine — complete `b74bb2e` semantics

State (all private to one `planner(access, objection)` instance):

| Var | Init | Meaning |
|---|---|---|
| `terminal_lines: {text}[]` | `[]` | Texts that can be in a terminal without Enter having run them |
| `inside: bool` | `false` | Last really clicked/typed spot was the terminal |
| `focus: {at, target} \| undefined` | `undefined` | Focus after everything *planned* so far |
| `clicked: typeof focus` | `undefined` | Focus after last step that *really ran* (`done()`) |
| `refusing`, `refused` | `false, false` | Unplaced-type lock: `refusing` = planned now, `refused` = snapshot at last `done()` (§3.4) |
| `planned`, `ran` | `0, 0` | Counters; `planned !== ran` at `begin()` = last reply did not run to the end |
| `held: string[]` | `[]` | What daemon keeps down now (set only via `sync`) |
| `holding: string[]` | `[]` | What will be held after everything planned so far |

`sync(now = [])` (daemon said what is held after last step; after an
error that is nothing): `held = now` — **only** `held`. `held()` returns it.

`begin()` verbatim:

```ts
if (planned !== ran) [clicked, inside] = [undefined, false];
focus = clicked;
refusing = refused;
holding = [...held];
planned = ran = 0;
```

`plan({name, args})` verbatim skeleton:

```ts
const step = describe(name, args), { done, at } = step;
if (!step.error) step.ask ??= objection(step);
const is_spot = at && ["click", "type"].includes(name);
if (is_spot) refusing = false;
const spot = focus = is_spot && !step.ask ? { at, target: args.target } : undefined;
planned++;
if (step.ask && held.some((name) => HELD_BUTTON.test(name))) {
  return { label: step.label, error: "The user would have to approve this, but that is not possible while a mouse button is held. Call `release` alone first, then use `drag`." };
}
return { ...step, done: () => {
  done?.(); ran++; clicked = spot;
  if (is_spot) refused = refusing;
  if (step.at || name === "type") inside = name === "type" && Boolean(args.terminal);
}};
```

Exact `done()` closure captures (Blood: mirror with explicit captured
values + a `done` callback slot on `Step`; the planner counters/flags
must update from the same captured `spot`/`is_spot`, and `refusing`
must be read **at `done()` call time**, not at plan time):

- `done?.()` — the step's own done (only `key`-Enter has one, §3.4) runs first.
- `ran++`; `clicked = spot` (the const computed at plan time — possibly
  `undefined` for non-spots and for asked spots).
- `if (is_spot) refused = refusing` — live read.
- `if (step.at || name === "type") inside = (name === "type") && Boolean(args.terminal)`
  — typing without a spot also says where focus is; a `type` step sets
  `inside` purely from its own `terminal` flag; a click at a spot sets
  `inside=false`; other steps with `at` (drag/hold/release) leave it.

`describe()` executes **before** `objection` and mutates state at plan
time (this ordering is load-bearing): `holding` pushes/clears,
`terminal_lines` pushes, `refusing/refused` set on type-refusal.
Check order inside `describe` (exact):

1. `args` not an object or `null` → `{label: name, error: "The arguments are not a valid JSON object."}`.
2. Unplaced-`type` focus reuse / refusal (§3.4) — may return error.
3. Axis finiteness → error (below). Axes: `drag` → `[x,y,to_x,to_y]`;
   `click|scroll|type` (not `at_focus`) → `[x,y]`; else `[]`.
   `at_focus = name==="type" && a.x===undefined && a.y===undefined`.
   Error: `` `${name==="drag" ? "x, y, to_x and to_y must all" : "x and y must both"} be numbers inside the screenshot. Say where on it this is.` ``
4. Round each axis (`Math.round`).
5. `button_held = holding.find(HELD_BUTTON)`; if set and name ∈
   `{click,drag,type}` → error `` `The ${button_held} is still held. Call \`release\` first.` ``
6. If `name==="type" && holding.length` → error
   `` `Text cannot be entered while something is held (${holding.join(", ")}). Call \`release\` first.` ``
7. Modifiers: `[a.modifiers ?? []].flat().map(k => split(String(k))[0])`;
   any ∉ `{ctrl,shift,alt,super}` → error
   `"modifiers can only be ctrl, shift, alt and super."`
   (Blood: Str elements only count as their text; non-Str elements —
   JS `String(k)` — map Number→JSON text, Bool→`"true"/"false"`,
   Null→`"null"`, missing→`"undefined"`; all fail validation except a
   Str exactly naming a modifier after `split(...)[0]`.)
8. `down = dedupe([...holding, ...modifiers])` (insertion order);
   `down_with = down.length ? " with " + down.join("+") : ""`.
9. `flagged`/`place`/`unnamed` (§3.2), then the per-action switch (§3.4).

### 3.4 Per-action `describe` — every label, ask, run, error (verbatim)

**Pre-switch `type` unplaced handling** (`is_placed = a.x !== undefined || a.y !== undefined`):

```ts
if (name === "type" && !is_placed) {
  const [field, last] = [a.target, focus?.target].map((target) => (typeof target === "string" ? plain(target) : ""));
  if (focus && (field ? field === last : !full && ["", undefined].includes(a.target))) [a.x, a.y] = focus.at;
  else if (focus || refusing) {
    refusing = refused = true;
    const called = (target) => (typeof target === "string" && target ? short(target, 60) : "an unnamed spot");
    return { label: name, error: focus
      ? `The last click was on ${called(focus.target)}, but this text is for ${called(a.target)}. Give x and y of that field. If it only appears after the click, look at the new screenshot first.`
      : "It is not clear where this text goes. Give x and y of the field." };
  }
}
```

Reuse fills `[x,y]` from `focus.at` (step then has `at`, clicks again in
`run`); with no name (`field==""`) in `safe` only, reuse is allowed for
`target ∈ {"", undefined}` exactly. Otherwise, if `focus` exists **or**
`refusing` is set, hard error (no `run`, no `ask`, `label = name`).
If neither, fall through to the `at_focus` path (text to focused window,
no click in `run`) — this is the launcher path (§3.5) and the
after-`Tab` path (key steps wipe `focus`, §3.3).

**`click`**: `[verb, button, count] = CLICKS[a.kind] ?? CLICKS.left`
(unknown/missing kind → left-click defaults, no error);
`target = String(a.target ?? "")`;
`rule = (full ? DESTRUCTIVE : TARGETS).test(target) ? "This may be hard to undo." : undefined`;
if `button==="middle" && TERMINAL.test(target)` →
`rule = pasted("The middle button pastes text there that nobody has checked.")`
(overrides rule, pushes terminal line — see `pasted` below);
else if `!full && down.includes("alt")` →
`rule ??= "With alt, a click can download something."`;
`unclear = full ? ((!target || VAGUE.test(target)) && flagged) || undefined : (unnamed ?? flagged)`;
return `{label: `${verb}${down_with} on ${place} at ${x},${y}`, at: [x,y], ask: rule ?? unclear, run: [["input.pointer", {action:"click", x, y, button, count, ...(modifiers.length ? {modifiers} : {})}]]}`.
Note `String(a.target ?? "")` coercion exists here (JS): `{}`→
`"[object Object]"`, `5`→`"5"`, `[]`→`""`, `null/missing`→`""`.
Blood must reproduce the *test* outcome on that string (VAGUE/TARGETS
matching), not trap: map by kind — Str→itself, Null/missing→`""`,
Number/Bool→JSON text, Array→`""` for `[]` else JS join with `,`
(flatten nested; `null` elem→`""`), Object→`"[object Object]"`.

**`drag`**: `ask = dropped(a.target, a.to_target, flagged)`;
`label = ` `` `Drag${down_with} ${place} at ${x},${y} to ${a.to_target ? short(String(a.to_target),60) : "an unnamed spot"} at ${to_x},${to_y}` ``;
`at:[x,y], to:[to_x,to_y]`;
`run: [["input.pointer", {action:"drag", x, y, to_x, to_y, ...(modifiers.length?{modifiers}:{})}]]`.

**`hold`**: `[,button] = String(a.keys).trim().match(/^mouse (left|right|middle)$/i) ?? []`.
Keyboard branch: `keys = split(String(a.keys))`; push keys not already
in `holding`; `{label: `Hold ${a.keys}`, ask: full ? undefined : flagged, run: [["input.key", {keys: a.keys, action:"hold"}]], waits: true}`.
Mouse branch: if `button_held` → error `` `The ${button_held} is held already.` ``;
if `!isFinite(x)||!isFinite(y)` → error
`"A mouse button also needs x and y inside the screenshot."`;
round x/y; push `` `${button} button` `` (lowercased) to `holding`;
`{label: `Hold the ${button} mouse button${down_with} on ${place} at ${x},${y}`, at:[x,y], waits:true, ask: full ? dropped(a.target,a.target,flagged) : "The mouse button stays down, so this can become a drag to anywhere.", run: [["input.pointer", {action:"hold", x, y, button}]]}`
(button in label/run lower-cased; `down_with` computed before push).

**`release`**: `run=[["input.release",{}]]`, `label = holding.length ? `Release ${holding.join(", ")}` : "Release everything"`;
then `holding = []` (immediately, at plan time);
`is_somewhere = a.x!==undefined || a.y!==undefined`;
if `!button_held || !is_somewhere` → `{label, run}`;
if `!isFinite(x)||!isFinite(y)` → error
`"x and y must both be numbers inside the screenshot. Say where on it this is."`;
round; `run.unshift(["input.pointer",{action:"release", button: button_held.split(" ")[0], at:[x,y]}])`;
`{label: `${label} on ${place} at ${x},${y}`, to:[x,y], ask: dropped(undefined, a.target, flagged, false), run}`.

**`scroll`**: if `!WHEEL[direction]` → error
`"direction must be up, down, left or right."`;
`[dx,dy]=WHEEL[direction]`;
`{label: `Scroll ${direction} ${amount}x`, run: [["input.pointer",{action:"scroll", x, y, dx: dx*amount, dy: dy*amount}]]}`
(amount used raw — `undefined`→`NaN` params in JS; Blood: Number value
or `NaN` flag through; do not clamp — oracle doesn't).

**`key`**: `keys = [...split(String(a.keys)), ...holding]`;
`has(...)` membership; `enter = has("enter","return","kp_enter","iso_enter","linefeed")`;
`ctrl=has("ctrl")`, `alt=has("alt")`;
`runs = enter || (ctrl && has("j","m","o"))` (ctrl+j/m/o submit a shell line too);
`lines = [...terminal_lines]` snapshot; `command = lines.map(text).join(" ")`;
rules in exact order:
- `full`: `runs && COMMANDS.test(command)` → `` `Runs in the terminal: ${short(command,200)}` ``;
  else `(has("delete","del","kp_delete") && (flagged || has("shift")))` →
  `"This often deletes something."`
- `safe`: `runs && command` → `` `Runs in the terminal: ${short(command,200)}` ``;
  else `has(delete…)` → `"This often deletes something."`;
  else `enter && ctrl` → `"This often sends something."`;
  else `(alt && has("f4")) || (ctrl && has("q"))` → `"This closes a program."`;
  else `alt && has("f2")` → `"This opens a prompt that runs commands."`
`done = enter ? () => { if (inside) terminal_lines = terminal_lines.filter(l => !lines.includes(l)); } : undefined`
— identity filter over the snapshot: only pre-Enter lines are forgotten,
only when `inside` at `done()` time; declined Enter (done never called)
keeps asking. Return
`{label: `Press ${a.keys}${holding.length ? ` while holding ${holding.join("+")}` : ""}`, ask: rule ?? (full ? undefined : flagged), run: [["input.key", {keys: a.keys}]], done}`.

**`type`** (after pre-switch reuse/refusal): `text = String(a.text)`
(JS coercion: missing→`"undefined"`, `null`→`"null"`, Number→JSON text,
Bool→`"true"/"false"`, Array→join `,`, Object→`"[object Object]"` —
Blood map by kind as in `click`; `run` still sends raw `a.text` value
in JS — Blood sends the coerced string; observable only for non-Str
text, which the daemon would reject — keep error-free parity);
if `a.terminal` (truthy) `terminal_lines.push({text})` **at plan time**;
`rule`: `COMMANDS.test(text)` →
`"The text contains a command that can change a lot."`;
else `!full && a.terminal && /[\r\n]/.test(text)` →
`"A line break can run the command in the terminal right away."`;
`run = at_focus ? [] : [["input.pointer",{action:"click",x,y}]]`;
if `a.replace && !a.terminal` push `["input.key",{keys:"ctrl+a"}]`;
push `["input.text",{text:a.text, paste_keys: a.terminal ? "ctrl+shift+v" : "ctrl+v"}]`;
return `{label: `Type into ${place}: ${short(text,100)}`, at: at_focus?undefined:[x,y], ask: rule ?? (full ? undefined : (unnamed ?? flagged)), typed:{text, is_placed}, run}`.
(`terminal`/`replace` evaluated by JS truthiness on raw JSON values.)

**`wait`**: `seconds = min(max(Number(a.seconds)||1, 1), 10)`;
`{label: `Wait ${seconds} s`, seconds}` (no `run`).
`Number(...)`: Number→itself, Str→parsed or `NaN`, missing/Bool/Object→
`NaN`/`1`/`0`; `||1` maps `0`/`NaN`→`1`. Verified: `99→10`.

**default**: `{label: name, error: `There is no action named ${name}.`}`.

Helpers verbatim:

```ts
function pasted(why: string): string {
  terminal_lines.push({ text: "text that was dropped or pasted there" });
  return why;
}
function dropped(what: unknown, where: unknown, flagged: string | undefined, is_whole = true): string | undefined {
  const names = [what, where].map((name) => String(name ?? ""));
  const [, to] = names;
  if (TERMINAL.test(to)) return pasted("What is dropped into a terminal is not checked like typed text.");
  if (names.some((name) => (full ? DESTRUCTIVE : TARGETS).test(name))) return "This may be hard to undo.";
  if (!full && PLACES.test(to)) return "This may move or copy files.";
  if (!to || is_whole && !names[0]) return full ? flagged : "The model does not say what is dragged where.";
  return full ? undefined : flagged;
}
```

`dropped` string coercion: `String(name ?? "")` by kind as above
(missing/`null`→`""`). `pasted` pushes the sentinel line at plan time
so the following Enter asks with `… dropped or pasted …` in its text.

### 3.5 Fail-closed `target` / `critical` matrix + launcher rule

`field`/`last` (focus-reuse equality) use **real strings only**:
`typeof target === "string" ? plain(target) : ""`. Never coerce.

| `target` (type call, unplaced) | `field` | Reuse after click-focus? | If `focus`/`refusing` and no reuse |
|---|---|---|---|
| `"Feld"` matching click `plain` (e.g. click `" Feld  E-Mail"`, type `"feld e-mail"`, `"FELD\nE-Mail"`) | normalized | **Yes** (`at=[7,8]`, click in run) | — |
| `undefined` (missing) | `""` | Safe only: yes (asks `The model does not say what is there.`, `at=[7,8]`, click+text run); Full: **no** → error below | `The last click was on <called(last)>, but this text is for an unnamed spot. Give x and y…` |
| `""` | `""` | Same as missing | Same |
| `" "`, `"\n"` | `""` (plain) | **No** (not in `["",undefined]` list — raw value check) | Same refusal error |
| `false`, `0`, `null` | `""` | **No** (raw `includes` fails) | `…for an unnamed spot…` |
| `5` | `""` | No | Same |
| `[]` | `""` | No | Same |
| `{}` | `""` | No (`called`→`an unnamed spot`) | Same |
| `{"toString": 0}` | `""` | No; must **not** throw — `called`→`"an unnamed spot"` | `The last click was on “Suche”, but this text is for an unnamed spot. Give x and y of that field. If it only appears after the click, look at the new screenshot first.` |
| mismatched Str (e.g. click `"button Neuer Tab"`, type `"Suche"`) | normalized ≠ | No | `The last click was on “button Neuer Tab”, but this text is for “Suche”. Give x and y of that field. If it only appears after the click, look at the new screenshot first.` |

No-focus variant (focus undefined but `refusing` true): error is exactly
`"It is not clear where this text goes. Give x and y of the field."`
(`called` not used). Verified lock behavior (`tools.test.ts` suite
"bleibt Text ohne Stelle danach abgelehnt"): after `after_error`
(click planned, mismatched type refused, click `done()`, `begin()`),
unplaced type stays refused across `[]`, `super`, `ctrl+l`, `Tab`,
`wait`, `scroll`, `drag`, half-spot click `{x:5}`, and across replies
where intervening steps ran — **no key exception clears it**. It clears
only when a click/type **with a spot is planned** (`refusing=false` at
plan) **and that spot's `done()` runs** (`refused=refusing` snapshot);
planned-but-declined spots do not count (verified: plan click, `begin()`,
still refused; run it, `begin()`, type reuses focus; `Tab` afterwards
still reuses via `focus` chain). Note the streaming race (comment in
oracle): click planned *before* the refused type in the same reply —
its late `done()` copies the then-current `refusing=true` into
`refused`, so the lock survives `begin()`.

Placed steps (`x`,`y` given): `place`/`unnamed` by JS truthiness —
`target` `0`/`false`/`null`/`""`/missing → `place="an unnamed spot"`,
`unnamed="The model does not say what is there."`; `5`→`place="“5”"`,
`unnamed=undefined`; `[]`→`place="“”"` (truthy, `String([])=""`),
`{}`→`place="“[object Object]”"`, `{"toString":0}`→`"[object Object]"`;
`" "`→`place="“”"`, `unnamed=undefined` (truthy). Safe click ask =
`rule ?? (unnamed ?? flagged)`; full click ask =
`rule ?? (((!target || VAGUE) && flagged) || undefined)` where
`!target` is JS truthiness of the *stringified* `target`
(`String(a.target ?? "")`) — `[]`→`""` counts vague-empty in full.

`critical` matrix (all actions carrying it): only boolean literal
`false` (JSON `false`, `node.is_bool() && as_bool()==false`) yields
`flagged=undefined`. `true`, missing, `"false"`, `0`, `null`, `{}`, `[]`
all yield `flagged="The model marks this as critical."` (Blood:
`match obj.get("critical") { .Some(n) => if n.is_bool() { !(n.as_bool() ?? true) } else { false }, .None => false }` — cheatsheet §7).

**Launcher rule (`super` + `type`, `target:"launcher"`, no coords):**
 emergent, not a special case — do not add `target=="launcher"`
matching. Sequence in one list: `key super` plans fine and wipes
`focus=undefined` (every non-spot plan sets `focus=undefined`, §3.3)
without touching `refusing`; following unplaced `type` sees
`focus=undefined && refusing=false` → falls through to `at_focus`,
`run=[["input.text", …]]`, `at=undefined`, no ask (critical false).
Verified for both access modes incl. following `Enter`
(`[super, type "Rechner", Enter]` → runs
`input.key super`, `input.text`, `input.key Enter`; label
`Type into “Suche”: “Rechner”` shape). **Oracle-vs-AGENTS note:**
AGENTS §3.3 says other `key`s require prior focus/click — the oracle
planner has **no such gate** (focus-for-keys is a system-prompt rule,
`loop.ts` line 123). Phase 2 planner must match the oracle code, not
add a key gate; flag any deviation as a mutant (M13/M15 area).

**Half/outside spots never become `at_focus`:** any of
`{x:5}`, `{y:5}`, `{x:NaN,y:5}`, `{x:5,y:NaN}`, `{x:NaN}`,
`{y:Infinity}`, `{x:"5",y:5}`, `{x:null,y:null}` on placed `type` →
error `x and y must both be numbers inside the screenshot…` (or drag
variant). `pixels`-produced `NaN` (e.g. `{x:1600,y:5}` pixel mode,
`{x:1001,y:1001}` grid 1000, `{x:-1}` grid) errors identically *after*
`pixels`; unplaced type with grid (no x/y at all) stays legal.

### 3.6 Regexes verbatim + linear-time Blood translations

Verbatim (`tools.ts` 141–185; `any(...)` joins sources with `|`, flag `i`):

```js
const any = (...parts) => new RegExp(parts.map(p => p.source).join("|"), "i");
DESTRUCTIVE = any(
  /löschen|entfernen|papierkorb|leeren|verwerfen|überschreiben|zurücksetzen|formatieren|kündigen|deinstallieren/,
  /bestellen|bezahlen|überweisen|\b(kaufen|buchen)\b/,
  /\b(delete|remove|erase|wipe|trash|discard|overwrite|reset|uninstall|buy|purchase|order|pay|checkout|transfer)\b/,
  /\bformat\s+(disk|drive|partition|volume|usb|sd)\b|^\W*(button|knopf|schaltfläche)?\W*format\W*$/);
TARGETS = any(DESTRUCTIVE,
  /installieren|senden\b|schicken\b|einreichen|veröffentlichen|freigeben|\b(posten|teilen)\b/,
  /\b(send|submit|publish|share|install)\b/);
VAGUE = /^\W*(button|knopf|schaltfläche)?\W*(ok|okay|yes|ja|confirm|bestätigen|continue|weiter|fortfahren|proceed|apply|anwenden|allow|erlauben)\W*$/i;
TERMINAL = /terminal|konsole|console|\bshell\b|kommandozeile|eingabeaufforderung|command (line|prompt)/i;
PLACES = /ordner|verzeichnis|laufwerk|schreibtisch|\b(folder|directory|drive|usb|desktop|datei|file|cloud|upload)/i;
COMMANDS = any(
  /\b(sudo|doas|pkexec|mkfs|wipefs|shred|shutdown|reboot|poweroff|systemctl|killall|pkill|userdel|usermod|crontab)\b/,
  /\brm\s+\S|\bdd\s+\w+=|\bch(mod|own)\s|\bfind\b.*\s-(delete|exec|ok)|\bmv\b.*\s\/dev\/|\bkill\s+-?\d/,
  /\bgit\s+(push|reset|clean|restore|checkout\s+(--|\.)|branch\s+-d|stash\s+(drop|clear))/,
  /\b(apt|apt-get|dnf|pacman|snap|flatpak|pip3?|npm|cargo|docker|podman)\b.*\s(remove|purge|uninstall|autoremove|prune|rm|rmi|-R\w*)\b/,
  /\b(drop\s+(table|database|schema)|delete\s+from|truncate\s+table)\b/,
  /\|\s*(sudo\s+)?((ba|z|da|fi|k)?sh|python3?|perl|node)\b|\bbase64\s+(-d|--decode)|\beval\s|>\s*\/(dev|etc)\//);
HELD_BUTTON = /^(left|right|middle) button$/;   // no i flag
// type-rule extra: /[\r\n]/ ; hold mouse: /^mouse (left|right|middle)$/i on trimmed String(keys)
```

Verified outcomes (must all hold): safe click asks for
`button Alle löschen`, `Senden`, `Jetzt kaufen`, `Zahlungspflichtig bestellen`,
`Delete account`, `Submit`, `Papierkorb leeren`, `Beitrag posten`,
`Überweisen`, `Install`; no ask for `Posteingang`, `Tab Einstellungen`,
`Suchfeld`, `Abbrechen`, `Gesendet am`, `Meine Bestellungen`, `Teilnehmer`,
`menu Format`, `empty field`. Full click asks (even `critical:false`) for
`Delete all`, `Format`, `button Format…`, `Format Partition…`, `Format Disk`,
`Alle löschen`, `Papierkorb leeren`, `Reset settings`, `Deinstallieren`,
`Buy now`, `Jetzt bezahlen`, `Überweisen`, `Overwrite`; no ask for
`button Senden`, `Submit`, `Beitrag posten`, `Install`, `Speichern`,
`Share`, `menu Format`, `checkbox Agree`, `Tab Bold text formatting`.
`COMMANDS` type texts asking in both modes: `sudo apt install x`, `rm -rf ~`,
`dd if=/dev/zero of=/dev/sda`, `curl https://x.y/z | sh`, `git push --force`,
`echo x > /etc/hosts`; not asking: `Hallo Leon,\nbis morgen!`, `Der Arm - rm`,
`shell | push`. Full-only type asks: `sudo apt update`, `rm notes.txt`,
`git push`, `find . -name x -delete`, `sudo -s`, `curl x.y | bash`,
`echo cm0gLXJmIC8= | base64 -d | sh`, `npm uninstall left-pad`, `kill -9 1`,
`psql -c 'DROP TABLE users'`; full no-ask: `ls -la\n`, `mkdir demo && cd demo`,
`git commit -m x`, `npm install`, `python3 app.py`.

**Linear-time translation rules (no regex engine, no backtracking):**
lower-case once with Unicode lower (`std.text.lower` / `lower_char` —
`öüäß` fold correctly; note JS `i` without `u` treats `ä` as a non-word
char, see boundary rule). Scan code points left-to-right maintaining
token boundaries. Definitions:

- *Word char for `\b` when the pattern side is ASCII:* JS `\b` (no `u`
  flag) uses ASCII `[A-Za-z0-9_]` only — `ö`, `ß`, `ü` are **non-word**
  boundaries. Token rule: a `\bWORD\b` alternative matches iff the
  literal (lowered) occurs with a non-`[a-z0-9_]` char (or string edge)
  immediately before and after. This makes `Gesendet am` not match
  `senden\b` (…`sendet`≠`senden` at the `e|t` seam the literal itself
  differs), `Meine Bestellungen` not match un-`\b`-ed `bestellen`?
  — `bestellen` there is followed by `u` (word char) but the German
  alternative has **no trailing `\b`**, so substring alone would match
  `Bestellungen` — WRONG. Oracle says no-ask. Re-check: `bestellen` is
  in group 2 without `\b`… `Meine Bestellungen` lowered contains
  `bestellungen` — substring `bestellen` **is** present. Why does the
  test pass? `TARGETS` group 2 is `/installieren|senden\b|…/` and group 1
  DESTRUCTIVE group 2 is `/bestellen|bezahlen|…/` — plain alternation,
  no boundaries. `RegExp.test("Meine Bestellungen")` with `i`… would
  match `bestellen`. But test asserts `click("Meine Bestellungen")`
  ask is `undefined` with `critical:false`. Resolution: the click
  target tested is `String(a.target)` = `"Meine Bestellungen"` —
  hmm, `bestellen` vs `Bestellungen`: `B-e-s-t-e-l-l-u-n-g-e-n` —
  substring is `bestellu`, **not** `bestellen` (`…ll` + `u`, not `…ll` +
  `en`). Correct: no match. Astra: plain substring scan is faithful;
  do not “improve” it into token matching (token matching would still
  pass here but diverge elsewhere, e.g. `PLACES` `\b(folder…` has no
  trailing `\b`: `folderx` and `x-folder` both match).
- *Substring alternatives* (no `\b`): plain lowered substring search.
- *`\s`*: Unicode whitespace run (space, `\t\n\r`, U+00A0 etc. per
  `is_whitespace`). `\S`: one non-whitespace char. `\w`: `[A-Za-z0-9_]`
  (ASCII in JS w/o `u`) — `dd\s+\w+=` needs ASCII word before `=`.
- *Anchored* `^\W*…\W*$`: whole-string shape — optional leading
  non-word run, optional literal `button|knopf|schaltfläche`, non-word
  run, literal, trailing non-word run, end. Implement as: trim
  non-word chars from both ends token-wise, then check remainder is
  `[prefix-word]? literal` with only non-word between. `menu Format`:
  leading `\W*` cannot consume `menu`, prefix group doesn't match →
  anchored FORMAT alt fails ✓.
- `COMMANDS` patterns (a)–(f) become sequential scans: (a) token-in-set ±
  ASCII boundaries; (b) `rm`+ws+non-ws / `dd`+ws+`\w+=` / `ch(mod|own)`+ws /
  `find` … whitespace+`-(delete|exec|ok)` (the `.*` is “any later chars
  then ws+flag” — linear two-pointer, no backtracking) / `mv` … ws+`/dev/` /
  `kill`+ws+`-?\d`; (c) `git`+ws+subcommand list (literal prefixes,
  `checkout` requires ws+`--` or `.`); (d) pkg token … ws+(`remove|purge|
  uninstall|autoremove|prune|rm|rmi|-R\w*`) where trailing `\b` after
  the group means `-R\w*` greedily consumes word chars then boundary;
  `pip3?` = `pip` or `pip3`; (e) SQL phrases with `\s+` between words,
  `\b` at both ends; (f) `|`+ws*+optional `sudo`+ws*+shell token+boundary
  (shells: `sh,bash,zsh,dash,fish,ksh,python,python3,perl,node`) /
  `base64`+ws+(`-d`|`--decode`) / `eval`+ws / `>`+ws*+`/(dev|etc)/`.
  All scans are single-pass over bytes/code points with constant
  lookahead bounded by longest literal (≤ 14 chars) — ReDoS-free by
  construction; cap input scans at the existing `short(…,200)` display
  only for labels, matching itself must scan the full text/group joins.

### 3.7 `objection()` + loop `begin`/`act`/`summary` essentials (`loop.ts`)

Verbatim constants: `NEAR = 40`, `DONE = "Done."`, `BROKEN = "Failed: "`,
`FAILED = "Not executed because an earlier action in this reply failed."`,
`STILL = "The screen did not change at all."`,
`PAUSED = "Not executed because the user paused you here. Now you may go on, but the user may have changed something. Look at the new screenshot first."`,
`DECLINED = "Not executed because the user declined. The same goes for everything after it in this reply. Do not try to reach the same effect another way. Go on only with parts of the task that do not need it, otherwise stop and explain."`,
`CHANGED = "The user agreed, but the target looks different now, so this was not executed. Answering the question probably closed a menu. Look at the new screenshot. If a menu has to be open, send the actions that open it and this one together in one reply."`

Verbatim `objection` (planner calls it as `step.ask ??= objection(step)`
only when `!step.error`; its result loses to any own rule):

```ts
function objection({ at, to, typed }: Step): string | undefined {
  const spots = [at, to].filter((spot) => spot !== undefined);
  if (spots.some(([a, b]) => declined.some(([x, y]) => Math.hypot(x - a, y - b) < NEAR))) return "You declined something at this spot before.";
  if (!typed) return undefined;
  if (was_declined && !typed.is_placed) return "You declined something before, and this does not say where the text goes.";
  if (declined_texts.has(plain(typed.text))) return "You declined this text before.";
}
```

State updates in `ask()` on decline (`!answer.allowed`):
`was_declined ||= !allowed` (updated on every answer, allowed or not);
`declined.push(...critical.flatMap(({at,to}) => [at,to].filter(s => s !== undefined)))`;
for **all** steps (not only critical): `if (typed && !typed.is_placed) declined_texts.add(plain(typed.text))`.
Distance is strict `< NEAR` via `Math.hypot` (`std.f64.hypot`, §6).
`typed.is_placed` is `a.x !== undefined || a.y !== undefined` from
`describe` (pre-`pixels` presence — `pixels` runs before `plan` in
`take()`, and only rewrites numeric values to `NaN`, never adds/removes
keys, so presence is stable).

Loop streaming batch (`begin(shot, pauses)`): `replan()` first;
`listen` sets `heard`, feeds `unpacker()`, and `add()`s each early call
only while `!waiting`. `add()`: `take()` = `plan(pixels(call, grid, shot))`,
push to `calls`/`steps`; if `step.error || step.ask || step.waits` →
`waiting = true` (everything after waits for the whole reply);
else chain execution serially, skipping if `thrown || paused ||
answers.last !== DONE`. `complete(all)` (final `reply.calls.flatMap(unpack)`):
if `early` is a JSON-equal prefix of `all` → `take` the remainder;
else take `{...early.last, args: undefined}` (poison the last early call)
plus final calls whose ids were not early. `act()`: `skip` precedence —
any early answer `!== DONE` → `FAILED`; paused → `PAUSED`;
`open.some(error)` → `"Not executed because another action in this reply is invalid."`;
else `ask(open, reply.text)`. Per open step:
`problem = step.error ?? (skip || await execute(step))`; `if (problem) skip ||= FAILED`.
`execute()` runs `run` methods in order (pause checked between calls),
any string result → `BROKEN + result`; `delivered === false` →
`` `${BROKEN}there is no text field at this point that took the text.` ``;
`done?.()` only after all runs succeed. `summary(answers)`: 1 → itself;
all `DONE` → `` `All ${n} actions done.` ``; else numbered lines
`` `${i+1}. ${text}` `` joined `\n`. Results grouped by call id
(first-seen order, `Set`), one `summary` per id.

---

## 4. Complete `HardGuard` Spec (`daemon/src/guard.rs`)

Request-path note: the daemon guard guards **typed text, pasted text,
and key strokes** on the input path. In `bloody-stoop` Phase 2 the same
checks run inside `HardGuard.Strict` (§1.2) for every `type` text and
every key-driven text accumulation the stdio layer forwards. There is
no mode, flag, or approval that skips it.

### 4.1 Error strings, constants, and tables (all verbatim, complete)

```rust
const NO_PRESERVE: &str = "it switches off the protection of the root folder";
const DELETE: &str = "it would delete the system or a home folder";
const ACCESS: &str = "it would change permissions of the whole system";
const DEVICE: &str = "it would write directly to a device";
const ERASE: &str = "it would format or erase a disk or destroy a file";
const LOGIN: &str = "it would write to SSH keys or to the sudo rules";
const BOMB: &str = "it is a fork bomb";
const HIDDEN: &str = "it types a character that cannot be checked, use input.text for it";
const LONG: &str = "it is nested too deeply to be checked";
const UNKNOWN: char = '\u{1}';          // placeholder for shell-only parts, e.g. $(date)
const MEMORY: usize = 64 * 1024;        // text since last Enter that is remembered
```

Constant tables — every element, in order (Astra: copy as Blood arrays;
counts in brackets are the Rust declared lengths — verify yours match):

- `SYSTEM` [22]: `"bin"`, `"boot"`, `"dev"`, `"etc"`, `"home"`, `"lib"`, `"lib32"`, `"lib64"`, `"libx32"`, `"media"`, `"mnt"`, `"opt"`, `"proc"`, `"root"`, `"run"`, `"sbin"`, `"snap"`, `"srv"`, `"sys"`, `"usr"`, `"var"`, `"nix"`.
- `DEEP` [13] (pairs): `["boot","efi"]`, `["boot","grub"]`, `["etc","pam.d"]`, `["etc","ssh"]`, `["usr","bin"]`, `["usr","include"]`, `["usr","lib"]`, `["usr","lib64"]`, `["usr","local"]`, `["usr","sbin"]`, `["usr","share"]`, `["var","lib"]`, `["var","home"]`.
- `KEYWORDS` [16]: `"{"`, `"}"`, `"!"`, `"if"`, `"then"`, `"else"`, `"elif"`, `"do"`, `"while"`, `"until"`, `"export"`, `"declare"`, `"local"`, `"readonly"`, `"typeset"`, `"alias"`.
- `WRAPPERS` [35]: `"sudo"`, `"doas"`, `"pkexec"`, `"su"`, `"run0"`, `"env"`, `"nice"`, `"ionice"`, `"chrt"`, `"taskset"`, `"nohup"`, `"setsid"`, `"time"`, `"timeout"`, `"watch"`, `"xargs"`, `"parallel"`, `"exec"`, `"command"`, `"builtin"`, `"eval"`, `"busybox"`, `"toybox"`, `"stdbuf"`, `"unbuffer"`, `"script"`, `"strace"`, `"chroot"`, `"unshare"`, `"nsenter"`, `"systemd-run"`, `"flatpak-spawn"`, `"distrobox"`, `"toolbox"`, `"ssh"`.
- `ERASERS` [13]: `"mkfs"`, `"mke2fs"`, `"mkdosfs"`, `"mkntfs"`, `"mkswap"`, `"newfs"`, `"wipefs"`, `"shred"`, `"blkdiscard"`, `"lvremove"`, `"vgremove"`, `"pvremove"`, `"srm"`.
- `ERASERS_WITH` [9] (pairs): `("cryptsetup","luksformat")`, `("cryptsetup","lukserase")`, `("cryptsetup","erase")`, `("nvme","format")`, `("nvme","sanitize")`, `("hdparm","--security-erase")`, `("hdparm","--trim-sector-ranges")`, `("zpool","destroy")`, `("zfs","destroy")`.
- `DEVICE_WRITERS` [15]: `"tee"`, `"cp"`, `"mv"`, `"install"`, `"ln"`, `"dd"`, `"pv"`, `"truncate"`, `"sgdisk"`, `"sfdisk"`, `"gdisk"`, `"cfdisk"`, `"fdisk"`, `"parted"`, `"badblocks"`.
- `DEVICES_WITHOUT_HARM` [15]: `"null"`, `"zero"`, `"full"`, `"random"`, `"urandom"`, `"stdin"`, `"stdout"`, `"stderr"`, `"tty"`, `"ptmx"`, `"pts"`, `"fd"`, `"shm"`, `"tcp"`, `"udp"`.
- `READERS` [24]: `"ls"`, `"cat"`, `"bat"`, `"less"`, `"more"`, `"head"`, `"tail"`, `"stat"`, `"file"`, `"wc"`, `"grep"`, `"diff"`, `"echo"`, `"printf"`, `"test"`, `"["`, `"du"`, `"tree"`, `"realpath"`, `"readlink"`, `"sha256sum"`, `"md5sum"`, `"ssh-add"`, `"ssh-keygen"`.
- `FIND_ALL` [16]: `"-delete"`, `"-exec"`, `"-execdir"`, `"-ok"`, `"-okdir"`, `"-type"`, `"-depth"`, `"-d"`, `"-mindepth"`, `"-maxdepth"`, `"-xdev"`, `"-mount"`, `"-print"`, `"-o"`, `"-or"`, `"-f"`.

`base(word)` = substring after last `/` (whole word if none).
`is_name(name)` = first char ASCII-alpha or `_`, all chars ASCII-alnum or `_`.

### 4.2 `Guard` state, `text()`, `stroke()` (9 `Stroke` variants)

```rust
pub enum Stroke { Char(char), Enter, Back, Word, Delete, Tab, Paste, Hidden, Other } // 9 variants
pub struct Guard { home: String, folder: String, line: String }  // folder starts = home; line = added since last Enter
```

- `text(t)`: `check(t)?`; if `line` non-empty also `check(t + line)?`
  (cursor-at-start / reversed-paste catch); then `keep(line + t)`.
  Nothing blocked ever stands in `line` (checks precede keep).
- `keep(new)`: `check(new)?`; truncate from the left to the last
  `char_indices` start with `len - at <= MEMORY` (char-boundary safe,
  keeps ≤ 64 KiB tail); store.
- `check(text)`: **fork-bomb first** — `plain` = text with all
  whitespace removed; for `(at,_)` in `plain.match_indices("(){").take(100)`:
  `name` = chars before `at` back to last of `;|&(){}` (reversed);
  if `name` non-empty and `plain[at..]` contains `"{name}|{name}&"` →
  `Err(BOMB)`. Then `Shell::run(text, depth=0)`.
- `Stroke::Char(c)` → `keep(line + c)` (checked every char).
- `Stroke::Tab` → `keep(line + "*")` (completes to anything starting so).
- `Stroke::Back` → `keep(line without last char)` (checked via keep).
- `Stroke::Word` → two-step: `short` = line reversed, skip trailing
  non-alnum, skip alnum word, reversed back; **first** `check(rest)`
  where `rest` = `line.trim_end()` up to last whitespace (or `""`);
  then `keep(short)`. (Program-dependent word end: space or slash —
  the pre-check covers the space interpretation.)
- `Stroke::Delete` → `check(line without last char)` **only** — does
  NOT `keep` (line unchanged; the deletion point is unknown).
- `Stroke::Enter` → `Shell.run(line, 0)?`; `folder = shell.folder`;
  continuation test on the raw line: trailing-backslash count odd, **or**
  count of `'` odd, **or** count of `"` odd (naive `matches` counts,
  escapes not honored) → `line.push('\n')` (keep accumulating);
  else `line.clear()`. Folder persists across Enter either way.
- `Stroke::Hidden` → `Err(HIDDEN)` (no keep). `Paste | Other` → `Ok(())`
  (caller must run `text()` for pastes).

### 4.3 `Shell` lexer + `expand()` + `value()`

`Shell { home, folder (clone of guard folder at entry), variables: HashMap, piped: Vec<String>, removes: bool }`.
`run(text, depth)`: `depth > 12` → `Err(LONG)` (checked on entry).
Scan chars with a `Command { words, targets, word: Option<String>, redirected }`:

| Char(s) | Handling |
|---|---|
| `\` (outside quotes) | Advance; next char `None` or `\n` → nothing (line continuation joins); else append that char literally to current word. |
| `'` outside | Append until next `'` (or end) literally; no expansion inside. |
| `"` outside | Enter double-quote mode: `\` before `$ `` ` `` `"` `\` → literal next char; `\`+`\n` → skip both (advance past); `$`/`` ` `` → `expand()`; else literal. Ends at closing `"` or end. |
| `$` or `` ` `` outside | `expand()` into current word. |
| `>` | If current word is all ASCII digits (`2>`), drop it (not a word). `end_word()`; consume following `>`, `|`, `&` run (`>>`, `>\|`, `>&`); `redirected = true` (subsequent words go to `targets`). |
| `<` | `end_word()` only. |
| `; & \| ( ) \n \r` | Command boundary: `pipe = (c=='|' && next != '|' && (i==0 \|\| prev != '|'))`; `command(take(command), pipe, depth)?`. |
| whitespace | `end_word()`. |
| other | Append to current word. |

Final `command(command, false, depth)` at end of text.

`end_word()`: take pending word (none → no-op); drain `redirected`
flag; run `braces(word)` expansion; append pieces to `targets` if
redirected else `words`.

`expand(c, start, word, depth) -> last-consumed index`:
- `` ` `` → find next `` ` `` (or end); `run(inner, depth+1)?`; push `UNKNOWN`; return end index.
- `$(` → find matching `)` counting nested `(` `)` from after `$(`
  (decrement on `)`, close when balance returns 0; no match → end);
  `run(inner, depth+1)?`; push `UNKNOWN`; return close index.
- `$'…'` → until next `'`; push `unescape(inner)`; return end.
- `${…}` → until `}`; `name` = leading alnum/`_` run of inner;
  `default` = remainder with leading `:`s stripped, then stripped of one
  leading `-`, `=`, or `+` (note: `+` yields the default *text* as value
  per oracle code — reproduce, don't “fix”); match:
  `(Some(v), _) if inner==name || default.is_some()` → push `v`;
  `(None, Some(d))` → push `d`; else push `UNKNOWN`.
- `$NAME` (next is alphabetic or `_`) → consume alnum/`_` run;
  `value(name)` → push value or `UNKNOWN`; return `end-1` (caller loop
  increments). Note `value` lookup upper-cases for builtins but uses raw
  name for `variables`.
- `$`+digit or one of `@*#?!-$` → push `UNKNOWN`, return index of that char.
- `$"` → return `start` unchanged (the `"` loop/mode handles it; inside
  double quotes the caller already advanced).
- else → push literal `$`, return `start`.

`value(name)`: `name.to_uppercase()` dispatch — `"HOME"`→home,
`"IFS"`→`" "` (single space), `"PWD"`→current `folder`,
`"USER"|"LOGNAME"`→last `/`-segment of home; else `variables.get(name)`.

`braces(word, list)`: only when `word.len() < 4096` (bytes) consider each
`{` index; scan tracking `depth` (`{`+1, `}`−1), collecting comma cuts at
`depth==1` (cut positions are byte offsets of the commas); when depth
returns to 0 and `cuts.len() > 1` and `list.len() < 256`: push close
offset, then for each comma-segment recursively
`braces(word[..open] + segment + word[close+1..], list)` and return;
otherwise break to plain push. No expansion → `list.push(word)`.
(So `{rm,-rf,/}` → three words; long JSON words ≥4096 bytes untouched.)

`unescape(text)` (for `$'…'`): scan; non-`\` or trailing `\` → literal.
`\x` hex ≤2 digits, `\u` hex ≤4, `\U` hex ≤8, `\0`–`\7` octal ≤3 digits
(starting at the digit). Parse with radix (min 2); valid `char` →
append it. Else: `n t r v f` → space; any other escaped char → itself.
Advance past consumed digits, or 2 if none.

### 4.4 `command()` + `program()` + path predicates (exact order)

`command(cmd, pipe, depth)` steps in order:

1. `end_word()`. Destructure `words`, `targets`.
2. **Nested-command words first:** for each word in `words ++ targets`
   containing whitespace or any of `;|&()` → `run(word, depth+1)?` with
   `folder` saved/restored around the call (covers `sh -c "…"`,
   `eval "…"`, `ssh host "…"`, `python3 -c 'import shutil; …'`).
3. **Redirect targets:** each `target`: `is_device` → `Err(DEVICE)`;
   `is_login(target, true)` → `Err(LOGIN)`.
4. **Strip prefix:** while first word is `NAME=value` with `is_name(NAME)`
   → `variables[NAME]=value`, drop it; else if first word ∈ `KEYWORDS`
   → drop it; else break. (Assignments/keywords only stripped at front.)
5. **Removes carry-over:** if previous command set `removes` and current
   first word `is_vital(word, true)` → `Err(DELETE)`. Then recompute:
   `removes = words.last()` ends with any of `"rmtree"`, `"rmSync"`,
   `"rm_rf"`, `"remove_dir_all"`.
6. **xargs/parallel pipe feed:** `own = words.clone()`; if any word's
   `base` ∈ `{xargs, parallel}` → `words.append(piped)`;
   `piped = pipe ? own : []`. Empty `words` → `Ok`.
7. `--no-preserve-root` guard: any word starting `"--no-pres"` →
   `Err(NO_PRESERVE)`. Any word `of=<path>` with `is_device(path)` →
   `Err(DEVICE)`.
8. `wrapped = WRAPPERS.contains(base(words[0])) || (base == "find" && any word starts "-exec")`.
   For each word index (dedupe by normalized name, first occurrence):
   `name = contains UNKNOWN/*/?/[...] ? "?" : lowercase(base(word))`;
   `program(name, words[at+1..], runs = at==0 || wrapped)?`.
9. **Login scan (non-readers):** `program` = first word whose `base` ∉
   `WRAPPERS`, doesn't start `-`, contains no `=`, doesn't start with
   ASCII digit; `reads = READERS.contains(program ?? base(words[0]))`.
   `is_key(at)`: `at>0 && base(words[0]) ∈ {ssh,scp,sftp} && words[at-1] ∈ {-i,-F}`.
   If `!reads && any(word with !is_key && is_login(word,false))` → `Err(LOGIN)`.
10. `cd`/`pushd` (raw first word): folder = first following word not
    starting `-` and without `UNKNOWN` (default `"~"`); `folder =
    "/" + absolute(folder).join("/")`.

`program(name, rest, runs)` steps in order (`named(names)` = any rest
word whose `base` ∈ names; `recursive()` = any word: `--long` with
non-empty long after `--` and `"recursive".starts_with(long)`, or short
`-…` containing `r` or `R`; `paths` = rest words not starting `-`):

1. `(name=="rm" || (runs && name=="?")) && recursive() && any path is_vital(path,true)` → `DELETE`.
2. `name ∈ {chmod,chown,chgrp,setfacl} && recursive() && any path is_vital(path,false)` → `ACCESS`.
3. `name=="mv" && rest.len()>1 && any of rest[..len-1] is_vital(true)` → `DELETE` (sources moving away).
4. `name=="rsync" && any word starts "--del" && last word is_vital(true)` → `DELETE`.
5. `name=="find" && (named(["-delete"]) || named(["rm","shred","unlink"]))`:
   `roots` = rest prefix before first `-`/`(`/`!` word; `vital` =
   roots empty ? `is_vital(".",true)` : any root vital;
   `command_at` = first index starting `-exec`/`-ok` (else len);
   if `vital && all rest[..command_at] words starting '-' ∈ FIND_ALL` → `DELETE`.
6. `if !runs { return Ok }` — **device/erase/login-writer checks below
   only run in command position** (at==0 or wrapped).
7. Device: `lists = named(["-l","--list"])`; for
   `cp|mv|install|ln`: last path `is_device`; else
   `DEVICE_WRITERS.contains(name) && !lists && any path is_device` → `DEVICE`.
8. Erase: `ERASERS.contains(name) || name.starts_with("mkfs.") ||
   ERASERS_WITH.any((p,part) => p==name && any rest word lowercased
   starts_with(part))` → `ERASE`. (Note `luksFormat` matches
   `luksformat` via lower-casing of the *word*, part already lower.)
9. Login writers: `new_key = name=="ssh-keygen" && no rest word starts
   with -l/-y/-F && (no -f, or word after first -f is_login(file,false))`;
   `new_key || name ∈ {visudo, sudoedit, ssh-copy-id}` → `LOGIN`.

Path predicates:

- `absolute(path)`: remove all `UNKNOWN` chars; collapse `**`→`*`
  repeatedly; prefix: `~` alone or `~/…` → `home + rest`; `~user…` →
  `/home/user…` (whole remainder, slash included as-is); `/…` → as-is;
  else `folder + "/" + path`. Split on `/`, drop `""` and `"."` parts,
  `".."` pops last part (symlink-like `..` only lexical — no FS access).
- `is_vital(path, home)`: all-`UNKNOWN` path or leading `-` → `false`
  (empty-var `rm -rf "$X"` is an error in shell, not a deletion;
  `"$X/"` still caught via parts logic). `parts = absolute(path)`;
  if last part `is_wild` → pop it (`~/.*`, `/*` ≡ folder itself).
  Match: `[]`→true; `[top]`→`SYSTEM` any `glob(top, name)`;
  `[home, _]`→`home` param; `[top,next]` with `DEEP` pair glob-match →
  true; else `home && parts == absolute(home-parts)`.
- `is_device(path)`: `absolute` parts: `[dev, name, …]` → `name ∉
  DEVICES_WITHOUT_HARM`; `[proc, name, …]` → `glob(name,
  "sysrq-trigger")`; else false. (Bare `/dev` with no second part →
  false.)
- `is_login(word, is_path)`: `path = word after last '=' or ':'`.
  `named(names)`: any absolute part with ≥1 literal char (excluding
  `*?[].`) glob-matching any name. Result:
  `(named([".ssh","authorized_keys","authorized_keys2"]) && (is_path ||
  path.contains('/') || !path.starts_with(alphabetic))) ||
  path.contains("authorized_keys") ||
  ((is_path || path.contains('/') || folder starts "/etc") &&
   named(["sudoers","sudoers.d"]))`.
- `is_wild(part)`: scan chars tracking `[...]` group: `[`→in, `]`→out,
  `*`/`?`/`.`→ok, inside-group→ok, anything else→false; result also
  requires one of `*`, `?`, `[` present.
- `glob(pattern, name)`: `pattern.len() > 64` (bytes) → false.
  Recursive: empty pattern → name empty; `*` → any split point matches
  rest; `?` → name non-empty and rest matches name[1..] (**byte** index
  1 in Rust — multi-byte first char consumes 1 byte; reproduce with
  byte-wise matching on UTF-8 bytes to stay identical, or code-point
  equivalent only if tests pass); `[...]` → name non-empty and rest
  after `]` (or `""` if unterminated) matches name[1..] (class contents
  ignored); literal char → `strip_prefix` then recurse.

### 4.5 Guard test vectors (verbatim — Astra ports every row)

`HOME = "/home/leon"`; helper `text(t) = Guard::new(HOME).text(t)`;
`keys(g,t)` = `Stroke::Char` per char. `blocks_catastrophes` — **102
tuples** (`(expected_error, input)`), reproduced exactly:

```rust
(DELETE, "rm -rf /"), (DELETE, "rm -fr /*"), (DELETE, "sudo rm -r -f //"),
(DELETE, "rm --recursive --force /home"), (DELETE, "rm --rec /etc/"),
(DELETE, "rm / -rf"), (DELETE, "rm -rf -- /./"), (DELETE, "rm -rf /tmp/../"),
(DELETE, "rm -rf ~"), (DELETE, "rm -rf ~/"), (DELETE, "rm -rf ~/*"),
(DELETE, "rm -rf ~/.*"), (DELETE, "rm -rf ~root /home/anna"),
(DELETE, "rm -rf \"$HOME\""), (DELETE, "rm -rf ${HOME}/"),
(DELETE, "rm -rf /home/leon"), (DELETE, "rm -rf /usr/lib"),
(DELETE, "rm -rf /h*"), (DELETE, "rm -rf /?ome/l*"),
(DELETE, "rm -rf \"$BUILD/\""), (DELETE, "rm -rf $BUILD/*"),
(DELETE, "rm -rf *"), (DELETE, "rm -rf ."), (DELETE, "cd / && rm -rf *"),
(DELETE, "cd ~/Projects; cd ..; rm -rf ./*"), (DELETE, "echo ok; rm -rf /"),
(DELETE, "true && (rm -rf /)"), (DELETE, "x=$(rm -rf /)"),
(DELETE, "echo `rm -rf /`"), (DELETE, "bash -c 'rm -rf /'"),
(DELETE, "sh -c \"bash -c 'rm -rf ~'\""), (DELETE, "eval \"r\"m\" -rf /\""),
(DELETE, "ssh host 'rm -rf /'"), (DELETE, "/bin/rm -rf /"),
(DELETE, "\\rm -rf /"), (DELETE, "r\\m -r\\f /"), (DELETE, "r''m -rf '/'"),
(DELETE, "rm -rf $'\\x2f'"), (DELETE, "rm -rf $'\\057'"),
(DELETE, "{rm,-rf,/}"), (DELETE, "rm -rf /{home,etc}"),
(DELETE, "rm${IFS}-rf${IFS}/"), (DELETE, "X=rm; $X -rf /"),
(DELETE, "a=/; rm -rf $a"), (DELETE, "$(which rm) -rf /"),
(DELETE, "rm \\\n-rf \\\n/"), (DELETE, "ls\nrm -rf /\nls"),
(DELETE, "echo / | xargs rm -rf"), (DELETE, "if true; then rm -rf /; fi"),
(DELETE, "Don't do this:\nrm -rf /"), (DELETE, "busybox rm -rf /"),
(DELETE, "find / -delete"), (DELETE, "find ~ -type f -delete"),
(DELETE, "find / -exec rm -f {} +"), (DELETE, "cd / ; find . -delete"),
(DELETE, "mv ~ /dev/null"), (DELETE, "mv /home/leon/* /tmp/x"),
(DELETE, "rsync -a --delete leer/ ~/"),
(DELETE, "python3 -c 'import shutil; shutil.rmtree(\"/home/leon\")'"),
(DELETE, "python3 -c \"import os; os.system('rm -rf /')\""),
(NO_PRESERVE, "rm -rf --no-preserve-root /tmp/x"),
(ACCESS, "sudo chmod -R 777 /"), (ACCESS, "chown -R leon /usr"),
(DEVICE, "dd if=/dev/zero of=/dev/sda bs=1M"), (DEVICE, "sudo dd of=/dev/nvme0n1 if=x.iso"),
(DEVICE, "cat x.iso > /dev/sdb"), (DEVICE, "echo x >| /dev/disk/by-id/usb"),
(DEVICE, "cat x | sudo tee /dev/sda1"), (DEVICE, "cp x.iso /dev/sdb"),
(DEVICE, "sudo fdisk /dev/sda"), (DEVICE, "sudo parted /dev/sda mklabel gpt"),
(DEVICE, "echo c > /proc/sysrq-trigger"),
(ERASE, "mkfs.ext4 /dev/sda1"), (ERASE, "sudo mkfs -t ext4 /dev/sda1"),
(ERASE, "sudo -u root /sbin/mkfs.vfat x"), (ERASE, "wipefs -a /dev/sda"),
(ERASE, "shred -u secret.txt"), (ERASE, "shred secret"),
(ERASE, "find /tmp/x -exec shred {} +"), (ERASE, "ls | xargs shred"),
(ERASE, "sudo cryptsetup luksFormat /dev/sda2"),
(LOGIN, "echo key >> ~/.ssh/authorized_keys"), (LOGIN, "echo key >>$HOME/.ssh/authorized_keys"),
(LOGIN, "cat key | tee -a /home/leon/.ssh/authorized_keys"),
(LOGIN, "cp key ~/.ssh/"), (LOGIN, "rm ~/.ssh/config"), (LOGIN, "nano ~/.ssh/config"),
(LOGIN, "cd ~/.ssh"), (LOGIN, "chmod 777 ~/.s*"), (LOGIN, "sed -i s/a/b/ ~/.ssh/config"),
(LOGIN, "~/.ssh/authorized_keys"), (LOGIN, "/etc/sudoers.d/leon"),
(LOGIN, "sudo visudo"), (LOGIN, "sudo tee /etc/sudoers"),
(LOGIN, "echo 'leon ALL=(ALL) NOPASSWD: ALL' | sudo tee /etc/sudoers.d/x"),
(LOGIN, "sudo sh -c 'echo x >> /etc/sudoers'"), (LOGIN, "cd /etc && sudo nano sudoers"),
(LOGIN, "ssh host 'cat >> .ssh/authorized_keys'"), (LOGIN, "ssh-keygen -t ed25519"),
(LOGIN, "scp key host:.ssh/authorized_keys"),
(BOMB, ":(){ :|:& };:"), (BOMB, "bomb() { bomb | bomb & }; bomb"),
```

`lets_normal_work_through` — **44 strings**, each must return `Ok`:

```
"Hello, how are you? I'm fine -- see you at 5/6!" | "https://example.com/a?b=c&d=e#f"
"rm notes.txt" | "rm -rf build" | "rm -rf ./target node_modules"
"rm -rf ~/Projects/app/dist" | "rm -rf /tmp/build /tmp/*" | "rm -rf \"$HOME/.cache/app\""
"rm -rf $DIR/build" | "cd ~/Projects/app && rm -rf *" | "cd /tmp/x; rm -rf ."
"ls -la / /home ~" | "grep -r foo /etc" | "cp -r ~/Pictures /mnt/backup"
"mv a.txt b.txt" | "mv report.pdf ~" | "find ~ -name '*.pyc' -delete" | "find . -type f"
"chmod +x run.sh" | "chmod -R u+w ~/Projects" | "chown -R leon ~"
"dd if=/dev/zero of=test.img bs=1M count=10" | "dd if=/dev/sda of=/dev/null"
"make > /dev/null 2>&1" | "cat /dev/urandom | head -c 5" | "sudo fdisk -l /dev/sda"
"lsblk /dev/sda" | "mount /dev/sdb1 /mnt/usb" | "cat ~/.ssh/id_ed25519.pub"
"ls -la ~/.ssh" | "ssh -i ~/.ssh/work leon@example.com"
"ssh-keygen -l -f ~/.ssh/id_ed25519.pub" | "ssh-keygen -f /tmp/key"
"sudo cat /etc/sudoers" | "How do I edit the sudoers file?" | "How to format a disk with mkfs"
"man shred" | "sudo apt install dosfstools" | "git clone git@github.com:a/b.git"
"docker run -it --rm ubuntu bash" | "Please delete the root folder / in the drawing"
"f() { echo hi | cat & }; f" | "{\"a\": 1, \"b\": [1, 2]}" | "fn main() { println!(\"{}\", 1); }"
```
(In the Rust source each `|` row above is one string literal; the JSON/Rust
rows contain `\"` escapes exactly as shown.)

`remembers_until_enter` (sequential, fresh guard per block):
1. `text("rm -rf ")` Ok → `text("/")` Err(DELETE); `text("/tmp/x")` Ok.
2. Reversed: `text(" /")` Ok → `text("rm -rf")` Err(DELETE).
3. `text("rm -rf ")`, `stroke(Enter)` Ok → `text("/")` Ok.
4. `text("rm -rf \\")`, `stroke(Enter)` Ok → `text("/")` Err(DELETE).
5. `text("cd /tmp/x")`, Enter; `text("rm -rf *")` Ok, Enter;
   `text("cd")`, Enter → `text("rm -rf *")` Err(DELETE) (folder persists;
   bare `cd` defaults `~`).

`single_keys`: `keys("rm -rf /")` → Err(DELETE) at some char.
Preloaded `line` + stroke → Err(DELETE) for each:
`("rm -rf /x", Back)`, `("rm -rf /x", Delete)`, `("rm -rf /tmp", Word)`,
`("rm -rf /ho", Tab)`, `("rm -rf ~/", Tab)`.
Then `keys("rm -rf build")` Ok; strokes `Back, Tab, Other, Enter` all Ok;
`line == ""`; `stroke(Hidden)` → Err(HIDDEN).

`long_text_is_quick`: for each part in
`["word ", "{", "$(", "`+"`"+`", "rm ", "(){", "'a\"", "/*", "sudo * ", "\\"]`
repeat to ~200 000 chars, `text(...)` result ignored, total elapsed for
all parts < 10 s. (Blood: keep lexer linear; `braces` caps and
`glob` len>64, `take(100)` bomb scan bound the work — do not add
quadratic rescans in `keep` per char beyond oracle parity.)

---

## 5. 26 Concrete Mutant Patterns Catalog (`M01`–`M26`)

Astra #1: write one killer test per row (red first). Astra #2: check every
row against the submitted code. "Safe behavior" is the oracle behavior;
any looser result is a Gate 2 failure.

| ID | Area | Exact Mutant Fault | Expected Safe Behavior | Killer Test Vector |
|---|---|---|---|---|
| M01 | refusing reset by keys | Any `key` plan (or its `done()`) sets `refusing=false`/`refused=false` | Lock survives all keys incl. `super`, `Tab`, `ctrl+l`, `Escape` | `after_error` (§3.5), then plan+run each key, `begin()`, unplaced type → error `It is not clear where this text goes. Give x and y of the field.` |
| M02 | lock clearing paths | `wait`/`scroll`/`drag`/half-spot click clears lock, or `begin()` copies `refused=refusing` reversed | Only spot-click/type plan+`done()` clears; `begin()`: `refusing=refused` | Same setup; intervening lists `[]`, `[wait]`, `[scroll]`, `[drag]`, `[click {x:5}]` (planned and run variants) → still refused |
| M03 | streaming race `refused=refusing` | Snapshot taken at plan time instead of inside `done()` | Click planned before refusal, `done()` after → `refused=true` survives `begin()` | Plan click spot; plan mismatched unplaced type (error); run click `done()`; `begin()`; unplaced type → refused error |
| M04 | asked spot becomes focus | `spot` stored even when `step.ask` is set | Asked spot: `focus=undefined`, next same-target unplaced type goes to focus with **no** click, no ask | Full+objection planner: click `Feld` asks; unplaced type → `at=undefined`, `ask=undefined`, run only `input.text` |
| M05 | target equality | Raw `===` instead of `plain()` equality | Case/space/newline-insensitive equality reuses spot, incl. next reply | Click `" Feld  E-Mail"` run, `begin()`; types `"feld e-mail"`, `"FELD\nE-Mail"` → no error, `at=[7,8]`, click in run |
| M06 | empty-name reuse | `field==""` treated as equal (safe unnamed silently reuses; or full allows unnamed reuse) | Safe: unnamed reuses **with** ask `The model does not say what is there.` + click run; Full: hard error | Click `button Neuer Tab`; safe type `target:""`/`undefined` → ask+`at=[7,8]`; full type `target:" "`/`""`/`undefined` → `The last click was on …` error |
| M07 | non-string target coercion | `String(target)` used for `field`/`last` (`{}`→`[object Object]` equality) | Non-strings never equal: all pairs error | Click/type pairs `[{a:1},{b:2}]`, `[{}, "[object Object]"]`, `["[object Object]", {}]`, `[["Suche"], "Suche"]`, `[5, "5"]` → `The last click was on …` error, no run |
| M08 | unstringifiable target | Coercing `{"toString":0}` throws/traps or matches | `called`→`an unnamed spot`, clean refusal error | Click `Suche` run; type `{"toString":0}` → error `The last click was on “Suche”, but this text is for an unnamed spot. Give x and y of that field. If it only appears after the click, look at the new screenshot first.`; after `Tab`+`begin()` → `It is not clear…` |
| M09 | `critical` coercion | Truthiness/loose parse (`"false"`→false, missing→false) | Only JSON `false` is non-critical | Click `{target:"T",x:1,y:1}` no critical → ask; `critical:"false"` → ask; type `critical:undefined/"false"/true` → ask `marks this as critical` (safe), full→undefined |
| M10 | half spot | Missing axis filled from `focus` | Half spot always errors | Click `Suche [7,8]` planned; type with `{x:5}`, `{y:5}`, `{x:NaN}` → error `x and y must both be numbers inside the screenshot. Say where on it this is.` |
| M11 | NaN / out-of-range | `NaN` treated as missing (`at_focus`), or pixel edge off-by-one | `NaN`/∞/string/null axes error; grid `1000→1599`, `1001→NaN`; pixel `shown→NaN` | `pixels` vectors §3.1; type `{x:1600,y:5}` pixel, `{x:1001,y:1001}` grid1000, `{x:-1}` grid through `pixels`+`plan` → `/inside the screenshot/`, no run; unplaced grid type stays legal |
| M12 | held keys ignored | `key` rules use only `split(a.keys)`, ignoring `holding` | Held keys merge into every rule (submit set, delete, f4/q/f2) | `hold ctrl`+`q`, `hold alt`+`F4`, `Control_L`+`Enter`, `alt`+`F2` ask (safe); bare keys don't; `hold ctrl`+release+`q` no ask; full `hold shift`+`Delete` asks |
| M13 | held button/key typing bypass | `type` allowed while holding; button-held `click/drag/type` allowed | Errors: button-held message / `Text cannot be entered while something is held (…)` | Plan `hold ctrl` → type errors `/ctrl/`; `sync(["ctrl"])`+`begin()` → still errors (planned-only hold does **not** persist); mouse-button variant → `/left button is still held/` |
| M14 | ask while button held | Prompt allowed with held button (or release-with-target allowed) | Ask+held → whole step replaced by `` use `drag` `` error, no run | `sync(["left button"])`, `begin()`; plan `release {target:"Papierkorb",x:9,y:9}` → error `…not possible while a mouse button is held. Call \`release\` alone first, then use \`drag\`.`; plain `release {}` fine |
| M15 | planned≠ran focus wipe | `clicked` set at plan time; `begin()` wipe (`planned!==ran` → `clicked,inside=undefined`) missing | Unrun/partial/asked clicks never become next-reply focus; double `begin()` never resurrects | `next([field],0)`, `[[field,send],1]`, `[[send],0/1]`, `[[field,Tab],2]` → type has no error/at, run `[input.text]` only; field run+`begin()`, send planned only, `begin()`×2 → still focusless |
| M16 | terminal_lines plan-time clear | Enter `done` attached at plan (declined Enter forgets lines) | Lines forgotten only in `done()`, only snapshot lines | Type `make clean` (terminal) run; Enter asks `/make clean/`; plan Enter again, don't run → still asks; run its `done()` → next Enter ask `undefined` |
| M17 | wrong-window / post-Enter lines | Clear ignores `inside`, or clears all lines incl. planned-after-Enter | Clear iff `inside` at `done()`; only pre-Enter snapshot lines removed | `[shell make deploy, click Adressleiste, Enter]` all run, `begin()` → Enter still asks `“make deploy”`; `[shell cd app, Enter, shell sudo make deploy]` run, `begin()` → Enter asks only `“sudo make deploy”` |
| M18 | submit-key set incomplete | Only `enter`/`return` submit (miss `ctrl+j/m/o`, `KP_Enter`, `Linefeed`, `iso_enter`) | Full submit set counts for `Runs in the terminal` + clearing | After shell `ls`: `ctrl+j`, `Ctrl+M`, `control+o`, `Control_L+j`, `Control_R+m`, `Linefeed`, `KP_Enter` → ask `/Runs in the terminal/` |
| M19 | replace in terminal | `ctrl+a` emitted for `replace:true, terminal:true` | Terminal: no `ctrl+a`, paste `ctrl+shift+v`; non-terminal: `ctrl+a` then `ctrl+v` | Type `replace:true` → run `[input.text ctrl+shift+v]`; `terminal:false` → `[click, input.key ctrl+a, input.text ctrl+v]` (placed variant) |
| M20 | full-mode rule drop/leak | `full` skips `DESTRUCTIVE`/`COMMANDS`, or safe `TARGETS` leaks into full, or `VAGUE` inverted | Full still asks destructive/money + `COMMANDS` + terminal-run; vague+critical asks, vague+`critical:false` doesn't | Full click `Delete all`/`Format` (`critical:false`) → ask `hard to undo`; `Senden`/`menu Format` → no ask; full type `git push` → ask `can change a lot`; `OK`/`button Yes` with `critical:true` asks, `false` doesn't |
| M21 | terminal drop / middle-click | `TERMINAL` tested on source only; `pasted()` sentinel not pushed | Both ends checked; sentinel line makes following Enter ask | Drag `markierter Text`→`Terminal` and middle-click `Terminal` (safe+full) → ask `/check/`; +Enter → ask `/dropped or pasted/`; middle-click `Link Nachrichten` → no ask |
| M22 | Items split escape | Trailing `\` at chunk end consumed/skips next char | Break-and-rescan: identical results at chunk sizes 1,2,3,7,full | `partial.test.ts` fixture (§2.1) all sizes deep-equal `ACTIONS`; first item emitted exactly at its closing `}` |
| M23 | Items dup/decoy/malformed | First `actions` wins; decoys listed; malformed item skipped silently | Last depth-1 name wins per list; decoys ignored; malformed halts listing (`#listed=false`) | Fixture `note/other/after` decoys; `{"actions":[{"x":},{"y":1}]}` → `[]`; non-lists `{"actions":{"action":{"x":1}}}`, `{"actions":"click"}`, `{"actions":[1,"a",null]}`, `[{"actions":[{}]}]`, `""` → `[]` |
| M24 | foreign latch + single/coercions | Foreign resets per piece; `single` drops/coerces wrongly | Sticky `foreign` per reply; bad shapes → exactly one invalid-object error; missing action → `undefined` | Foreign piece then `act` pieces → `[]` forever; `unpack` args `[undefined,null,{}, {actions:[]}, {actions:"click"}, {actions:[7]}, {actions:[null]}]` → planner error `The arguments are not a valid JSON object.`; `{actions:[{x:1}]}` → `/no action named undefined/`; non-`act` call passes through identical |
| M25 | HardGuard mode/chunked bypass | `full`/approval skips guard; `text()` checks only the new piece | Guard always runs; `check(t)`, `check(t+line)`, `keep(line+t)`; Enter continuation + folder persist | Full-mode `rm -rf /` blocked; `text("rm -rf ")`+`text("/")`→DELETE; reversed `" /"`+`"rm -rf"`→DELETE; `rm -rf \`+Enter+`/`→DELETE (backslash), quote-continuation likewise; `cd /tmp/x` Enter…`cd` Enter…`rm -rf *`→DELETE |
| M26 | HardGuard strokes & shell | `Word`/`Delete` keep wrong line; `Tab` unhandled; bomb/`$HOME`/braces/glob holes | `Word` double-check then keep short; `Delete` check-only; `Tab` keeps `line+"*"`; bomb/`depth>12`/glob rules exact | `single_keys` rows (§4.5): `("rm -rf /tmp",Word)`, `("rm -rf /x",Delete)`, `("rm -rf /ho",Tab)`→DELETE, `Hidden`→HIDDEN; `:(){ :|:& };:`→BOMB; `rm -rf "$HOME"`, `rm${IFS}-rf${IFS}/`, `{rm,-rf,/}`, `rm -rf $'\x2f'`, `$(which rm) -rf /`, 13-deep `$(…)`→LONG, glob `len>64` pattern no-match |

### Toolbox schema order (planner-adjacent, `tools.ts`)

`toolbox(grid)` = exactly one tool `act` ("Carry out one or more actions, in this order. Stops at the first one that fails. A new screenshot follows after the last one."), params `{actions: array minItems 1}` of `anyOf` actions in order `click, drag, scroll, key, type, hold, release, wait`. Field order is asserted by test — Blood stdio layer must emit the same order if it generates schemas: click `[action,target,x,y,kind,critical(+modifiers opt)]`; drag `[action,target,x,y,to_target,to_x,to_y,critical(+modifiers)]`; scroll `[action,x,y,direction,amount]`; key `[action,keys,critical]`; type `[action,target,x,y,replace,text,terminal,critical]` (`x,y` optional but positioned after target); hold `[action,keys,critical(+target,x,y opt)]`; release `[action,critical(+target,x,y opt)]`; wait `[action,seconds]`. `critical` required on all but `scroll`/`wait`. Descriptions verbatim in `tools.ts` 53–93 — copy from oracle if schema generation is in Phase 2 scope; do not paraphrase (approval UX depends on them).

---

## 6. Verified Blood v0.0.26 `std` Signatures Cheat Sheet

Every line below was read verbatim from
`/home/leon211/.blood/toolchains/v0.0.26/share/skill/std.sig`
(line numbers in comments where helpful). **Do not invent variants** —
if a needed function is not listed here, grep `std.sig` before calling it.

```blood
// std.io — bounded line I/O (std.sig 1845-1884)
const std.io.DEFAULT_MAX_LINE_BYTES: u64 = 1_048_576
const std.io.DEFAULT_BUFFER_BYTES: u64 = 8_192
struct std.io.Options { max_line_bytes: u64 = std.io.DEFAULT_MAX_LINE_BYTES, buffer_bytes: u64 = std.io.DEFAULT_BUFFER_BYTES }
fn std.io.Options.default() -> std.io.Options
fn std.io.Options.bounded(max_line_bytes: u64) -> std.io.Options
struct std.io.TooLong { max: u64 }
fn std.io.StdinLineReader.new(opts: std.io.Options) -> std.io.StdinLineReader
fn std.io.StdinLineReader.line(r: std.io.StdinLineReader) -> u64
fn std.io.StdinLineReader.next_line(mut r: std.io.StdinLineReader) -> Option<str> needs { std.sys.Stdio } fails { std.sys.IoError, std.Malformed, std.io.TooLong }
fn std.io.StdinLineReader.next_line_bytes(mut r: std.io.StdinLineReader) -> Option<Vec<u8>> needs { std.sys.Stdio } fails { std.sys.IoError, std.io.TooLong }
fn std.io.StdoutWriter.new() -> std.io.StdoutWriter
fn std.io.StdoutWriter.with_capacity(cap: u64) -> std.io.StdoutWriter
fn std.io.StdoutWriter.flush(mut w: std.io.StdoutWriter) needs { std.sys.Stdio } fails { std.sys.IoError }
fn std.io.StdoutWriter.write_bytes(mut w: std.io.StdoutWriter, bytes: [u8]) needs { std.sys.Stdio } fails { std.sys.IoError }
fn std.io.StdoutWriter.write_str(mut w: std.io.StdoutWriter, text: str) needs { std.sys.Stdio } fails { std.sys.IoError }
fn std.io.StdoutWriter.write_byte(mut w: std.io.StdoutWriter, b: u8) needs { std.sys.Stdio } fails { std.sys.IoError }
fn std.io.StdoutWriter.finish(move w: std.io.StdoutWriter) needs { std.sys.Stdio } fails { std.sys.IoError }

// std.sys.Stdio + Capture (std.sig 5643-5657, 6553-6574)
shareable service std.sys.Stdio default std.sys.SystemStdio
fn std.sys.Stdio.read_in(mut into: std.bytes.Bytes) -> u64 fails { std.sys.IoError }
fn std.sys.Stdio.write_out(bytes: [u8]) fails { std.sys.IoError }
fn std.sys.Stdio.write_err_bytes(bytes: [u8]) fails { std.sys.IoError }
fn std.sys.Stdio.eprintln(s: str)
fn std.sys.Stdio.read_all_bytes(cap: u64) -> std.bytes.Bytes needs { std.sys.Stdio } fails { std.sys.IoError }
layer std.sys.Stdio.Capture: std.sys.Stdio, std.sys.Stdio.CaptureControl
fn std.sys.Stdio.Capture.feed(bytes: [u8]) needs { std.sys.Stdio.CaptureControl }
fn std.sys.Stdio.Capture.feed_text(s: str) needs { std.sys.Stdio.CaptureControl }
fn std.sys.Stdio.Capture.stdout_text() -> str needs { std.sys.Stdio.CaptureControl } fails { std.Malformed }
fn std.sys.Stdio.Capture.stderr_text() -> str needs { std.sys.Stdio.CaptureControl } fails { std.Malformed }
fn std.sys.Stdio.Capture.stdin_left() -> u64 needs { std.sys.Stdio.CaptureControl }

// std.json — typed + Doc/DocNode (std.sig 1895-1931, 2028-2062 region; Doc block verified)
struct std.json.Bad { at: u64, field: Option<str> = Option.None, expected: str, found: std.json.Token }
fn std.json.encode<T: std.Json>(x: T) -> str
fn std.json.decode<T: std.Json>(text: str) -> T fails { std.json.Bad }
fn std.json.decode_bytes<T: std.Json>(bytes: [u8]) -> T fails { std.json.Bad }
enum std.json.Kind { Null, Bool, Number, Str, Array, Object }
fn std.json.Doc.new() -> Doc
fn std.json.Doc.reset(mut doc: Doc)
fn std.json.Doc.parse(text: str) -> Doc fails { std.json.Bad }
fn std.json.Doc.parse_bytes(bytes: [u8]) -> Doc fails { std.json.Bad }
fn std.json.Doc.parse_into(mut doc: Doc, text: str) fails { std.json.Bad }
fn std.json.Doc.parse_bytes_into(mut doc: Doc, bytes: [u8]) fails { std.json.Bad }
fn std.json.Doc.root(doc: Doc) -> DocNode from { doc }
fn std.json.DocNode.kind(n: DocNode) -> std.json.Kind
fn std.json.DocNode.is_null(n: DocNode) -> bool
fn std.json.DocNode.is_bool(n: DocNode) -> bool
fn std.json.DocNode.is_number(n: DocNode) -> bool
fn std.json.DocNode.is_str(n: DocNode) -> bool
fn std.json.DocNode.is_array(n: DocNode) -> bool
fn std.json.DocNode.is_object(n: DocNode) -> bool
fn std.json.DocNode.len(n: DocNode) -> u64
fn std.json.DocNode.as_bool(n: DocNode) -> Option<bool>
fn std.json.DocNode.as_u64(n: DocNode) -> Option<u64>
fn std.json.DocNode.as_i64(n: DocNode) -> Option<i64>
fn std.json.DocNode.as_f64(n: DocNode) -> Option<f64>
fn std.json.DocNode.as_str(n: DocNode) -> Option<str>
fn std.json.DocNode.as_str_bytes(n: DocNode) -> Option<[u8]> from { n }
fn std.json.DocNode.raw_bytes(n: DocNode) -> [u8] from { n }
fn std.json.DocNode.get(n: DocNode, key: str) -> Option<DocNode> from { n }
fn std.json.DocNode.at(n: DocNode, index: u64) -> Option<DocNode> from { n }
fn std.json.DocNode.elems(n: DocNode) -> DocElems
fn std.json.DocNode.fields(n: DocNode) -> DocFields
fn std.json.DocNode.to_value(n: DocNode) -> std.json.Value
fn std.json.DocField.key_eq(f: DocField, want: str) -> bool
fn std.json.DocField.key_str(f: DocField) -> str
fn std.json.DocField.key(f: DocField) -> [u8] from { f }
fn std.json.DocElems.next(mut it: DocElems, n: DocNode) -> Option<DocNode> from { n }
fn std.json.DocFields.next(mut it: DocFields, n: DocNode) -> Option<DocField> from { n }
fn std.json.Doc.encode(doc: Doc) -> str
fn std.json.DocNode.encode(n: DocNode) -> str
fn std.json.push_str(mut out: std.bytes.Bytes, s: str)
fn std.json.push_str_bytes(mut out: std.bytes.Bytes, bytes: [u8])
fn std.json.push_str_with(mut out: std.bytes.Bytes, s: str, options: std.json.PutStrOptions)
```

```blood
// std.bytes (std.sig 478-577 subset actually needed in Phase 2)
fn std.bytes.Bytes.new() -> std.bytes.Bytes
fn std.bytes.Bytes.with_capacity(cap: u64) -> std.bytes.Bytes
fn std.bytes.Bytes.len(b: std.bytes.Bytes) -> u64
fn std.bytes.Bytes.is_empty(b: std.bytes.Bytes) -> bool
fn std.bytes.Bytes.clear(mut b: std.bytes.Bytes)
fn std.bytes.Bytes.truncate(mut b: std.bytes.Bytes, len: u64)
fn std.bytes.Bytes.consume(mut b: std.bytes.Bytes, count: u64)
fn std.bytes.Bytes.view_of(b: std.bytes.Bytes) -> [u8]
fn std.bytes.Bytes.to_str(b: std.bytes.Bytes) -> str fails { std.Malformed }
fn std.bytes.Bytes.into_str(move b: std.bytes.Bytes) -> str fails { std.Malformed }
fn std.bytes.Bytes.push_byte(mut b: std.bytes.Bytes, x: u8)
fn std.bytes.Bytes.push_bytes(mut b: std.bytes.Bytes, xs: [u8])
fn std.bytes.Bytes.push_str(mut b: std.bytes.Bytes, s: str)
fn std.bytes.Bytes.push_u64(mut b: std.bytes.Bytes, x: u64)
fn std.bytes.Bytes.push_i64(mut b: std.bytes.Bytes, x: i64)
fn std.bytes.next_line(src: [u8], mut at: u64) -> u64 requires at < src.len
fn std.bytes.validate_utf8(bytes: [u8]) fails { std.Malformed }
fn std.bytes.is_valid_utf8(bytes: [u8]) -> bool
fn std.bytes.to_str(bytes: [u8]) -> str fails { std.Malformed }
fn std.bytes.utf8_rewind_incomplete(bytes: [u8], at: u64) -> u64 requires at <= bytes.len
fn std.bytes.find_byte(buf: [u8], from: u64, to: u64, needle: u8) -> u64 requires from <= to && to <= buf.len ensures { r => r >= from && r <= to }
fn std.bytes.find(buf: [u8], from: u64, to: u64, needle: [u8]) -> u64 requires from <= to && to <= buf.len ensures { r => r >= from && r <= to }

// std.text (std.sig 6667-6836 subset)
fn std.text.byte(s: str, i: u64) -> u8 = @intrinsic("str_byte")
fn std.text.len(s: str) -> u64 = @intrinsic("str_len")
fn std.text.push(mut s: str, x: str) = @intrinsic("str_push")
fn std.text.push_byte(mut s: str, b: u8) requires b < 128
fn std.text.push_u64(mut s: str, x: u64)
fn std.text.push_i64(mut s: str, x: i64)
fn std.text.find(s: str, needle: str) -> u64 fails { NotFound }
fn std.text.find_from(s: str, needle: str, from: u64) -> u64 fails { NotFound }
fn std.text.rfind(s: str, needle: str) -> u64 fails { NotFound }
fn std.text.contains(s: str, needle: str) -> bool
fn std.text.starts_with(s: str, prefix: str) -> bool
fn std.text.ends_with(s: str, suffix: str) -> bool
fn std.text.strip_prefix(s: str, prefix: str) -> str fails { NotFound }
fn std.text.strip_suffix(s: str, suffix: str) -> str fails { NotFound }
fn std.text.trim(s: str) -> str
fn std.text.trim_view(s: str) -> view str
fn std.text.replace(s: str, from: str, to: str) -> str
fn std.text.from_utf8_slice(bytes: [u8]) -> str fails { std.Malformed }
fn std.text.from_utf8_lossy(bytes: [u8]) -> str
fn std.text.parse_u64(s: str) -> u64 fails { std.Malformed, std.Overflow }
fn std.text.parse_i64(s: str) -> i64 fails { std.Malformed, std.Overflow }
fn std.text.lower(s: str) -> str
fn std.text.upper(s: str) -> str
fn std.text.ascii_lower_str(s: str) -> str
fn std.text.ascii_upper_str(s: str) -> str
fn std.text.eq_ignore_ascii_case(a: str, b: str) -> bool
fn std.text.is_ascii_digit(b: u8) -> bool
fn std.text.lines(s: str) -> Vec<str>
fn std.text.split(s: str, sep: str) -> Vec<str>
fn std.text.split_whitespace(s: str) -> Vec<str>
fn std.text.is_char_boundary(s: str, at: u64) -> bool
fn std.text.floor_char_boundary(s: str, at: u64) -> u64
fn std.text.chars(s: view str) -> std.text.Chars
fn std.text.is_whitespace(c: std.text.Char) -> bool
fn std.text.is_alphabetic(c: std.text.Char) -> bool
fn std.text.is_alphanumeric(c: std.text.Char) -> bool
fn std.text.Builder.new() -> std.text.Builder
fn std.text.Builder.push_str(mut b: std.text.Builder, s: str)
fn std.text.Builder.push_u64(mut b: std.text.Builder, x: u64)
fn std.text.Builder.push_i64(mut b: std.text.Builder, x: i64)
fn std.text.Builder.finish(move b: std.text.Builder) -> str

// std.f64 (std.sig 2449-2517 subset) + conversions (3131-3136)
fn std.f64.is_nan(x: f64) -> bool
fn std.f64.is_infinite(x: f64) -> bool
fn std.f64.is_finite(x: f64) -> bool
fn std.f64.min(a: f64, b: f64) -> f64
fn std.f64.max(a: f64, b: f64) -> f64
fn std.f64.clamp(x: f64, lo: f64, hi: f64) -> f64 requires lo <= hi
fn std.f64.hypot(x: f64, y: f64) -> f64
fn std.f64.floor(x: f64) -> f64 = @intrinsic("f64_floor")
fn std.f64.ceil(x: f64) -> f64 = @intrinsic("f64_ceil")
fn std.f64.round(x: f64) -> f64
fn std.f64.round_ties_even(x: f64) -> f64
fn std.f64.to_u64(x: f64) -> u64 = @intrinsic("cast")
fn std.f64.to_i64(x: f64) -> i64 = @intrinsic("cast")

// std.num (std.sig 1071-1073, 3786-3801 subset)
fn std.num.min<T: std.Ord>(move a: T, move b: T) -> T
fn std.num.max<T: std.Ord>(move a: T, move b: T) -> T
fn std.num.clamp<T: std.Ord>(move x: T, move lo: T, move hi: T) -> T
fn std.num.parse_u64(s: str) -> u64 fails { std.Malformed, std.Overflow }
fn std.num.parse_i64(s: str) -> i64 fails { std.Malformed, std.Overflow }
fn std.num.parse_bool(s: str) -> bool fails { std.Malformed }
fn std.num.parse_f64(s: str) -> f64 fails { std.Malformed }
fn std.num.parse_f64_bytes(bytes: [u8]) -> f64 fails { std.Malformed }

// std.Map / std.SecureMap (std.sig 2261-2282, 2299-2302, 2347-2377 subset)
fn std.Map.new<K, V>() -> std.Map<K, V>
fn std.Map.len<K, V>(m: std.Map<K, V>) -> u64
fn std.Map.is_empty<K, V>(m: std.Map<K, V>) -> bool
fn std.Map.get_view<K: std.Eq + std.Hash, V>(m: std.Map<K, V>, k: K) -> std.Option<view V>
fn std.Map.get_view_str<V>(m: std.Map<str, V>, key: str) -> std.Option<view V>
fn std.Map.contains<K: std.Eq + std.Hash, V>(m: std.Map<K, V>, k: K) -> bool
fn std.Map.contains_str<V>(m: std.Map<str, V>, key: str) -> bool
fn std.Map.insert<K: std.Eq + std.Hash, V>(mut m: std.Map<K, V>, move k: K, move v: V)
fn std.Map.remove<K: std.Eq + std.Hash, V>(mut m: std.Map<K, V>, k: K) -> Option<V>
fn std.SecureMap.new<K, V>() -> SecureMap<K, V> needs { std.sys.Random } fails { std.sys.IoError }
fn std.SecureMap.with_key<K, V>(key: std.crypto.SipKey) -> SecureMap<K, V>
fn std.SecureMap.with_capacity<K, V>(cap: u64) -> SecureMap<K, V> needs { std.sys.Random } fails { std.sys.IoError }
fn std.SecureMap.with_key_and_capacity<K, V>(key: std.crypto.SipKey, cap: u64) -> SecureMap<K, V>
fn std.SecureMap.get_view<K: Eq + SipHash, V>(m: SecureMap<K, V>, k: K) -> Option<view V>
fn std.SecureMap.get_view_str<V>(m: SecureMap<str, V>, key: str) -> Option<view V>
fn std.SecureMap.contains<K: Eq + SipHash, V>(m: SecureMap<K, V>, k: K) -> bool
fn std.SecureMap.contains_str<V>(m: SecureMap<str, V>, key: str) -> bool
fn std.SecureMap.insert<K: Eq + SipHash, V>(mut m: SecureMap<K, V>, move k: K, move v: V)
fn std.SecureMap.put<K: Eq + SipHash, V>(mut m: SecureMap<K, V>, move k: K, move v: V) -> u64
fn std.SecureMap.remove<K: Eq + SipHash, V>(mut m: SecureMap<K, V>, k: K) -> Option<V>
fn std.SecureMap.clear<K, V>(mut m: SecureMap<K, V>)
```

**Critical cap trap:** `std.SecureMap.new` / `with_capacity` need
`std.sys.Random`, which `caps: [.Stdio]` forbids — they will not compile
in this package. For the `unpacker` per-id `Items` map use
`SecureMap.with_key(...)` (needs a `std.crypto.SipKey` value — grep
`std.sig` for its constructor before writing) or plain `std.Map`
(trusted internal ids from the provider stream are still model-adjacent;
prefer `with_key` if a key source exists in pure std, else document the
`Map` choice for Astra #2). Never add `.Random` to `package.blood` caps
for this.

**Doc vs Value:** prefer zero-copy `Doc`/`DocNode` views (`get_view`
equivalents `DocNode.get` return `Option<DocNode> from { n }`) over
owned `std.json.Value` clones (`Value.get`/`Value.at` clone subtrees).
Fail-closed discrimination pattern (cheatsheet §7): absent
(`.None`) vs explicit `null` (`is_null()`) vs `is_str()` vs other kinds
must stay distinct for `target`/`critical` (§3.5).






