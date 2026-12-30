# Blood v0.0.26 Cheatsheet for `bloody-stoop`

Authoritative reference distilled from the local Blood toolchain (`blood 0.0.26`, `#9278c48e`, Clang `21.1.8`) at `/home/leon211/.blood/toolchains/v0.0.26/share/`. Every rule and signature below matches the installed compiler; do **not** invent Rust, Zig, or TypeScript syntax.

---

## 1. Toolchain & Workflow Commands

- Compiler: `/home/leon211/.blood/bin/blood` (`blood 0.0.26`)
- Docs/sigs: `/home/leon211/.blood/toolchains/v0.0.26/share/{skill,guide}/`
- Always serialize builds/checks/tests with `flock` to avoid overloading the machine:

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

| Purpose | Command |
|---|---|
| Bind checkout once | `blood load .` |
| Typecheck & ownership | `blood check [PATH\|SYM...]` (`--json` emits `{ ok, diagnostics }`) |
| Run tests (inner loop) | `blood test [TARGET...] [-k SUB] [--list] [--show-output] [--dev\|--release]` |
| Fuzz/property/replay | `blood test [--seed N \| --seeds N \| --fuzz N\|Ns \| --replay TOKEN] [--engine vm\|native]` |
| Lint soundness/dead-code | `blood lint [--fix [--dry-run]] [--dead [--entry NAME]...]` |
| Build native binary | `blood build bloody_stoop.main -o target/bloody-stoop [--dev\|--release]` |
| Run entry or script | `blood run [--dev\|--release] [ENTRY] [-- ARGS...]` |
| Inspect std/pkg sigs | `blood map --sig 'std.json.*'` · `blood show --sig SYM` · `blood show --docs SYM` |
| Offline guides | `blood guide overview\|std\|language\|ownership\|effects\|bytes\|packages\|testing\|traps` |

Note: `blood test` exits `2` on zero matching tests. Built binaries exit `101` on runtime traps and `1` on uncaught failures.

---

## 2. Write This, Not That (v0.0.26 Syntax)

| Write (Blood v0.0.26) | NOT (Rust / Zig / older Blood) |
|---|---|
| `pub` exported items/fields; `priv` hidden | bare new items (`unwired_export` in lint) |
| `namespace bloody_stoop.planner` (no imports; dot paths) | `use ...;`, `mod ...;`, `::` paths |
| `//` and `///` comments only | `/* ... */` block comments (refused) |
| No trailing `;` (except bodiless `service` op signatures) | `;` at end of statements |
| `let i: u64 = 0`; `i += 1` (`let` is mutable by default) | `let mut i = 0;` |
| `@derive(Copy)` / `linear struct` | `copy struct`, `@derive(Clone)` (refused!) |
| `x.to_u64()`, `x.to_i64()`, `x.to_f64()`, `x.to_u8()` | `x as u64` (`old_syntax`) |
| `s.len()`, `v.len()`, `m.len()` | `s.len` (except struct field `std.sys.Stat.len`) |
| `f(mut x)`, `f(move x)` (repeat at call site; dot `mut` auto) | `f(x)` for `mut`/`move` params |
| `fn f(x: T) -> U needs { S } fails { E }` | `needs`/`fails` before `-> U` |
| `.Some(x)`, `.None`, `.Ok(x)`, `.Err(e)` | `Some(x)`, `Option.Some { value: x }` |
| `if x is .Some(v)`, `let .Some(v) = x else { return }` | 2-arm `match` returning `bool` |
| `std.u64.MAX`, `fail .BadInput` | `u64::MAX`, `fail MyError.BadInput` |
| `loop (i: u64 = 0) { ... continue(i + 1) }` | `recur(..)`, assuming tail-call optimization |
| `for i in 0..n`, `for i in 1..=n`, `for x in xs`, `for x in mut xs`, `for x in move xs` | range/slice patterns in `match` |
| `xs.filter { x => x.ok }`, `{ (a: T, b: T) -> Ordering => ... }`, `retry() { ... }` | `\|x\| ...`, `\|A\| -> B`, bare `retry { ... }` |
| `if (xs.any { x => x > 0 }) { ... }` (parens in `if`/`while`/`for`/`match` headers) | unparenthesized trailing closure in header |
| `"hi $name (${u.age + 1})"`, `s.push(t)`, `r#"..."#` | `"$u.age"`, `s + t` |
| `f() catch { E { .. } => v }`, `f() ?? v` | `catch { _ => () }` (`SilentCatch`) |
| `provide { std.mem.Arena } { ... }` | `region { ... }` |
| `[]`, `Map.new()`, `let x: u8 = 10`, `x + 1`, `'\n'` (write `0u64` only when unconstrained) | `Vec.new<T>()`, redundant `10u8` in typed slot, bare untyped `let x = 5` |
| `Pt(a, _)` in positional variant patterns | `Pt(a, ..)` (positional rest refused) |
| `std.sys.Stdio.write_out(s)?` | `std.os.print` (requires `std.os.Libc`) |
| `pub fn main() -> u8` (exit code) | `std.os.exit(1)` (requires `std.os.Libc`) |
| `std.os.args()[0]` (first CLI arg, NOT argv[0] program name) | `std.os.args()[1]` |

---

## 3. Algebraic Effects, Services, Layers & Capability Ceilings

Blood enforces side-effect isolation, Hard Guard checks, and safe-mode policies at the **type & manifest level** via `service`, `layer`, `needs { ... }`, `fails { ... }`, `provide { ... }`, and `package.blood` `caps`.

### Declaring Services & Layers

```blood
namespace bloody_stoop

// Default layer applies when a root `main` lists `needs { GuardCheck }` without `provide`.
pub service GuardCheck default GuardCheck.Strict {
    fn allow(cmd: str) -> bool;
}

pub layer GuardCheck.Strict: GuardCheck {
    fn allow(cmd: str) -> bool {
        !cmd.contains("rm -rf /")
    }
}
```

- **Wrapping / middleware layers** (chain left-to-right above base regardless of position):
  ```blood
  layer S.Wrap: S needs { S } {
      fn op(x: str) -> bool { /* ... */ }
      .. // delegates all omitted non-priv ops to outer S
  }
  ```
- **Pure core modules** declare NO host services (`std.sys.*`, `std.os.Libc`) in `needs`. Only `main` (and tests via `provide { std.sys.Stdio.Capture, ... }`) wire `std.sys.Stdio`.
- **Single-service layers** are written bare in `provide { L1, L2 } { ... }`; `Service = Layer` disambiguates multi-service layers.
- **Stateful layers** may take `view`/`move` params (`mut` is refused as `layer_captures_borrow`), declare `fails { ... }`, bind `let` steps (dropped LIFO), and register `defer`/`errdefer` (single direct non-generic call; `errdefer` cannot fail).
- **Layer ops** may narrow or omit the service op's `fails` row, never widen it.
- **Bundles:** `pub bundle Core = { A, B }`.
- **Authority ceiling in `package.blood`:**
  ```blood
  Package {
      name: "bloody_stoop"
      entry: "bloody_stoop.main"
      toolchain: "0.0.26"
      caps: [.Stdio]
      test_caps: [.Stdio]
  }
  ```
  Restricting `caps: [.Stdio]` guarantees at compile time that nothing in the package can touch `.Fs`, `.Net`, `.Process`, `.Env`, `.Clock`, `.Random`, `.Db`, `.Tty`, or `.Scheduler`. (Note: `dbg()` needs no `.Stdio`, and `std.perf.now_ns()` needs no `.Clock`.)

### Failures & Error Handling

- Declare error types as structs or enums satisfying `Discard` (e.g., `@derive(Copy, Eq, Show) pub enum ParseError { BadUtf8, InvalidJson, LineTooLong }`).
- Signature: `fn f(x: T) -> U needs { S } fails { E1, E2 }`.
- `fail .BadUtf8` infers the error type from the unique variant in `fails`.
- `?` propagates on `Result<T, E>` (in `Result`-returning fn), on `fails { E }` (in failing fn / `try` / `test`), or on `Option<T>` (in `Option`-returning fn).
- `??` defaults a failure or `.None` (right-associative).
- `try f()` or `try { ... }` (without `catch`) converts a single error type into `Result<T, E>`.
- `try { ... } catch { E1 { .. } => v1, E2 { .. } => v2 }` — cover every failure or end `_ => ?` / `_ => v`. Avoid swallowing errors with `()`/`""` (`SilentCatch`/`EmptyCatchSwallow`).
- `catch` / `match` guards must be pure read-only (`invalid_pattern_guard`).
- `defer action` runs LIFO on fallthrough, `return`, `?`, `fail`, `break`, `continue` (not traps). `errdefer action` runs only on failure and cannot fail. No `?`/jumps out of `defer` (`jump_out_of_defer`).
- Uncaught multi-type arm `e => ...` can only re-raise (`fail e`); match each error type separately to print `"$e"`.

---

## 4. Ownership, Views & Clone-Avoidance

- **Zero-RC 24-byte buffers:** `buf<T>` (`{ ptr, len, cap }`), `str` (<= 23 bytes inline SSO), `Vec<T>` wraps one buffer, `Box<T>` is 8 bytes on 64-bit. No hidden CoW or refcounts.
- **Parameter conventions:** bare `x: T` borrows; `mut x: T` exclusive borrow (writes); `move x: T` transfers ownership. Repeat `mut`/`move` at call sites (dot receiver `mut` is automatic).
- **Keep `: view str` on slices:** `let tail: view str = s[a..b]` avoids allocating a heap `str`.
- **Borrow instead of cloning:**
  - `v.get_view(i)` (`Option<view T>`) or `v[i]` (traps) instead of `v.get(i)?` (clones).
  - `m.get_view(k)` / `m.get_view_str(key)` instead of `m.get(k)` / `m.lookup(k)` (clone).
  - `m.keys_view()` / `m.values_view()` / `m.for_each { k, v => ... }` / `m.into_entries()` instead of `m.keys()`/`values()`/`entries()` (clone).
  - `v.view_of()[a..b]` / `v.slice_mut(a, b)` instead of `v.slice(a, b)` (allocates).
  - `Vec.append_move(mut v, move more)` / `Vec.append_copy(mut v, more)` instead of `append_cloned`.
  - `std.mem.take(mut x)` / `std.mem.replace(mut x, move v)` / `Vec.take(mut v, i)` / `Vec.replace(mut v, i, move x)` instead of cloning to swap.
  - `b.to_str()?` / `std.bytes.to_str(d)?` already return owned `str` — do NOT add `.clone()`.
  - `std.json.Value.get_view(v, key)` / `Value.at_view(v, i)` instead of `Value.get(v, key)` / `Value.at(v, i)` (clone subtree!).
- **FIFO draining:** `v.reverse()` + `v.pop()`, never `v.remove(0)` in a loop.
- **Guard trailing pop:** after reading `v[last]`, use `v.truncate(last)`.
- **Untrusted keys:** `std.Map`, `std.Set`, and `std.OrderedMap` are **unseeded** (HashDoS-vulnerable). **Cap trap:** `std.SecureMap.new()` / `.with_capacity()` require `needs { std.sys.Random }`, which `caps: [.Stdio]` forbids! Use `std.SecureMap.with_key(std.crypto.SipKey.from_bytes(key))` (pure, zero caps) or bounded `std.Map` — never add `.Random` to `package.blood` for this.
- **Missing collection methods:** No `Vec.first()`, `Vec.last()`, `Vec.iter()`, or `Map.iter()`. Use `v.get_view(0)`, `for x in v`, `for x in mut v`, `v.for_each(...)`, `m.for_each(...)`, `m.for_each_mut(...)`.
- **`str.clear()` in pure tests:** taints `Pure` tests to `HostEffectful`. Use a fresh `let s: str = ""` or reuse `std.bytes.Bytes` (`b.clear()`).

---

## 5. Verified `std` APIs for `bloody-stoop`

### Stdio & Bounded Line I/O
- `std.io.Options.bounded(max_line_bytes: u64) -> std.io.Options` (default `1_048_576`)
- `std.io.StdinLineReader.new(opts: std.io.Options) -> std.io.StdinLineReader`
  - `.next_line(mut r) -> Option<str> needs { std.sys.Stdio } fails { std.sys.IoError, std.Malformed, std.io.TooLong }`
  - `.next_line_bytes(mut r) -> Option<Vec<u8>> needs { std.sys.Stdio } fails { std.sys.IoError, std.io.TooLong }`
- `std.io.StdoutWriter.new() -> std.io.StdoutWriter` / `.with_capacity(u64)`
  - `.write_str(mut w, str)`, `.write_bytes(mut w, [u8])`, `.write_byte(mut w, u8)`, `.flush(mut w)`, `.finish(move w)` (all `needs { std.sys.Stdio } fails { std.sys.IoError }`)
- `std.sys.Stdio`: `read_in(mut Bytes) -> u64`, `write_out([u8])`, `write_err_bytes([u8])`, `eprintln(str)`, `read_all_bytes(cap: u64) -> Bytes`
- Test capture layer: `provide { std.sys.Stdio.Capture } { std.sys.Stdio.Capture.feed_text("...\n"); ...; assert std.sys.Stdio.Capture.stdout_text()? == "..." }`

### JSON (`std.json`)
- **Typed codecs:** `@derive(std.Json)` (field attr `@std.Json(omit_empty)`), `std.json.encode<T: std.Json>(T) -> str`, `std.json.decode<T: std.Json>(str) -> T fails { std.json.Bad }`, `std.json.decode_bytes<T: std.Json>([u8]) -> T fails { std.json.Bad }`.
- **DOM (`Doc` / `DocNode` — best for dynamic untrusted JSON with zero-copy views):**
  - `std.json.Doc.parse(text: str) -> Doc fails { std.json.Bad }` / `Doc.parse_bytes([u8])` / `Doc.parse_with(text, ParseOptions)`
  - `Doc.new()` + `Doc.parse_into(mut doc, text)` / `Doc.reset(mut doc)` (reuse across NDJSON lines)
  - `doc.root() -> DocNode from { doc }`
  - `DocNode`: `.kind() -> std.json.Kind` (`Null`, `Bool`, `Number`, `Str`, `Array`, `Object`), `.is_null()`, `.is_bool()`, `.is_number()`, `.is_str()`, `.is_array()`, `.is_object()`, `.len() -> u64`, `.as_bool() -> Option<bool>`, `.as_u64() -> Option<u64>`, `.as_i64() -> Option<i64>`, `.as_f64() -> Option<f64>`, `.as_str() -> Option<str>`, `.as_str_bytes() -> Option<[u8]>`, `.raw_bytes() -> [u8]`, `.get(key: str) -> Option<DocNode>`, `.at(index: u64) -> Option<DocNode>`, `.elems() -> DocElems`, `.fields() -> DocFields`, `.encode() -> str`, `.encode_into(mut Bytes)`
  - `DocElems.next(mut it, n: DocNode) -> Option<DocNode>`
  - `DocFields.next(mut it, n: DocNode) -> Option<DocField>` (`DocField.key_eq(want)`, `key_str()`, `key()`, `.value`)
- **Dynamic owned tree (`std.json.Value`):**
  - `enum Value { Null, Bool { value: bool }, Number { value: Number }, Str { value: str }, List { items: buf<Value> }, Object { keys: buf<str>, values: buf<Value> } }`
  - `std.json.decode_value_bytes(bytes: [u8], max_depth: u64) -> Value fails { std.json.Bad }`
  - `std.json.object()` -> `.push(mut o, key, val)` -> `.finish(move o) -> Value`
  - **Prefer** `Value.get_view` / `Value.at_view` (borrow) over `Value.get` / `Value.at` (clone subtree).
- **Cursor / Pull / Framer:**
  - `std.json.Cursor.new([u8])` (`.field`, `.get_field`, `.opt_str`, `.opt_bool`, `.opt_i64`, `.opt_u64`, `.opt_f64`, `.as_str`, `.as_u64`, `.as_i64`, `.as_f64`, `.as_bool`, `.as_null`, `.next_elem`, `.next_field`, `.skip_value`, `.raw`)
  - `std.json.Pull.new([u8])`
  - `std.json.Framer.new()` / `.with_options(FramerOptions)` (streaming JSON value framing)
- **Escaping output:** `std.json.push_str(mut out: Bytes, s: str)`, `std.json.push_str_bytes(mut out: Bytes, bytes: [u8])`, `std.json.push_str_with(mut out, s, PutStrOptions)`

### Text, Bytes, Numbers, Float & Hash
- `str` / `std.text`: `.len() -> u64`, `.byte(u64) -> u8`, `.is_empty() -> bool`, `.starts_with(str)`, `.ends_with(str)`, `.contains(str)`, `.find(str)` / `.find_from(str, u64)` / `.rfind(str)` (`fails { NotFound }`), `.strip_prefix(str)` / `.strip_suffix(str)` (`fails { NotFound }`), `.trim()` / `.trim_view()`, `.split(str) -> Vec<str>`, `.lines() -> Vec<str>`, `.split_whitespace() -> Vec<str>`, `.replace(from, to)`, `.lower()` / `.upper()`, `.ascii_lower_str()` / `.ascii_upper_str()`, `.eq_ignore_ascii_case(a, b)`, `.chars() -> std.text.Chars` (yields `u32`), `.is_char_boundary(u64)`, `.floor_char_boundary(u64)`, `std.text.decode_char(str, u64)`, `std.text.from_utf8_slice([u8]) fails { std.Malformed }`, `std.text.from_utf8_lossy([u8])`, `std.text.is_whitespace(Char)`, `std.text.is_alphabetic(Char)`, `std.text.is_alphanumeric(Char)`, `std.text.is_ascii_digit(u8)`, `std.text.push(mut s, x)`, `std.text.push_u64(mut s, u64)`, `std.text.push_i64(mut s, i64)`.
- `std.bytes.Bytes`: `.new()`, `.with_capacity(u64)`, `.len()`, `.is_empty()`, `.view_of() -> [u8]`, `.push_byte(u8)`, `.push_str(str)`, `.push_bytes([u8])`, `.push_u64(u64)`, `.push_i64(i64)`, `.clear()`, `.truncate(u64)`, `.consume(u64)`, `.to_str() -> str fails { Malformed }`, `Bytes.into_str(move b)`, `Bytes.into_vec(move b)`, `std.bytes.validate_utf8([u8]) fails { std.Malformed }`, `std.bytes.find_byte(d, from, to, b)`, `std.bytes.find(d, from, to, needle)`, `std.bytes.next_line(src, mut at) -> u64`.
- `std.num`: `parse_u64(str)`, `parse_i64(str)` (`fails { Malformed, std.Overflow }`), `parse_f64(str)` (`fails { Malformed }`), `parse_bool(str)`, `min`/`max`/`clamp`.
- `std.f64`: `is_nan(f64)`, `is_finite(f64)`, `floor(f64)`, `round(f64)`, `round_ties_even(f64)`, `abs(f64)`, `sqrt(f64)`, `hypot(f64, f64)`.
- `std.crypto`: `sha1([u8]) -> [u8; 20]`, `sha1_into([u8], mut [u8])`, `SipKey.from_bytes([u8; 16]) -> SipKey` (pure; note `SipKey.random()` needs `std.sys.Random`, forbidden under `caps: [.Stdio]`; Blood marks crypto unaudited, fine for non-cryptographic screenshot identity hashes matching `reliability.ts`).

---

## 6. Common Traps & Compiler Refusals

| Trap / Code | Cause & Fix |
|---|---|
| Reserved keywords | `region`, `recur`, `test` are keywords; escape as `r#region`, `r#recur`, `r#test`. |
| `unwired_export` | Bare `fn` is public; `blood lint` flags test-only helpers. Mark them `priv fn`. |
| `priv fn Type.method` | Visible only in its own file! For helpers shared with `*_tests.blood`, write a free `priv fn helper(...)`. |
| `untyped_literal` | Annotate one side: `let x: u64 = 0` or `0u64`. |
| `integer_overflow` | `+`, `-`, `*`, unary `-` are checked (trap even in `--release`). Use `checked_add`/`wrapping_add` or `@overflow(wrap)` only where wrapping is intended. |
| Float -> Int conversion | Never traps; wraps negative ints on `to_u64()`. Clamp first: `std.num.max(n, 0).to_u64()`. |
| `utf8_boundary` | `s[a..b]` traps if splitting a multi-byte UTF-8 char. Check `.is_char_boundary` or buffer raw bytes in `Bytes` then `.to_str()?`. |
| `s.push_byte(b)` | Requires ASCII (`b < 128`). Use `std.bytes.Bytes` for arbitrary bytes/UTF-8 chunks. |
| `bounds_check` | `v[i]` traps past end; use `v.get_view(i)` or bounds check. |
| `callee_facts` | Cascade error; always fix the FIRST compiler error. |
| `assertless_test` | Test helpers in another file must be prefixed `assert*`, `expect*`, `check*`, or `verify*`. |
| `SilentCatch` / `EmptyCatchSwallow` | Don't write `catch { _ => () }` or drop errors silently. |
| `aliased_loop_source` | Don't mutate a `Vec` while iterating `for x in vec`; use `for i in 0u64..vec.len()` or `while (try vec.pop()).ok() is .Some(x)`. |
| `match` copies enum payloads | `match move` helps for linear values, or extract `Copy` fields before moving. |
| `package.blood` missing `entry` | `blood build` without `ENTRY` needs `entry:`; passing `bloody_stoop.main` explicitly works too. |
| Second-class closures | `T -> R` cannot be stored/returned or name failures; use `fn(T) -> R` for non-capturing stored callbacks. |
| `no_project` / `--read-only-store` | Run commands inside `/home/leon211/.t3/projects/bloody-stoop`; run `blood check` before `--read-only-store`. |
| `blood --json check` | Returns `{ ok, diagnostics }` with sorted compact strings (no structured `code`/`span` fields). |

---

## 7. `bloody-stoop` Project Patterns

Cross-references: [`AGENTS.md`](./AGENTS.md) (crew routing, gates, invariants) · [`docs/STDIO_PROTOCOL.md`](./docs/STDIO_PROTOCOL.md) (NDJSON v1 contract).

### Pure-`std` Etappe 1 Policy
- Keep Etappe 1 **zero external dependencies** (only Blood `std`): offline, reproducible builds with `caps: [.Stdio]` and `test_caps: [.Stdio]` in `package.blood`.
- Implement pattern checks (`DESTRUCTIVE`, `TARGETS`, `COMMANDS`, `VAGUE`, `TERMINAL`, `PLACES`, `claims.ts` rules) with bounded linear-time string/byte scanning (e.g., ASCII/Unicode-aware token loops over `std.text`/`std.bytes`) rather than backtracking regexes — zero ReDoS risk and zero external `regex` package dependency.

### Fail-Closed Dynamic JSON Type Discrimination (`std.json.Doc` / `DocNode`)
For Invariant #2 (broken target types and strict `critical === false`), **never** coerce non-strings to strings or treat missing fields as `false`:

```blood
// Distinguish absent (.None) vs explicit null vs string vs broken non-string type.
match obj.get("target") {
    .None => /* absent: allowed only where the rule permits unnamed spots */,
    .Some(node) => {
        if node.is_str() {
            match node.as_str() {
                .Some(s) => /* valid target string s */,
                .None => /* fail-closed: invalid string decoding */,
            }
        } else {
            // null, bool, number, object, array -> fail-closed unclear target!
        }
    },
}

// Strict boolean false check: missing, null, "false", 0, {} all count as critical.
let is_non_critical = match obj.get("critical") {
    .Some(node) => node.as_bool() ?? false == false && node.is_bool(),
    .None => false,
}
```

Watch the precedence / clarity: even cleaner is:
```blood
let is_non_critical = match obj.get("critical") {
    .Some(node) => if node.is_bool() { !(node.as_bool() ?? true) } else { false },
    .None => false,
}
```
Notice `!(node.as_bool() ?? true)` defaults to `true` (critical) on any surprise.

### Effect-Layered Core Architecture
- Keep `unpacker`, `planner`, `guard`, and `loop` **pure** with respect to host I/O: no `std.sys.Stdio` or `std.os.*` in `needs`.
- Model safety boundaries as Blood `service` / `layer` effects:
  - `HardGuard`: checks shell text & keystrokes; **never** bypassed even when access mode is `"full"`.
  - `ApprovalPolicy` (or `SafeMode` / `FullMode` layers): encodes `safe` vs `full` confirmation rules and external `objection()` checks.
- Wire `std.sys.Stdio` only at the `main` CLI boundary (and `std.sys.Stdio.Capture` in `*_tests.blood`).
