# ETAPPE2_DESKTOP_BLUEPRINT.md — Etappe 2c / Gate 7 (GNOME Wayland Portals, PipeWire ScreenCast, RemoteDesktop/EIS, xkbcommon, Clipboard, Approvals, Kill-Switch & Floating Orb)

Status: compiler-verified pre-research blueprint (read-only research, no production code).
Oracle: `/home/leon211/Projects/cua-agent-turbo/` (`stoop` reference, strictly read-only for this task).
Target repo: `/home/leon211/.t3/projects/bloody-stoop` (Blood `0.0.26`, `#9278c48e`).
Every interface, member name, constant and header claim below was grep-verified on disk on this host. Where the task brief and the oracle disagree, the oracle wins and the discrepancy is named inline.

## 0. Executive verdict

Gate 7 is feasible as a **new workspace member `packages/desktop`** that depends on the root `bloody_stoop` package (`caps: [.Stdio]`) plus a **small C shim** (`gio-2.0` GDBus portal bridge + PipeWire frame ring + `xkbcommon` wrapper + X11 orb/marker helpers), with **all policy in pure Blood**: `HardGuard.Strict` enforcement, calm-window, held-key failsafe, approval state machine, clipboard save/restore sequencing, and the kill latch.

Two host facts drive the whole design and are both verified in §2:

1. **All XDG portals can be driven through GDBus (`gio-2.0 2.88.0`) — no `dbus-1` dev headers needed.** `pkg-config --modversion dbus-1` fails on this host, while `gio-2.0` resolves and ships `gdbusproxy.h` / `gdbusconnection.h` under `/usr/include/glib-2.0/gio/`. GDBus carries the same session-bus messages ashpd sends in the oracle.
2. **`libei` dev headers are missing, but the runtime libraries are present** (`libei.so.1`, `libeis.so.1`, package `libei1 1.5.0-3` installed; `libei-dev` candidate `1.5.0-3` available from `archive.ubuntu.com` but **not installed**, and this task forbids installing). The oracle itself does **not** use libei: `stoopd` speaks the EI wire protocol directly over the `RemoteDesktop.ConnectToEIS` Unix socket via the pure-Rust `reis 0.7.1` crate (`daemon/Cargo.toml:29`). The parity-faithful Blood design is therefore a **pure-Blood EI wire client** over the portal-handed FD — no `apt` install, no new link dependency. §2.5 compares both options honestly.

Everything else needed is already on this host: `libpipewire-0.3 1.6.2` + `libspa-0.2 0.2` dev, `xkbcommon 1.13.1` dev, `x11 1.8.13` / `xext 1.3.4` / `xrandr 1.5.4` dev. Pure-Blood resizing and JPEG encoding exist in the `image` package (`pkg.sig`, §2.4), and `SIGUSR1` kill-switch delivery exists in `std.sys.Signals` (`std.sig`, §2.4).

Non-negotiable parity invariants carried into Gate 7 (from `AGENTS.md` §3 and the oracle):

- The Hard Guard is **non-bypassable** — enforced before any EI byte is emitted, in every access mode, even after an "Allow" click (`daemon/src/guard.rs:1-3`).
- AT-SPI stays **deliberately OFF** (`daemon/src/main.rs:38-39` is a compile error if the feature is enabled; `daemon.status` always reports `"atspi": false`).
- A broken/unexpected session end **locks the daemon** (kill latch), so a saved restore token can never silently resurrect a revoked share (`daemon/src/session.rs:543-549`).

---

## 1. Oracle daemon & floating-orb behavior (read-only evidence)

Oracle daemon files read in full: `daemon/src/{session.rs,capture.rs,input.rs,clipboard.rs,confirm.rs,kill.rs,source.rs,token.rs}` plus `guard.rs`, `main.rs` (signal + AT-SPI evidence). Oracle UI files: `ui/src/{floating.rs,marker.rs,shortcut.rs}` plus targeted reads of `ui/src/app.rs` (kill/unlock) and `ui/src/stoopd.rs` (kill RPC).

### 1.1 Session lifecycle and portal call sequence

The oracle daemon is a single-user Unix-socket JSON-RPC service (`$XDG_RUNTIME_DIR/stoopd/daemon.sock`, mode `0600`, directory `0700`, peer-uid checked — `daemon/src/main.rs:125-147`). One session at a time; setup/teardown serialized by a lifecycle mutex (`session.rs:50`). Two portal shapes exist (`session.rs:886-908`, `Portal::open`):

| Want | Portal session object | ashpd calls (oracle) |
|---|---|---|
| `input: true` (with or without capture) | `Session<RemoteDesktop>` via `RemoteDesktop::new().create_session(Default::default())` | `SelectDevices`, `SelectSources` (if capture), `Start`, `ConnectToEIS` |
| `capture: true, input: false` | `Session<Screencast>` via `Screencast::new().create_session(Default::default())` | `SelectSources`, `Start`, `OpenPipeWireRemote` |

Exact `connect_control` sequence (`session.rs:1014-1069`), which Gate 7 must mirror member-for-member over GDBus:

1. `choice.wanted()` — for `Monitor(n)` only, read `org.gnome.Mutter.DisplayConfig.GetCurrentState` **before** the dialog so a wrong monitor number fails without bothering the user (`source.rs:78-85,151-164`).
2. Load restore token for the choice-specific name (§1.2).
3. `RemoteDesktop.SelectDevices(session, options)` with `devices = KEYBOARD|POINTER`, `persist_mode = choice.persist()`, `restore_token = <loaded token or absent>` (`session.rs:1026-1031`). In ashpd terms `SelectDevicesOptions::default().set_devices(DeviceType::KEYBOARD | DeviceType::POINTER).set_persist_mode(...).set_restore_token(...)`.
4. If capture: `Screencast.SelectSources(session, choice.sources())` on the **same** RemoteDesktop session object (`session.rs:1032-1035`). `choice.sources()` = `set_sources(WINDOW or MONITOR)`, `set_multiple(choice == All)`, `set_cursor_mode(EMBEDDED)` (`source.rs:72-75`). Note: in the mixed-session path the ScreenCast `persist_mode`/`restore_token` are **not** set on `SelectSources` — the token belongs to the devices; setting it on the source is rejected by the portal (`session.rs:1025` comment).
5. In parallel (`tokio::try_join!`): **Clipboard `RequestClipboard(session)` must run before `Start`** — the portal reports current clipboard content already at session start (`session.rs:1038-1039`, `clipboard.rs:100-103`).
6. `RemoteDesktop.Start(session, parent_window="", options)` → response carries `devices`, `streams[]`, `restore_token`, `clipboard_enabled` (`session.rs:1040-1045`). Gate checks: `devices` must contain both `KEYBOARD` and `POINTER`; the restore token is renewed **only if complete** (`controls && clipboard_enabled && shared.is_ok()`) so an incomplete permission never overwrites a good saved token (`session.rs:1043-1045`).
7. `choice.check(wanted, streams)` validates what GNOME actually shared against what was asked (§1.3). Mismatch = refuse, session closes, nothing starts.
8. `RemoteDesktop.ConnectToEIS(session, options)` → Unix socket FD (`session.rs:1053`). This FD is handed to the EI client thread (§1.5).
9. If capture: `Screencast.OpenPipeWireRemote(session, options)` per stream → PipeWire remote FD + node id, then `Capture::start` (§1.4). Capture and input start **concurrently** (`both`, `session.rs:1074-1086`); if input fails, the capture stream is really stopped before returning — no orphan stream behind a failed setup.

Capture-only path (`connect_capture`, `session.rs:993-1010`) differs in exactly one respect: `SelectSources` **does** carry `set_persist_mode(choice.persist()).set_restore_token(token)` on the ScreenCast options (`session.rs:996-999`), token name base `"capture"` instead of `"control"`/`"input"`.

App identity: before opening, the daemon registers a fixed host app ID `io.github.kingpinisroot.stoopd` (`session.rs:42`, `register()` at `session.rs:1108-1120`) so saved tokens apply regardless of launch path. If registration fails it logs once and GNOME re-asks every time. Gate 7 must register the equivalent `bloody_stoop` app ID (a new ID is fine; the mechanism, not the string, is the parity requirement). The UI registers its own ID `io.github.kingpinisroot.stoop` for `GlobalShortcuts` (`shortcut.rs:38`) — same mechanism, different ID, because tokens are per-app-ID.

Supervisor (`session.rs:529-551`): a session ends on kill-latch, portal `Closed` signal, stream/input breakage, or idleness (`IDLE_WITHOUT_CLIENT = 5s`, `IDLE_WITHOUT_REQUEST = 120s`, `session.rs:43-44`). On an **unexpected** end (portal closed / stream broke while still current) it triggers the kill latch with the reason — this is the "do not resurrect with the saved token after the user revoked sharing in GNOME" lock (`session.rs:543-549`). Normal teardown does not trigger it.

Request surface (for the Blood stdio bridge, `docs/STDIO_PROTOCOL.md` §6.6 already names the input methods): `daemon.hello/status/reset/wait`, `session.start/stop`, `capture.screenshot`, `input.pointer/key/text/release`, `safety.kill/cancel/confirm`, `desktop.notify` (`session.rs:334-351`). `daemon.status` always reports `"features": {capture, input, "atspi": false, "overlay": false}` (`session.rs:404`).

### 1.2 Restore tokens: path, permissions, naming

`daemon/src/token.rs` (whole file, 33 lines):

- Path: `$XDG_STATE_HOME/stoopd/token-<name>`, falling back to `$HOME/.local/state/stoopd/token-<name>` (`token.rs:8-12`). Note: the **directory is literally `stoopd/`** in the oracle. Gate 7 should use its own state dir (e.g. `bloody-stoop/`) — path is an implementation detail, but the naming scheme below is protocol-relevant because tokens must not cross choices.
- Load: read file, empty = absent (`token.rs:14-16`).
- Store: atomic via temp file `token-<name>.neu` created with mode **`0600`** (`OpenOptionsExt::mode(0o600)`, `create_new`), written, then `rename` over the target (`token.rs:22-28`). `None` removes the file (missing file is Ok). Errors are logged, never fatal (`token.rs:30-32`).
- One-time semantics: "Each token is only valid once; after every start the portal delivers a new one" (`token.rs:1-2`). `renew(name, new, is_right)` stores the new token only if the session was fully right, otherwise stores `None` (deletes) — `session.rs:971-975`.
- Naming by choice (`source.rs:59-66`): `Any → base`, `Monitor(n) → base-monitor-<n>`, `All → base-all`, `Window → None` (never persisted; a window permission would not fit the next window). Bases: `"capture"` (capture-only), `"control"` (input+capture), `"input"` (input-only) (`session.rs:996,1023`).
- Persist modes (`source.rs:68-70`): `Window → PersistMode::DoNot`, everything else → `PersistMode::ExplicitlyRevoked`.

Gate 7 rule: replicate suffix separation exactly. A token saved for "monitor 2" must never be offered for "any screen" — that is precisely the dialog-skip attack `source.rs:57-58` warns about.

### 1.3 Source choice validation (fail-closed `check`)

`Choice::new(monitor, window)` (`source.rs:46-55`) rejects: monitor `0` (counted from 1), monitor+window together, unknown words (`"both"`, `-1`, `1.5` all fail deserialization — `source.rs:213-215` test). `check(wanted, shared)` (`source.rs:88-109`) then refuses unless what GNOME shared matches what was asked:

- empty `shared` → refuse ("GNOME did not share a screen");
- `Window`: exactly one stream **and** its `source_type == WINDOW` (unknown type is not enough to capture the whole screen by accident);
- `Monitor(n)`: exactly one stream whose `position` equals the pre-read wanted corner (`wanted` from Mutter DisplayConfig, sorted logical-monitor origins);
- `All`: no stream may be a window; result sorted by desktop position;
- `Any`: truncate to first stream (legacy behavior preserved).

Streams are described by `Shared { node: pipe_wire_node_id, mapping_id, source_type, position, size }` (`source.rs:114-133`). The `mapping_id` later binds EI pointer regions to picture streams (§1.5). Gate 7 shim must surface all five fields from the `Start` response `streams` array — dropping any of them breaks the fail-closed check or the region binding.

Over GDBus these are: `org.freedesktop.portal.ScreenCast` (`CreateSession`, `SelectSources`, `Start`, `OpenPipeWireRemote`) and `org.freedesktop.portal.RemoteDesktop` (`CreateSession`, `SelectDevices`, `Start`, `ConnectToEIS`), each returning a `Request` object handle whose `Response` signal carries the result dictionary; the session object emits `Closed`. (`Closed` handling: `session.rs:910-931`.)

### 1.4 PipeWire capture and the calm window

Stream setup (`capture.rs:494-572`, function `run`):

- Thread named `stoopd-pipewire`, one per stream; all streams live and die together; first frame required within **5 s** or startup fails and already-started streams are stopped (`capture.rs:347-376`).
- Properties: `media.type=Video`, `media.category=Capture`, `media.role=Screen`, `node.dont-fallback=true`, `node.dont-reconnect=true` (never fall back to a webcam) (`capture.rs:501-509`).
- Offered formats — **only formats without DMA-BUF modifiers**, so Mutter delivers MemFd buffers (DMA-BUF is error-prone on NVIDIA without explicit sync, Mutter #5119 — `capture.rs:3-4`): format enum `BGRx` (default), `BGRA`, `RGBx`, `RGBA`; size range `1×1 … 16384×16384` (default `1920×1080`); framerate/max-framerate range `0/1 … 30/1` (`MAX_FPS = 30`, `capture.rs:38,639-685`). Connect flags: `AUTOCONNECT | MAP_BUFFERS | DONT_RECONNECT` (`capture.rs:567`).
- Window streams additionally request `SPA_PARAM_META` / `MetaVideoCrop` with every picture (`wanted_crop`, `capture.rs:629-637`); without a crop meta the frame is dropped — GNOME streams a window in a corner of a screen-sized area and the rest is not the window (`capture.rs:546-550`). The crop (`Cut {x,y,width,height,of}`) is clamped to the stream size and must be non-empty (`capture.rs:160-172`); pixels outside the crop (incl. the alpha < 128 shadow/corner region) must never be clickable (`capture.rs:88-93`).
- Buffer handling: dequeue all, keep only newest; skip empty/`CORRUPTED` chunks; validate `stride >= row` and length before touching bytes; copy rows into a reused spare buffer (second-to-last picture's memory) (`capture.rs:538-612`). Formats map to JPEG color types `BGRx/BGRA → Bgra`, `RGBx/RGBA → Rgba`; anything else is dropped (`capture.rs:582-586`).
- **Calm detection:** a frame is calm relative to its predecessor iff at most **`CALM_PIXELS = 600`** pixels changed (`capture.rs:41,614-626`) — a blinking text cursor alone must not stall every screenshot. `calm_since` carries forward while calm (`capture.rs:601-605`).

Screenshot request (`Screenshot` struct, `session.rs:111-132`): defaults **`calm_ms=120`, `react_ms=400`, `timeout_ms=2000`, `max_pixels=u32::MAX`, `quality=85`, `marks=[]`**. Validation: `max_pixels >= 10_000` and `1 <= quality <= 100` else `-32602` (`session.rs:591-593`).

Settle algorithm (`capture.rs:434-473`, `settle`) — Gate 7 must reproduce this exactly, it is where screenshot correctness lives:

- Without prior input: ready at `(calm_since + calm)` but at least `start + min(GRACE=40ms, calm)` — even a long-calm screen waits a little more than one frame so a just-starting animation (window minimizing) is still noticed (`capture.rs:44,443-446`).
- With prior input (`Acted {started, finished}`): calm counts only from `max(calm_since, start)`; additionally, if nothing changed since input started (`calm_since < acted.started`), ready is pushed to `acted.finished + react` — the reaction timeout starts when input **finishes**, never during it (`capture.rs:447-448`). If a change arrived during input, only the calm wait applies (pinned by oracle tests `a_change_during_input_only_waits_for_calm`, `a_long_input_without_a_change_waits_for_reaction_from_its_end`, `capture.rs:794-831`).
- Hard deadline: `start + timeout(max)`; returns `(view, settled=false)` — the picture comes even if something still moves (`capture.rs:452-459`).
- Marker exclusion: if any `marks` pixel still shows the click marker (§1.7), ready/`likely`/deadline all extend to at least `start + LAG (700ms)` (`capture.rs:51-53,449-452`). Marker test: color `MARKER = [0xB0,0x5C,0xF0]` (channel-swapped for BGRA), tolerance `OFF = 6` per channel, needs `MARKED = 20` matching pixels within `MARKER_REACH = 60` px of the spot (`capture.rs:47-50,191-200`).
- Early encode: at `calm_at − calm/2` (half the calm time) the likely picture is encoded in the background; if the final view is the same `Arc`, the early work is reused, else re-encoded once (`capture.rs:460-466,422-430`). No early encode when a reaction is still pending.

Resize + JPEG (`capture.rs:177-260`): `fit(w,h,max_pixels)` scales by `sqrt(max_pixels/(w·h))`, never enlarges, each side at least 1 (`capture.rs:213-220`). `shrink` is an **area-average** resample with integer weights summing to 256 per output pixel (`shares`, `capture.rs:250-260`) — dropping pixels would tear thin text; solid colors survive exactly. Encoding via `jpeg_encoder` with the frame's color type; response is base64 JPEG + `width/height` (view), `image_width/image_height` (encoded), `calm`, `capture_ms`, `encode_ms` (`session.rs:610-613`). Gate 7 replaces this with pure-Blood `image.resize` + `image.jpeg_encode` (§2.4) — note the resampling kernel differs (Blood `image.resize` is a proper kernel resampler, not the oracle's box average); the contract to preserve is: same aspect, never enlarge, `max_pixels` bound, quality `1..=100`, deterministic. Pixel-exact JPEG equality with the oracle is **not** achievable and must not be promised (see §2.4 caveat).

Multi-stream view: streams side by side left→right, `size()` = summed widths × max height; `spot(x,y)` maps a screenshot pixel to `(stream, fraction_x, fraction_y)` including the `+0.5` center offset and window-crop adjustment (`capture.rs:60-94`). Single-stream view is used as-is without copy (`capture.rs:119-134`).

### 1.5 EI/EIS input: wire client, devices, pointer, keyboard

Transport: the FD from `ConnectToEIS`. The oracle deliberately does **not** use the `reis` Tokio stream (it stalls: no wakeup re-registration after a partial packet — mouse/keyboard missing after 6 of 40 starts); instead a dedicated thread (`stoopd-eis`) polls the socket directly (`input.rs:670-705`). Handshake: `EiHandshaker::new("stoopd", ContextType::Sender)` → on success an `EiEventConverter` takes over (`input.rs:677,691-695`). Gate 7's pure-Blood client must implement the same two phases (handshake, then event stream) — framing/handshake is an explicit Gate 7 test area (§4).

Seat/device model (`input.rs:707-735`, `update`):

- `SeatAdded` → bind capabilities `PointerAbsolute | Button | Scroll | Keyboard` (`input.rs:709-711`).
- `DeviceResumed` with a keymap → keyboard pad + parsed `Keys` (§1.6); with `PointerAbsolute` → pointer pad + regions bound to streams via `mapping_id` (`Streams::areas`, `input.rs:654-667`): strict mode (any choice except `Any`) requires every stream to find its own region or startup fails; non-strict single-stream/single-region pairing is tolerated for older GNOME. Startup waits ≤ **3 s** for pointer+keyboard or a recorded problem (`input.rs:133-139`).
- `KeyboardModifiers` event → current layout group (`s.layout`, `input.rs:728`) — layout switches replace devices wholesale (Mutter behavior), old pads are "retired" (`is_gone`) so no key-up is ever sent to a dead device (`input.rs:744-749`).
- `DevicePaused`/`DeviceRemoved` → forget device; `Disconnected` → thread ends with the reason.

Emulation framing (`input.rs:598-644`): each device `begin` = `start_emulating(serial, sequence++)`, each event flushed with `device.frame(serial, CLOCK_MONOTONIC µs)` — Mutter drops events without a real monotonic timestamp (`input.rs:604-609`). Grip refcounting: `start_emulating` on first user of a pad, `stop_emulating` on last (`input.rs:407-433`); while anyone uses a pad it counts as emulated.

Pointer semantics (`input.rs:142-197,353-359`):

- Coordinates: screenshot pixels → `Spot {stream, x∈[0,1), y∈[0,1)}` (`Parts::at`, `session.rs:803-816`, center-offset `(x+0.5)/w`), then → area pixels clamped to `[0, size−1]` per axis (Mutter silently drops the right/bottom edge) (`input.rs:357`).
- `move_to`: single `motion_absolute`. `click`: move, sleep `HOLD=20ms`, press modifiers (`8ms` apart), then per count: press button (`0x110/0x111/0x112` for left/right/middle, `input.rs:83`), sleep 20ms, release; `DOUBLE_CLICK_GAP=60ms` between counts; trailing 20ms when modifiers were used (`input.rs:147-167,33-34`). Modifiers are dropped (released) after the button in all cases (`_keys` guard) so no program sees button-up without them.
- `drag`: move to start, 20ms, modifiers, button down, 40ms, glide in steps of 8ms (`DRAG_STEP`), step count `clamp(dist/20, 12, 40)` (`DRAG_STEPS`, `input.rs:36-37,559-568`), dwell `DRAG_DWELL=80ms` at target, release, 20ms (`input.rs:170-184`).
- `scroll`: move, 20ms, then `max(|dx|,|dy|)` notches of discrete `120·signum` wheel steps, 12ms apart; request capped at 50 (`session.rs:665-668`, `input.rs:187-197`).
- Guards: clicking a button that is already held is an error ("release it first") — a second press would read as release (`input.rs:332-337`).

Keyboard semantics (`input.rs:199-251`):

- `chord("ctrl+shift+t")`: press each code 8ms apart, sleep 20ms, release all. Single keys like `Enter` same path.
- `hold(chord)`: only **holdable** keys allowed (§1.6 `is_holdable`) — a held letter would auto-repeat uncheckably.
- `release(chord)` / `release_button(at?, button)`: button release optionally glides to `at` first with the button still down, dwell 80ms (`input.rs:254-265`).
- Every action runs under the session `turn` mutex (one input at a time across clients) and races `revoked(client)` (kill latch or cancellation) — biased select, kill wins, in-flight action drops and its `Drop` releases everything it pressed (`session.rs:626-633`, `input.rs:590-596`). On **any** input error, everything held is released and the error text says so ("Everything that was held is released.", `session.rs:635`).

### 1.6 xkbcommon keymap resolution (German layout parity)

The keymap arrives from Mutter as an xkb text dump over an FD in the EI `keymap` event; the oracle parses it with **real xkbcommon** (`Keys::load/parse`, `input.rs:768-804`): `xkb_keymap_new_from_string(TEXT_V1)`, kernel code = XKB raw code − 8, iterate levels 0..2 × layouts × keycodes, level 1 only where the shift mask is required. Two maps are built: `keys: (layout, keysym) → {code, shift}` (level 0 wins) and `symbols: (layout, code, shift) → keysym` (reverse, for guard strokes and held-key names).

`chord()` resolution (`input.rs:807-835`) — the parts Gate 7 must not simplify:

- Trailing `+` means the `plus` key (`"ctrl++"` works); otherwise split at the **last** `+`.
- Multi-char last element of a multi-part chord is lowercased before keysym lookup for single letters: `Ctrl+C` means the C key, not Ctrl+Shift+C (`input.rs:824-827`).
- If the resolved key needs shift **on this layout** and shift is not already in the chord, shift is inserted before it (e.g. `A` → `[SHIFT, 30]`, `ctrl+/` → `[CTRL, SHIFT, 8]` on German).
- Unknown names error out ("cannot be pressed directly on this keyboard layout" / "unknown key") — never a guessed code.

German parity facts (pinned by oracle test `german_shortcuts`, `input.rs:1191-1217`, keymap built with layout `"de"` at `input.rs:1002`): kernel code 21 (`KEY_Y`) carries `z` on German (`ctrl+z → [29, 21]`), `ctrl+v → [29, 47]`, `Enter → [28]`, `super → [125]`, `ctrl+plus → [CTRL, 27]`, `alt+F4 → [56, 62]`, `PageDown → [109]`; hex forms `0xff0d` / `U000D` / `ctrl+0x6a` are **rejected** (`symbol()`, `input.rs:921-950`) because nobody would recognize Enter behind them for the guard. Name aliases: `strg→Control_L`, `option→Alt_L`, `win/windows/meta/cmd→Super_L`, `esc→Escape`, `del→Delete`, `pgup/pgdn`, `arrowup…`, case-insensitive keysym names otherwise.

`strokes(chord, layout, held)` (`input.rs:860-918`) translates a chord **in context of already-held keys** into guard `Stroke`s (`Char/Enter/Back/Word/Delete/Tab/Paste/Hidden/Other`): held Ctrl makes plain `v` a `Paste` and `w` a `Word`; Shift+7 on German is `Char('/')`; `ctrl+shift+u` is `Hidden` (GNOME unicode entry); caps-lock-aware via the shifted symbol; dead keys (`0xfe50..=0xfe93`) and Level3/5 modifiers are `Hidden`. Only the strokes for the newly pressed codes are returned (held ones were checked when pressed) (`input.rs:916-917`).

`is_holdable` (`input.rs:850-856`): modifiers, `space`, arrows, `Home/End/Page_Up/Page_Down`, `F1..F12` — nothing that writes, deletes, or confirms.

Gate 7 decision (see §2.3): keep xkbcommon itself behind the C shim (parse + lookup calls), but keep `chord`/`strokes`/`is_holdable` **policy** (alias table, hex rejection, insertion rules, stroke classification) in pure Blood operating on shim-returned tables. Parsing xkb text by hand in Blood would be a fidelity risk with zero benefit.

### 1.7 Held-key tracker, 30 s failsafe, and approvals (60 s + input lock + `changed`)

**Held tracker** (`Holding`, `input.rs:435-522`): the single place anything stays down between actions. Entries `(Grip, Held, name)` in press order; release walks **in reverse** (like fingers). `hold()` inserts into the list **before** sending the press, so a half-failed press is still released (`input.rs:468-469`). `expire()` arms the failsafe: **`LONGEST_HOLD = 30s`** (`input.rs:41`) with a monotonic counter — a newer hold bumps the counter so an older deadline cannot release a newer hold (`input.rs:509-521`). `close()` (session end / drop) releases everything and seals the tracker: every later press fails with "the session is closing" (`input.rs:483-486,344-348`). `lift()` (§1.7 approvals) releases all and returns the list; a held **mouse button** makes `lift` fail after releasing — a button cannot be "pressed again" without becoming a new click (`input.rs:286-292`).

**Approval flow** (`safety.confirm`, `session.rs:740-792`; notification primitive `confirm.rs:26-62`):

- Requires capture+input session; holds the session `turn` lock for the whole question (all agent input rests — the agent cannot click its own approval away).
- Lifts all held keys first (`input.lift()`), so the human types/clicks on a clean keyboard; held buttons abort with error.
- Before asking: moves the pointer to `at` (if given), waits calm (`120/400/2000ms` wait), snapshots `around(x,y)` = **120×60 px** (60 px half-width, 30 px half-height, `capture.rs:204-209`) at `at` and at `to`.
- Notification via `org.freedesktop.Notifications.Notify`: app `"stoop"`, `actions = ["allow","Allow","deny","Deny"]`, hint `urgency=2` (critical), **no `desktop-entry`** (otherwise GNOME treats the click as an app launch and steals focus from the window below — `confirm.rs:30`), text XML-escaped (`&`/`<`/`>`), expire `-1` (sticky; the 60 s is enforced by the caller, below). Signals subscribed **before** sending so no answer is lost; only `ActionInvoked(id,"allow")` counts as yes; `NotificationClosed` = deny (`confirm.rs:35-48`).
- Timeout: default **`a_minute() = 60_000ms`** (`session.rs:260-262`); on timeout the stop future closes the notification (`CloseNotification`) and the answer is deny (`confirm.rs:57-61`, `session.rs:762-764`).
- After "Allow": waits calm again (pointer must not jump away while the notification still holds the keyboard — it would stick, `session.rs:773-775`), then re-snapshots **up to 3 times**; `changed = any differs(before, now)` where `differs` = >1% of the 120×60 patch differs (`capture.rs:265-267`). The 3 retries absorb pointer drift after the human's click.
- Kill/cancel/session-end during the question takes precedence over any answer (`session.rs:784-785` re-checks `session(client)` after the ask). Held keys are re-pressed **only** on `allowed && !changed`; otherwise they stay up (`session.rs:788-791`). Response: `{allowed, changed, held}`.
- `desktop.notify` (buttonless `show`, replaces previous, empty text removes — `confirm.rs:66-78`) is a separate fire-and-forget path with hint `desktop-entry = io.github.kingpinisroot.stoop` so clicking it fronts the Control Center.

Why `changed` exists: clicking the notification closes open menus etc., so at the target point something else is usually visible after the answer than at the question (`session.rs:737-738`). Approving a click whose target changed underneath is exactly the mis-approval this check prevents.

### 1.8 Clipboard portal: save → offer → paste → restore, and the 0.35 s freeze caveat

Portal surface (`clipboard.rs`, via ashpd `desktop::clipboard`): `RequestClipboard(session)` (before `Start`, §1.1), `SetSelection(session, mime_types)`, `SelectionRead(session, mime) → fd`, `SelectionWrite(session, serial) → fd`, `SelectionWriteDone(session, serial, ok)`; signals `SelectionOwnerChanged(session, {session_is_owner, mime_types})` and `SelectionTransfer(session, mime, serial)` consumed on one ordered stream per session (order matters: Mutter's backup copy is always the first transfer after a new offer — used to recognize the copy, `clipboard.rs:340-377`).

Paste algorithm (`Clipboard::paste`, `clipboard.rs:139-157`):

1. `finish()` — wait out the previous paste's quiet window: **`QUIET_BEFORE_NEXT = 500ms`** after last read, capped at **`MAX_QUIET = 5s`** after paste end (Chromium discards text read before a clipboard change) (`clipboard.rs:35-39,164-174`).
2. `save()` the user's current content: for each offered type containing `/` or a known text alias (`text/plain;charset=utf-8` = `TEXT`, plus `UTF8_STRING`, `text/plain`, `STRING`, `TEXT`), read up to `MAX_BYTES = 64MiB` total within a **2 s** deadline; unreadable types are logged and reported as `lost` (if nothing saved and something was lost → refuse the paste entirely) (`clipboard.rs:246-284`). Mutter eagerly copies 9 types itself (`COPIED_BY_MUTTER`, `clipboard.rs:41-42`) — the `copied` flag waits for that backup before the offer counts as valid.
3. `offer()` the new text under all 5 text aliases, `SetSelection`, wait ≤5s for `SelectionOwnerChanged` with `number >= next && copied` (`clipboard.rs:231-238`).
4. `input.chord(paste_keys)` — default `"ctrl+v"`, terminals `"ctrl+shift+v"` (`session.rs:232-235`; the caller passes `paste_keys` explicitly).
5. Wait ≤1000ms for a successful non-copy read (`delivered`), then `settle()` (drain outstanding transfer requests; browsers read twice, `clipboard.rs:178-188`).
6. Background restore: after **`QUIET_BEFORE_RESTORE = 3s`** of no reads (capped 5s), give the saved content back — unless something new was copied meanwhile, which wins (`clipboard.rs:196-217,320-334`). Empty-saved case clears via a sacrificial `application/x-stoop-empty` offer first (Mutter would otherwise resurrect the last text). Session end / kill restores immediately (500ms budget at close, `session.rs:868-873`).

Read-check path (`Clipboard::text`, `clipboard.rs:121-136`): for a paste **stroke** (`ctrl+v` etc.) the daemon reads the current clipboard text (≤`MAX_CHECKED = 1MiB`, ≤2s) and runs the Hard Guard over it **while holding the clipboard turn lock**, so the checked text cannot be swapped before the keypress (`session.rs:679-686`). Failure to read = blocked, fail-closed.

Guard ordering for text input (`session.rs:697-718`): empty text refused; **any held key/button refuses `input.text`** (the paste chord plus held keys would be a different chord); strokes of `paste_keys` computed; `guard.text(text)` **and** every paste-key stroke checked; only then `clipboard.paste(...)`. Response `{delivered, clipboard_lost}`.

**0.35 s freeze caveat (benchmarked, not folklore):** README performance table — "Pastes while the desktop portal kept freezing for 0.35 s: **480 of 480** correct; with a compiler running on all cores as well, 479 of 480". And: "If a page freezes for more than about half a second during a paste, the next paste can overtake it. The agent sees the result in its next screenshot. `delivered` only means that a program picked up the text, not that it is in the right place." Gate 7 must keep the `QUIET_BEFORE_NEXT`/`settle` sequencing that makes the 0.35 s case pass, and must keep reporting `delivered` honestly (picked-up ≠ correctly placed).

Session-end caveat (README): when a session ends, GNOME keeps only **one** type of the restored content — formatted text degrades to plain text, copied files are lost. Parity: accept and document, do not promise multi-type fidelity across session end.

### 1.9 Kill switch: latch semantics, `/Unlock` delay, and the entry paths

Core latch (`kill.rs`, whole file): `Kill(watch<Option<(reason, Instant)>>)`. `trigger(reason)` is first-wins (`send_if_modified`, logs `KILL SWITCH: {reason}` once) — the only entry point. `reset()` clears it. The daemon stays locked until `daemon.reset`, and `reset` refuses while a session is still closing (`BUSY`, `session.rs:457-464`). `kill_now` triggers and waits ≤3s for the session to really close, returning `{state:"killed", closed, kill_ms}` (`session.rs:411-420`). While latched, every guarded path fails with `KILLED` ("continue with daemon.reset") — checked in `allowed()` (`session.rs:471-476`) and raced in `revoked()` (`session.rs:448-455`).

Verified entry paths into `trigger` (the brief's "4-way" decomposed against the code — all four are real, but they are not all daemon-level):

| # | Path | Evidence |
|---|---|---|
| 1 | RPC `safety.kill` (any client) | `session.rs:337` → `kill_now("safety.kill")` |
| 2 | `SIGUSR1` to the daemon process | `main.rs:102,106` → `kill.trigger("SIGUSR1")`; help text `main.rs:69` |
| 3 | GNOME ends it: portal `Closed` or stream/EIS breakage while session is current (supervisor) | `session.rs:531-549` → `kill.trigger(reason)` |
| 4 | Control Center UI: `Ctrl+K` (`Message::Kill`) → `Stoopd::kill()` → RPC `safety.kill` (process `SIGKILL` fallback if daemon doesn't answer) | `app.rs:1651`, `app.rs:831-841`, `stoopd.rs:114-123` |

Distinct from kill: the floating orb's stop button (`floating::Event::Stop`, `app.rs:1438-1445`) and orb tap-while`Drop` call `safety.cancel` — cancel **closes the session and revokes older connections without latching** (`cancelled` watermark, `session.rs:425-445`), so a new connection can start at once. Conflating cancel with kill in Gate 7 would either over-lock (cancel latching) or under-lock (kill not latching). Keep both, keep them separate. (`kill.rs:3-5` also names a future GlobalShortcuts/evdev watcher as a `trigger` caller — comment only, not implemented in the oracle; Gate 7 must not claim it exists.)

Unlock discipline (UI side): **`HOLD = 1500ms`** (`app.rs:49-51`) — after the last kill press, a click on the same spot does not count as "Unlock" for 1.5 s, so panic multi-clicking cannot unlock by accident. `hold()` sets `unlockable = now + HOLD` (`app.rs:789-793`); `can_unlock()` requires killed state **and** past the deadline (`app.rs:795-797`); orb tap while killed only shows "Unlock it in the stoop window" — it never unlocks (`app.rs:1446`). Daemon-side, unlock is `daemon.reset` after the session is fully closed. Benchmark: kill mid-key-combination 100/100 stopped, keys released typically 1–3ms, 55ms worst (README).

`SIGTERM`/`SIGINT` are **not** kill-latch entries: they break the serve loop, run `kill_now(reason)` for clean close, remove the socket, exit (`main.rs:104-122`).

### 1.10 Floating orb, click marker, GlobalShortcuts (UI/process split)

**Why a separate X11 process:** Wayland lets no program place its own window or keep it on top; XWayland does. The orb is its own process (`stoop-ui orb [x y]`) with `WAYLAND_DISPLAY`/`WAYLAND_SOCKET` removed, `ICED_BACKEND=tiny-skia`, never focused (agent keeps typing), communicates by newline JSON on stdin/stdout (`floating.rs:1-5,173-214`). The window is `override_redirect`, undecorated, transparent, initially invisible (`floating.rs:374-396`); input shape is emptied for the main window (all clicks pass through) and a separate small "handle" window (`REACH=34` disc + optional stop disc, cursor `hand2`) takes the mouse (`floating.rs:446-470` `Place`, `hit_area`/`disc` at `floating.rs:1000+` region). Geometry constants: orb glow `SIZE=164`, text rooms `TEXT=250` each side, window `664×304`, initial margin `88` from screen corner, hold-to-listen `HOLD=250ms`, drag threshold `8px` (`60px` while speaking), answer pill max 3 lines @14px/19px, reveal pace 25ms/char then 9ms/char after 36 chars (`floating.rs:49-87`). Events: `Tap/Stop/Hold/Release/Drag/Dismiss/Moved(x,y)/Unmarked(id)/Gone(why)` (`floating.rs:110-126`); pipe EOF kills the orb process (`looks()`, `floating.rs:399-413`) — dropping the handle hides the orb by ending the process.

**Click marker** (`marker.rs`, lives inside the orb process as a second X11 window): shown **160ms** for clicks (`CLICK`), **400ms** for drags (`DRAG`), one pulse shrink at 70ms (`RING=17px → PULSED=11px`, line `2px`, violet `0xB0_5C_F0` = capture `MARKER`). Window is exactly the ring's bounding shape via SHAPE bounding rectangles, input shape emptied (click-through), `override_redirect`, unmapped between markers, thread sleeps without timers (`marker.rs:1-5,26-39,112-123`). Protocol: parent sends `Target {id, at:(fx,fy), to?, desktop:Area, until:epoch_ms, pulse}`; orb reports `Unmarked(id)` after unmap+`XSync` — the agent must not screenshot before that, and targets whose `until` already passed are never shown (busy machine must not strand a marker in a picture) (`marker.rs:43-57,126-158`). Monitor match is by RandR geometry vs GNOME logical area within 2px/scale — "better none than one in the wrong place" (`marker.rs:170-178`). Off switches: hidden setting or env var trimmed == `"0"` (`is_wanted`, `marker.rs:68-70`). Pixel budget is a correctness constraint: click marker 60..<600 px, drag <600px at scale 1 (else calm detection stalls) — `marker.rs:254-265` test mirrors capture `CALM_PIXELS=600`.

**GlobalShortcuts** (`shortcut.rs`): `GlobalShortcuts.CreateSession` → `BindShortcuts(session, [{id:"orb", description:"Show or hide the orb", preferred_trigger:"LOGO+ALT+o"}], parent, options)` → `Activated(shortcut_id)` signal stream; GNOME remembers per app-ID (needs the registering launcher/desktop file, `shortcut.rs:37-43`). Decline (`Cancelled`) and failure are first-class events (`Event::{Ready,Pressed,Declined,Failed}`, `shortcut.rs:14-22`). The returned `trigger_description` is localized prose ("Drücken Sie \<Alt\>\<Super\>o") — `readable()` extracts `Alt+Super+O` for display only (`shortcut.rs:54-62`). Note the orb toggle shortcut is a **UI convenience, not a kill path** in the oracle (orb Stop → cancel, §1.9); Gate 7 keeps it that way unless Neon decides otherwise.

### 1.11 Hard Guard ordering (the non-bypassable path, oracle form)

`guard.rs` (read in full, 500+ lines): shell-grammar checker over accumulated line state since Enter (`MEMORY=64KiB`), fork-bomb scan, `$()`/backtick/`$VAR` expansion (depth ≤12), wrappers (`sudo`, `env`, `xargs`, `ssh`, …), vital-path rules (`rm -rf` of system/home, `--no-preserve-root`, `chmod -R` on system dirs, `dd of=/dev/…`, mkfs-class erasers, `~/.ssh`/sudoers writes by non-readers, `find -delete/-exec rm` on vital roots). Every input method in the daemon reaches it **before** emission, with no mode flag consulted:

- `input.key` (press/hold): `strokes()` (in held context) → if any `Paste` stroke, read clipboard text and `guard.text()` under the clipboard lock → `guard.stroke()` per stroke → only then `hold`/`chord` (`session.rs:670-692`). `Stay::Release` skips the guard (releasing is always safe).
- `input.text`: held-check → `guard.text(text)` + paste-key strokes → `clipboard.paste` (`session.rs:702-717`).
- Pointer actions carry no text and never touch the guard — correct, they cannot type a command. (Drag-and-drop/middle-click paste into a terminal bypasses any guard by construction; the oracle mitigates by always asking in the planner — README: "always asks". Gate 7 inherits this limit; the shim must not pretend otherwise.)

Error surface: guard refusal → `BLOCKED (-32009)` "Blocked by the hard guard: {why}. The guard cannot be turned off." (`session.rs:724-727`); the in-flight action's held keys are then released (`session.rs:635`).

### 1.12 AT-SPI deliberately OFF

Three independent enforcements: (1) enabling the Cargo feature is a **compile error** (`main.rs:38-39`: "not implemented. On Wayland the positions were wrong and slow to read"); (2) `daemon.status` hardcodes `"atspi": false` (`session.rs:404`); (3) README documents the rejection (positions up to 12px off in GTK4, 90–300ms per window read, Brave needs a special flag) and the product rule "stoop never touches AT-SPI. Apps started with ACCESSIBILITY_ENABLED=0 stay that way." Gate 7: no AT-SPI D-Bus calls, no `atspi` feature flag, status reporting must keep `atspi:false` (or omit the key — never report true).

---

## 2. Host C-FFI & Blood `0.0.26` feasibility (all checks run on this host)

### 2.1 Verified host inventory (`pkg-config`, headers, `ldconfig`, `dpkg` — this session)

| Library | `pkg-config --modversion` | Dev headers on disk | Runtime `.so` | Verdict |
|---|---|---|---|---|
| `libpipewire-0.3` | `1.6.2` | ✅ `/usr/include/pipewire-0.3/pipewire/pipewire.h`, `stream.h` (`dpkg libpipewire-0.3-dev 1.6.2-1ubuntu1.3`) | `libpipewire-0.3.so.0` | usable now |
| `libspa-0.2` | `0.2` | ✅ `/usr/include/spa-0.2/spa/param/video/format-utils.h` | (via pipewire) | usable now |
| `gio-2.0` | `2.88.0` | ✅ `/usr/include/glib-2.0/gio/gio.h`, `gdbusproxy.h`, `gdbusconnection.h`, … (`libglib2.0-dev 2.88.0`) | `libgio-2.0.so.0` | usable now — **all portals via GDBus** |
| `gobject-2.0` / `glib-2.0` | `2.88.0` | ✅ same dev package | — | usable now |
| `xkbcommon` | `1.13.1` | ✅ `/usr/include/xkbcommon/xkbcommon.h` (`libxkbcommon-dev 1.13.1-1`) | `libxkbcommon.so.0` | usable now |
| `x11` | `1.8.13` | ✅ `/usr/include/X11/Xlib.h` (`libx11-dev`) | `libX11.so.6` | usable now (orb/marker) |
| `xext` | `1.3.4` | ✅ (SHAPE lives here) | `libXext.so.6` | usable now |
| `xrandr` | `1.5.4` | ✅ `/usr/include/X11/extensions/Xrandr.h` | `libXrandr.so.2` | usable now |
| `libei-1.0` | ❌ *not found* | ❌ no `libei.h` anywhere under `/usr/include` | ✅ `libei.so.1`, `libeis.so.1` (`dpkg libei1/libeis1 1.5.0-3`) | **dev missing** — see §2.5 |
| `dbus-1` | ❌ *not found* | ❌ (no dev package) | (bus itself runs via GDBus/gio at runtime) | **not needed** — GDBus replaces it |

Link line verified: `pkg-config --libs gio-2.0 libpipewire-0.3 xkbcommon x11 xext xrandr` → `-lgio-2.0 -lgobject-2.0 -lglib-2.0 -lpipewire-0.3 -lxkbcommon -lXrandr -lXext -lX11`. Include paths: `-I/usr/include/pipewire-0.3 -I/usr/include/spa-0.2 -I/usr/include/glib-2.0 -I/usr/lib/x86_64-linux-gnu/glib-2.0/include` (+ xkbcommon/X11 default paths).

Correction to a naive reading of the brief: `gio/gio.h` is **not** at `/usr/include/gio/gio.h`; it is at `/usr/include/glib-2.0/gio/gio.h` (pkg-config `-I/usr/include/glib-2.0`). The shim's `package.blood` `include_dirs` must use the pkg-config paths, not hand-guessed ones.

`apt-cache policy libei-dev` → candidate `1.5.0-3` (`archive.ubuntu.com/ubuntu resolute/main`). Installing it was **not** done (forbidden by this task; also unnecessary per §2.5). If Neon later chooses the libei route, the exact pre-step is `sudo apt install libei-dev` and re-running the §2.1 checks — record it as a Gate 7 entry condition, not a silent assumption.

### 2.2 Blood FFI rules that constrain the shim (`guide/ffi.md`, toolchain `v0.0.26`)

Source: `/home/leon211/.blood/toolchains/v0.0.26/share/guide/ffi.md` (read in full). Gate 7-relevant rules:

- `extern service`, `@export`/`@c_fn`, `std.os.Libc` need `ffi: Ffi { symbols: [...] }` in the package manifest (exact names or trailing `*`; `Libc` alone: `Ffi {}`). External FFI deps (even indirect) additionally need `Dep { allow_ffi: true }` on the consumer side, or a root `Grant`. Callbacks need `allow_callbacks: [...]`. **Precedent already in this repo:** `packages/gui/package.blood` declares `Dep { name: "ui", source: .Blood, allow_ffi: true, allow_callbacks: ["blood_ui_live_relayout_cb"] }` — Gate 7's desktop member follows the same shape for its own shim dep, so `main`/tests can `provide` the shim service without a manifest `ffi` block on the root package.
- C build via `Ffi.{common,linux,...}` `Link`s: `c_sources`, `include_dirs`, `c_flags`, `libs`, `lib_dirs`, `ld_flags`. Native `ld_flags` allow `-pthread`, `-Wl,-rpath,<dir>`, `-L<dir>` (no space; in-package or under `/usr/lib`, `/usr/local/lib`). `$ORIGIN` is refused on Linux — the desktop shim links system libs only, so this does not bite.
- `extern service S { fn op(p: T) -> R = "c_symbol" }`: slices pass as `(ptr, size_t)`; flat `@repr(C)` structs pass by pointer (`const`/`mut`/`move` = by-value); scalar out-params via `mut x: T`; `std.ffi.CStr` for NUL-terminated strings (`c"..."` literals); `fails { std.os.Errno }` maps `<0` returns to errno failure. Buffers are freed after last use even if C retained the pointer — keep with `defer keep(v)` to the end of the block. **Design consequence:** the shim must copy frame pixels / keymap text into Blood-owned buffers before returning, never hand Blood a pointer into shim-owned memory that C later reuses (PipeWire ring reuse, §3.3).
- Handles: `@repr(transparent) struct H { priv raw: u64 }`, `NULL` traps — use `Option<H>` for nullable handles (portal proxies, PipeWire streams, xkb maps, X11 windows).
- No mutable globals for cross-call state: pass caller-owned `mut s: S`, or store `std.Storable` state in `std.hot` behind opaque `u64` handles (`try_box_new_shared` for cross-thread). **Design consequence:** PipeWire's `process` callback runs on PipeWire's thread; the shim keeps the frame ring in C and exposes copy-out functions — Blood never touches callback-thread memory directly.
- `@export` needs: non-generic, no `fails`, `needs` only non-`@indirect` extern services. Signal handlers: `@c_fn` with `signal_safe: true` — but Gate 7 does **not** need a hand-rolled handler: `std.sys.Signals` (§2.4) covers `SIGUSR1` in pure Blood, avoiding the `signal_safe` export constraints entirely.
- `@indirect` function-pointer calls need nested `provide { std.Unsafe } { provide { S } { … } }` — avoid in Gate 7's v1 surface; plain direct `extern service` calls suffice for GDBus/PipeWire/xkbcommon/X11.

Existing-repo FFI precedent to mirror: `packages/gui` (currently only `package.blood` + `src/orb.blood` etc. on disk; `ui`/`ui.app`/`ui.tokens` are `.Blood` source deps with `allow_ffi`). Gate 7 adds a **new** member; it must not edit `packages/gui/package.blood` or the root `package.blood` (writable-scope rule for the *builder* phase is Neon's call, but this blueprint designs it that way: §3.1).

### 2.3 What goes in C vs Blood (boundary rule)

C shim owns exactly three things that are unsafe or verbose to express in Blood and have no policy content:

1. **GDBus portal bridge** — `GDBusProxy`/`GDBusConnection` call + signal-subscription plumbing, `GVariant` construction/parsing for the fixed portal dictionaries (§1.1, §1.8, §3.3). Policy (which call, which token, what to do with the answer) stays in Blood; C only transports typed values across a narrow function-per-call surface.
2. **PipeWire frame ring** — stream connect with the §1.4 format pod, `process` callback copying newest frame (+ crop meta, format, stride) into a small ring of Blood-owned bounce buffers; Blood polls/drains. Calm detection, settle timing, resize/JPEG all stay in Blood.
3. **xkbcommon wrapper** — parse keymap text once, answer `(layout, keysym) → code/shift` and `(layout, code, shift) → keysym` lookups, keysym-from-name, utf32 conversions. Table *policy* (§1.6) stays in Blood.

X11 orb/marker helpers (window create/shape/configure, RandR monitor list, event read) also belong in C — they are mechanical X protocol, with geometry/state in Blood/GUI (§3.4). The EI wire client is **pure Blood** (§2.5), reading/writing the portal FD via `std.os` FD I/O — no C needed, and keeping it in Blood keeps the guard-before-emit ordering auditable in one language.

### 2.4 Grep-verified Blood `0.0.26` signatures (`pkg.sig`, `std.sig`)

Toolchain: `blood 0.0.26 (#9278c48e, store vintage #33f2e756)`; sigs at `/home/leon211/.blood/toolchains/v0.0.26/share/skill/{pkg,std}.sig`.

**Pure-Blood image resize + JPEG — EXIST (green light, with one fidelity caveat):**

- `fn image.resize(source: view Image, out_w: u32, out_h: u32) -> Image fails { Error }` (`pkg.sig:7038`)
- `fn image.resize_with_cap(source: view Image, out_w: u32, out_h: u32, max_pixels: u64) -> Image fails { Error }` (`pkg.sig:7039`)
- `fn image.jpeg_encode(source: Image, quality: u32) -> Vec<u8> fails { Error }` (`pkg.sig:6782`) and `image.jpeg_encode_420(...)` (`:6783`) — 4:2:0 chroma option if size matters more than fidelity.
- `struct image.Image { w: u32, h: u32, pixels: Vec<u8> }` (`pkg.sig:7131`) — RGBA8, constructible from PipeWire BGRA/RGBA rows after any channel swap. Note: Blood `Image` has no color-type field (unlike Rust `jpeg_encoder::ColorType::{Bgra,Rgba}`); the shim/Blood pre-swaps BGRA→RGBA so `Image.pixels` is always RGBA.
- Decode side also exists (`image.decode`, `image.jpeg_decode`, …) but Gate 7 only needs encode.

Caveat (must be stated in Gate 7 acceptance): Blood `image.resize` is a kernel resampler; the oracle's `shrink` is a box area-average. Outputs will differ pixel-for-pixel from `stoopd` JPEGs. Preserve the *contract* (aspect, never enlarge — check: does `resize` enlarge if asked? Gate 7 must pre-clamp with its own `fit()` mirroring `capture.rs:213-220` and only call `resize` when shrinking), quality mapping `1..=100` → `quality: u32` directly. Differential tests (§4) compare decoded pixels with tolerance, never bytes.

**Unix sockets / FD passing substrate (`std.sig`):**

- `service std.sys.Unix` with `listen/listen_with_mode/connect/accept/pair/pair_nonblocking/peer` returning `std.os.Fd` (`std.sig:6362-6370`). The Gate 7 daemon socket (`bloody-stoopd.sock`, `0700` dir/`0600` socket parity with oracle `main.rs:125-147`) uses `listen_with_mode`; the EIS FD and PipeWire FD arrive **from the shim** (portal/PipeWire calls return FDs in C) and cross into Blood as `std.os.Fd` via `from_raw`-style adoption in the shim-facing layer — the one place `std.Unsafe` nesting (§2.2) is expected. Flag this in the builder brief: FD adoption is the shim's dirtiest edge; keep it in one small module.

**Signals (`std.sig`) — `SIGUSR1` kill path exists in pure Blood:**

- `enum std.sys.Signal { Int, Term, Hup, Quit, Usr1, Usr2 }` (`std.sig:6239`); `std.os.SIGUSR1 = 10` on Linux (`std.sig:3669`).
- `service std.sys.Signals`: `open(Vec<Signal>) -> SignalWatcher`, `poll_fd`, `try_recv`, `wait(timeout_ns)`, `close` (`std.sig:6245-6251`); `Signals.Live` layer needs `std.sys.Process` (`:6257`); test layer `Signals.Test` with `inject/is_watching/open_count` (`:6261-6268`) — offline kill tests inject `.Usr1` without real signals (§4).
- Consequence: kill path #2 (§1.9) is a Blood `Signals.wait` loop racing the latch — no `@c_fn signal_safe` export needed. `SIGTERM`/`SIGINT` map to `.Term`/`.Int` for clean-close-then-exit parity.

**Not verified / not claimed:** no `dbus` package in `pkg.sig` was relied upon (GDBus-in-C instead); no `xkbcommon` Blood package (C wrapper instead); no `ei`/`reis` Blood package exists in `pkg.sig` (grep for image/ei surfaces found only the `image` package above) — hence §2.5.

### 2.5 EI transport decision: pure-Blood wire client vs `libei-dev`

Evidence base: oracle `input.rs` uses `reis 0.7.1` (`daemon/Cargo.toml:29`, features `input = [ashpd/remote_desktop, ashpd/screencast, ashpd/clipboard, reis, xkbcommon]`, `:18`) — i.e. **stoopd itself implements no libei linking**; it hand-speaks EI over the socket (`follow`, `input.rs:674-705`) with manual poll (Tokio stream avoided, §1.5). Runtime `libei.so.1` exists on this host only because GNOME/Mutter's stack pulls it in; headerless linking against it from Blood would mean hand-declaring `ei_*` prototypes without the header to check against — strictly worse than either option below.

| Axis | A. Pure-Blood EI wire client (recommended) | B. Link `libei` via C shim (`apt install libei-dev`) |
|---|---|---|
| Host change | **None.** Runtime already satisfies GNOME side; Blood implements sender side. | `sudo apt install libei-dev` (candidate `1.5.0-3` verified) — an admin act outside the repo; every future build machine needs it too. |
| Parity with oracle | **Exact architecture parity**: same socket, same handshake→converter phases, same manual poll loop (Blood equivalent: blocking read loop on the FD thread/task). | Different stack than oracle (C libei client vs `reis`); behavior parity must be re-proven, incl. the stall bug the oracle routed around. |
| Guard auditability | Guard→strokes→codes→wire all in Blood, one call chain (§3.2). | C shim sits between guard and wire; ordering still enforceable but crosses FFI on the hottest safety path. |
| Work | Implement EI framing by hand: handshake, seat/device binding, region/keymap receipt, events (`motion_absolute`, `button`, `scroll_discrete`, `keyboard.key`), `frame` timestamps, `start/stop_emulating`. Bounded, testable offline (§4). | Declare ~dozens of `ei_*` externs in shim, handle `ei_*` object lifetimes + event dispatch callbacks (Blood `allow_callbacks` or C-side queue). Less wire code, more FFI surface. |
| Failure modes | Framing bugs possible; mitigated by byte-level offline tests transcribed from EI spec + oracle behavior. | Header/ABI drift across libei versions; callback threading into Blood state. |
| Offline testability | **Fully offline**: fake socketpair + recorded EI byte streams (§4 tests 1–3). | Needs the library present to link tests; wire behavior still hidden behind the lib. |
| Etappe-1 purity | Keeps `packages/desktop` dependency-light (system libs gio/pipewire/xkbcommon/X11 only). | Adds a dev-package precondition to the build matrix. |

**Recommendation: A (pure-Blood EI wire client)**, mirroring `reis`-in-`stoopd` exactly as the brief's parenthetical suggests ("just like Rust `reis` in stoopd"). The EI sender subset Gate 7 needs is small and fixed: handshake as Sender, bind `PointerAbsolute|Button|Scroll|Keyboard`, consume seat/device/region/keymap/modifiers events, emit the five event kinds in §1.5. If EI framing proves unexpectedly large during Gate 7 implementation, B is the documented fallback requiring Neon's `apt` decision — never a silent substitution.

One non-obvious parity item either way: the oracle's EI reader thread + `watch<Seat>` means device replacement (layout change) is asynchronous to input calls; Blood must reproduce "retire old pad, never send key-up to a gone device" (§1.5) with an equivalent seat-snapshot swap, or held keys will stick across layout switches.

---

## 3. `packages/desktop` member design & `HardGuard.Strict` enforcement

### 3.1 Workspace shape (root untouched)

Current on-disk truth (verified): root `package.blood` = `name: "bloody_stoop", entry: "bloody_stoop.main", caps: [.Stdio], test_caps: [.Stdio]`; `workspace.blood` members `[".", "packages/gui"]`, toolchain `0.0.26`; `packages/gui/package.blood` depends on root via `Dep { name: "bloody_stoop", source: .Path { path: "../.." }, caps: [.Stdio] }` plus `.Blood` deps `ui` (`allow_ffi: true`, `allow_callbacks: ["blood_ui_live_relayout_cb"]`), `ui.app` (`allow_ffi: true`), `ui.tokens`, with `test_caps: [.Stdio, .Fs, .Env]` (gui manifest read on disk does **not** declare a `caps:` field — only `test_caps`; the builder must re-check before copying the pattern).

Gate 7 adds a sibling member, mirroring gui's proven shape:

```
workspace.blood            members: [".", "packages/gui", "packages/desktop"]   (append only)
packages/desktop/
  package.blood            name: "bloody_stoop_desktop", entry: "bloody_stoop_desktop.main"
                           deps: [ Dep { name: "bloody_stoop", source: .Path { path: "../.." }, caps: [.Stdio] },
                                   Dep { name: "desktop_shim", source: .Path { path: "shim" }, allow_ffi: true } ]
                           caps: [.Stdio]            (daemon stdio/unix surface; shim provides the rest)
                           test_caps: [.Stdio, .Fs, .Env]
                           ffi: handled inside shim pkg (see §2.2); main/tests provide shim service
```

Hard constraints for the builder phase:

- **Root `package.blood` and `packages/gui/**` are not edited.** The desktop member depends *downward* on root core (`bloody_stoop` services: `HardGuard`, planner/loop types, `Stroke`, `Guard`) exactly as gui does. If a core seam is missing, it is added to core in a separate Neon-approved step — never by reaching into core from desktop via FFI tricks.
- **Workspace membership is the only root-tree edit** (`workspace.blood` members list append). That file is currently untracked (`git status` shows `?? workspace.blood`, `?? packages/`) — Gate 7 builder must not assume committed baseline; coordinate with Neon on commit timing (AGENTS.md: no commits until Gate 4 passes — Gate 7 planning happens under the same discipline unless Neon lifts it).
- Shim lives as its own tiny package under `packages/desktop/shim/` with `c_sources`, `include_dirs` (pkg-config paths from §2.1), `libs: ["gio-2.0", "gobject-2.0", "glib-2.0", "pipewire-0.3", "xkbcommon", "X11", "Xext", "Xrandr"]` (verify exact `libs` spelling against `blood` manifest conventions at implementation time — this blueprint asserts the *libraries*, not uncompiled manifest syntax; the builder compiles a hello-shim first).

Proposed Blood module layout inside `packages/desktop/src/` (names are design, builder may adjust file splits but not responsibilities):

| Module | Responsibility (pure Blood unless noted) |
|---|---|
| `daemon.blood` | Unix-socket JSON-RPC server (oracle `rpc.rs`/`main.rs` parity): peer-uid check, `0700/0600` perms, method dispatch, idle timeouts (5s/120s), `daemon.wait` long-poll |
| `session.blood` | Session state machine, `select/check` validation (§1.3), supervisor + idle close, `turn` lock, `cancelled` watermark, `acted` tracking |
| `portal.blood` | Portal call sequencing over shim (§1.1 order incl. clipboard-before-Start), token load/renew (§1.2), app-ID registration |
| `capture.blood` | Multi-stream `View`, calm/settle (§1.4), `fit` clamp, `image.resize`+`image.jpeg_encode`, marker exclusion, early-encode hook |
| `ei.blood` | Pure-Blood EI wire client (§2.5): handshake, seat/device/region/keymap/modifiers ingestion, event emission, frame timestamps |
| `input.blood` | Pointer/keyboard actions (§1.5 timings), `Holding` tracker + 30s counter failsafe + sealed-close, `lift/press_again` |
| `keys.blood` | xkb table policy (§1.6): alias table, hex rejection, chord resolution, `strokes()`, `is_holdable` — over shim lookup tables |
| `clipboard.blood` | Save/offer/paste/restore state machine (§1.8), quiet windows, transfer answering, `delivered` honesty |
| `confirm.blood` | Notification ask/show (§1.7): subscribe-before-send, 60s timeout→close, `changed` triple-check, lift/re-press discipline |
| `kill.blood` | Latch (`trigger` first-wins), `revoked` racing, `Signals` watcher (`.Usr1`→trigger `"SIGUSR1"`, `.Term/.Int`→clean exit), reset gate |
| `guard_bridge.blood` | The §3.2 call path: every text/key/paste-stroke → `HardGuard.Strict` before any shim/EI emission |
| `orbhost.blood` | Floating-orb + marker host: spawns/supervises the X11 helper process (or in-process X11 via shim — §3.4 decision), `Target`/`Unmarked` protocol, pixel-budget shapes |
| `shim.blood` | `extern service` declarations for the C shim (GDBus, PipeWire ring, xkb, X11 helpers) + FD adoption |

### 3.2 The non-bypassable `HardGuard.Strict` call path (exact ordering)

Core evidence (verified on disk): `src/guard.blood:9-18` —

```blood
pub enum Stroke { Char(str), Enter, Back, Word, Delete, Tab, Paste, Hidden, Other }
pub service HardGuard default HardGuard.Strict {
    fn check_text(mut g: Guard, text: str) -> str;
    fn check_stroke(mut g: Guard, stroke: Stroke) -> str;
}
pub layer HardGuard.Strict: HardGuard {
    fn check_text(mut g: Guard, text: str) -> str { guard_text(mut g,text) }
    fn check_stroke(mut g: Guard, stroke: Stroke) -> str { guard_stroke(mut g,stroke) }
}
```

(`guard_text` at `src/guard.blood:619`, `guard_stroke` at `:630`; return `str` = `""` allow / reason block, per existing core convention — builder confirms error-channel convention against `guard_tests.blood` before wiring.) `HardGuard.Strict` is the **default layer**: a desktop build provides it explicitly and never provides an alternative. There is no config path, access-mode check, or approval result that skips it — same as oracle `guard.rs:1-3` ("even with Full Access and even after a click on Allow").

Mandatory emission ordering in `packages/desktop` (mirrors oracle `session.rs:670-718`):

```
input.text {text, paste_keys}:
  1. session(client) + turn lock + revoked(kill/cancel) race armed
  2. text non-empty?            else -32602
  3. held tracker empty?        else INPUT error listing held names
  4. strokes = keys.strokes(paste_keys, layout, held=[])     // xkb policy, §1.6
  5. HardGuard.check_text(guard, text)  -> blocked? BLOCKED "the guard cannot be turned off"
  6. for s in strokes: HardGuard.check_stroke(guard, s)      // Paste stroke itself is Ok here;
                                                             // the TEXT check in step 5 is the gate
  7. clipboard.paste(text, paste_keys)   // save→offer→chord→delivered (§1.8); chord resolves via keys.chord
  8. on ANY error after step 1: release_all held, append "Everything that was held is released."

input.key {keys, action=press|hold}:
  1. session + turn + revoked race
  2. action=release -> holding.release(keys)   // NO guard (releasing is always safe), no emission guard needed
  3. strokes = input.strokes(keys)             // includes already-held context
  4. if strokes contains Paste:
       (clip_turn held) text = clipboard.text()   // ≤1MiB/≤2s, fail -> BLOCKED
       HardGuard.check_text(guard, text)          // under clipboard lock: checked text cannot swap
  5. for s in strokes: HardGuard.check_stroke(guard, s)
  6. emit: hold(keys) [holdable-check inside] or chord(keys) -> EI

input.pointer (move/click/drag/hold/release/scroll):
  session + turn + revoked race -> EI emission. No guard call (no text can result) — BUT
  modifier presses inside click/drag go through keys.chord resolution only (codes, no strokes check);
  oracle parity: modifiers are keys, yet session.rs click path checks no guard. Keep parity; do not
  invent a pointer guard, do not guard-skip keyboard paths by routing them through pointer code.
```

Structural enforcement (so ordering is not just convention):

- The **only** Blood functions that may call EI emission (`ei.send_*`) or shim input functions are inside `input.blood` action methods, each of which takes a *checked* token: e.g. `emit_chord(codes, proof: CheckedStrokes)` where `CheckedStrokes` is an opaque struct only `guard_bridge` can construct after step 5/6 succeed. Builder may simplify the type trick if Blood's effect system already prevents bypass more-naturally (preferred: make `HardGuard` a `needs` of every emit-capable function and provide **only** `HardGuard.Strict` in `main`; a test layer swap must fail compilation, not just tests). Either way, §4 includes a negative test: a test-only emit path without guard proof must not compile / must block.
- `input.text`/`input.key` handlers live **only** in `guard_bridge.blood`; `session.blood` dispatch calls bridge methods, never `input.blood` directly for text-bearing actions. Grep-auditable: `rg 'ei\\.|shim.*key|emit' packages/desktop/src` in review must show emission sites exclusively behind bridge calls for keyboard paths.
- Approval (`safety.confirm`) never feeds the guard: Allow only lifts the planner's *ask* gate; guard re-runs on the actual emission after approval (oracle: guard has no approval input at all).
- Kill latch outranks guard: `revoked` race is armed before guard checks, and a kill arriving mid-action drops the action (release-all via Drop-equivalent `defer`). In Blood terms: every action body is wrapped so early-exit paths (kill, error, cancel) run `holding.release_all()` — the builder must prove with the §4 cut-off-at-every-step test, not by inspection.

### 3.3 C shim boundary (exact surface)

One shim package, four C files (or one file with four sections — builder's choice, keep the boundary reviewable). All functions are thin transports; **no policy constants live in C** except protocol-mandated strings (portal bus names, interface names, format-pod fields) which §1 already fixes.

**`portal.c` (GDBus bridge)** — bus `org.freedesktop.portal.Desktop`, session bus via `g_bus_get_sync(G_BUS_TYPE_SESSION)`:

- `bs_portal_create_session(iface) -> (session_path, request_path)` — calls `CreateSession(options{handle_token, session_handle_token})`, waits `Response` signal on the request object (with Blood-supplied timeout), returns result dict fields the caller asked for. To keep C policy-free, expose typed helpers per call instead of a generic variant walker where feasible:
  - ScreenCast: `bs_screencast_select_sources(session, sources_mask, multiple, cursor_mode, persist_mode, restore_token?)`, `bs_screencast_start(session) -> streams[] {node_id, mapping_id?, source_type?, position?, size?}, restore_token?`
  - RemoteDesktop: `bs_remotedesktop_select_devices(session, devices_mask, persist_mode, restore_token?)`, `bs_remotedesktop_start(session) -> devices_mask, streams[], restore_token?, clipboard_enabled`, `bs_remotedesktop_connect_to_eis(session) -> fd`
  - `bs_screencast_open_pipewire_remote(session) -> (fd, node_id)` (per stream; node from Start streams)
  - Clipboard: `bs_clipboard_request(session)`, `bs_clipboard_set_selection(session, mime_types[])`, `bs_clipboard_selection_read(session, mime) -> fd`, `bs_clipboard_selection_write(session, serial) -> fd`, `bs_clipboard_selection_write_done(session, serial, ok)`, signal pump: `bs_clipboard_next_event() -> {kind, session_is_owner, mime_types | mime, serial}` (Blood drains; ordering preserved by single-threaded drain = oracle's shared-stream rule)
  - `bs_session_closed_wait(session)` / signal registration for `Closed` (supervisor input)
  - Notifications: `bs_notify_ask(title, body_escaped_by_Blood, actions) -> (id, answer)` — subscribe-before-send must happen in C *before* the `Notify` call within one shim function (the ordering is protocol, not policy); `bs_notify_close(id)`, `bs_notify_show(...)` (buttonless variant with `desktop-entry` hint)
  - GlobalShortcuts: `bs_shortcuts_bind(id, description, preferred_trigger) -> (ready_description | declined)` + `bs_shortcuts_next_activation() -> shortcut_id?`
  - DisplayConfig: `bs_mutter_monitor_origins() -> [(x,y)...]` sorted (`GetCurrentState` parse — offsets into the 4-tuple state are layout-sensitive; builder pins them with a recorded-variant unit test in C or Blood-side fixture)
- App-ID registration: `bs_register_app(app_id)` (`g_dbus_proxy`… actually `org.freedesktop.portal` host registration is via `XDG_CURRENT_DESKTOP`/desktop-file + `g_desktop_app_info`… — **builder must verify the exact GDBus mechanism against ashpd's `register_host_app` behavior before coding; do not invent). Fallback parity behavior if registration is unavailable: log once, tokens simply never persist (oracle `session.rs:1115-1116`).
- Every portal call returns an error string or None; Blood maps `Cancelled` response code → "Permission was denied" (oracle `session.rs:1146-1148` ashpd mapping). Timeouts: Blood supplies per-call timeout; C blocks in `g_main_loop`/`g_dbus_proxy_call_sync` with that timeout. **Threading rule:** portal calls are synchronous from Blood's session-setup task; clipboard/notification signal draining happens on Blood's terms via the pump functions (C `g_main_context_iteration` with timeout 0) — no C threads calling into Blood.

**`pipewire.c` (frame ring)**:

- `bs_pw_connect(fd, node_id, is_window)`, `bs_pw_disconnect()`, `bs_pw_latest() -> {seq, w, h, format(BGRA|RGBA), stride, crop?, pixels_copy}` — `process` callback keeps only newest buffer (dequeue-all-keep-newest, `capture.rs:541-544`), validates chunk (non-empty, not `CORRUPTED`, stride/length — `capture.rs:579-592` rules ported as C checks), copies rows for crop region into a double buffer; Blood copy-out swaps BGRA→RGBA during/after copy (Blood-side swap keeps one code path for multi-stream compositing, `capture.rs:128-130` parity).
- Format pod built in C with §1.4 fields verbatim (enum `BGRx,BGRA,RGBx,RGBA` default `BGRx`; size `1..16384` default `1920×1080`; fps `0/1..30/1`; flags `AUTOCONNECT|MAP_BUFFERS|DONT_RECONNECT`; props `node.dont-fallback/dont-reconnect=true`). Window crop-meta request (`SPA_PARAM_META`/`MetaVideoCrop`) in C (`capture.rs:629-637`); missing crop on window stream → frame dropped in C, counted, surfaced to Blood as diagnostic.
- Sequence numbers: every accepted frame bumps `seq`; Blood's calm logic compares pixel buffers itself (§1.4) — C must not pre-judge calm (600px rule is Blood policy).

**`xkb.c` (wrapper)**:

- `bs_xkb_parse(keymap_text_bytes) -> handle`, `bs_xkb_lookup(handle, layout, keysym) -> (code, needs_shift) | none`, `bs_xkb_reverse(handle, layout, code, shift) -> keysym | none`, `bs_xkb_keysym_from_name(name_cstr) -> keysym`, `bs_xkb_utf32_to_keysym(cp) -> keysym`, `bs_xkb_keysym_get_name(keysym) -> str`, `bs_xkb_key_char(keysym) -> codepoint|none`, `bs_xkb_num_layouts(handle)`, `bs_xkb_min/max_keycode`, `bs_xkb_levels_for_key`, `bs_xkb_mods_for_level`, `bs_xkb_syms_by_level` — i.e. expose enough for Blood `keys.blood` to rebuild the two §1.6 tables itself (level-0-first, shift-mask rule) rather than baking table policy into C. Simpler acceptable alternative: C builds both tables and hands Blood static arrays; Blood still owns alias/hex/chord/strokes policy. Builder picks one; the §4 German tests pin whichever is chosen.
- Ownership: handle freed by `bs_xkb_free`; keymap text copied from EI FD in Blood, passed as bytes (`keep` rule §2.2).

**`x11.c` (orb/marker helpers)** — used by §3.4:

- `bs_x11_connect()`, `bs_x11_disconnect()`, `bs_x11_monitors() -> [(x,y,w,h,primary)]` (RandR), `bs_x11_make_window(w,h,override_redirect) -> xid`, `bs_x11_shape_input(xid, rects[])` (empty = click-through), `bs_x11_shape_bounding(xid, rects[])`, `bs_x11_configure(xid,x,y,w,h,above?)`, `bs_x11_map/unmap/sync`, `bs_x11_next_event(timeout_ms) -> {kind, detail, root_x, root_y, event_x, event_y} | none` (button press/release/motion), `bs_x11_set_cursor_hand(xid)`.

Explicitly **not** in C: calm/settle math, `fit/shrink` replacement (`image.resize`), guard, clipboard quiet-windows, held tracking, approval state, token naming, EI framing, JSON-RPC. If a shim function needs an `if` about policy, it moves to Blood.

### 3.4 `DesktopBackend` plug-in to `packages/gui` and orb/marker reuse

Verified gui surface: `packages/gui/src/orb.blood` (namespace `bloody_stoop_gui`) provides `Mood` (9 variants incl. `Locked`, `Acting`, `Asking`, `Paused`), `OrbState` (`new/set_mood/set_still/set_calm/set_loudness/tick/is_moving/...`), `paint_orb(o, ctx, t)` canvas painter, `orb_hit_test(x,y,cx,cy)`, `mood_spec/title/tone/icon/activity/moves` (`orb.blood:10-254,423`). Core loop prompt already tells the model the orb exists and clicking it stops the agent (`src/loop.blood:66`), and the stdio protocol already emits `run` steps as daemon methods (`input.pointer/key/text/release`, `docs/STDIO_PROTOCOL.md:162,682-734`) — Gate 7's backend is the *executor* of those `run` tuples, not a new planner surface.

Plug-in design (no gui edits — desktop consumes gui, mirroring gui's downward dep on core):

```
packages/gui (bloody_stoop_gui)  -- OrbState/Mood/paint_orb/hit_test (existing, untouched)
        ^
        |  Dep { name: "bloody_stoop_gui", source: .Path { path: "../../gui" } }   (NEW dep in desktop only)
packages/desktop (bloody_stoop_desktop)
  - DesktopBackend service (desktop-internal): open_session(Want)->SessionInfo,
    screenshot(calms)->Shot, pointer/key/text/release (guard-bridged, §3.2),
    confirm(...) , notify(...), kill/cancel/reset, marker(target), orb(consumes gui OrbState)
  - main: daemon socket server (daemon.blood) OR stdio executor mode driving core loop steps;
    provides HardGuard.Strict (core default) + shim services; wires Signals->kill (§2.4)
  - orbhost.blood: owns X11 helper lifecycle; renders via gui paint_orb into the X11 window
    (canvas->pixmap bridge in shim x11.c: copy RGBA buffer, Present/stub via XPutImage + transparent shape)
```

Decisions the builder must implement (each stated here so Gate 7 review can check them off):

1. **Orb process model:** preserve oracle's *separate-process* isolation (crash/hang of rendering must not wedge input; EOF hides orb) but run the helper as a desktop-owned subprocess (`bloody-stoop-desktop orb` mode of the same binary, `WAYLAND_DISPLAY` stripped, newline-JSON protocol with `Look/Event` parity to `floating.rs:91-134`). In-process X11 is acceptable only if the subprocess protocol proves impossible under Blood process APIs — record the deviation if taken. Either way: `OrbState` physics/painting come from `packages/gui/src/orb.blood` (`tick`/`paint_orb`/`mood_spec`); desktop adds only window placement (RandR monitors via shim), input-shape management (main window empty, handle disc `REACH=34` + stop disc), drag/hold/tap classification (`HOLD=250ms`, `DRAG=8/60px`, `floating.rs:61-65`) and answer-pill layout. Blood-red theme: gui `mood_spec` already defines the crimson ramp — reuse, do not fork colors in desktop.
2. **Click marker:** same helper process, second X11 window, oracle constants verbatim (`CLICK=160ms`, `DRAG=400ms`, `PULSE=70ms`, `RING=17→11`, `0xB0_5C_F0`); `Target{id, at, to?, desktop, until, pulse}` + `Unmarked(id)` handshake (§1.10). Desktop backend must await `Unmarked` (bounded by `until`) before returning from the triggering pointer action — screenshots requested with `marks` additionally pass through capture-side exclusion (§1.4). Pixel-budget test (§4) is a Gate 7 exit criterion: marker shapes computed in Blood (port of `shape()`/`ring()` geometry, `marker.rs:183-237`) must stay within oracle bounds at scales `1.0/1.25/1.5/2.0`.
3. **Mood mapping:** desktop session states → gui `Mood`: killed→`Locked`, confirm-open→`Asking`, input-running→`Acting`, idle-with-session→`Idle` (exact map table is builder detail; `Locked` must be reachable and must be the kill-latch display, oracle `app.rs:1546,1577` parity). Orb `Stop` disc → `safety.cancel` (§1.9), orb tap while killed → hint only, never unlock (§1.9 1.5s rule lives in the GUI-facing unlock path: `daemon.reset` gated by `now >= kill_time + 1500ms` in desktop main).
4. **No planner changes:** `DesktopBackend` executes core `run` tuples (`docs/STDIO_PROTOCOL.md` §6.6 shapes) and returns oracle-shaped results (`delivered`, `held`, `input_ms`, screenshot fields §1.4). Planner/loop files stay untouched in Gate 7 v1.

### 3.5 Build/run contract for Gate 7 (builder checklist, AGENTS.md §6 style)

- Serialize Blood builds: `flock /tmp/bloody-stoop-build.lock blood build …` per AGENTS.md §6 (desktop member builds: `blood build bloody_stoop_desktop.main -o target/bloody-stoop-desktop` after `blood load . && blood check && blood test --show-output && blood lint` from repo root — builder confirms workspace-load semantics for the new member with a hello-world shim first).
- No `blood pkg add` (pure-`std` + system libs only); no external Blood deps. Shim C sources compile via manifest `c_sources` (§2.2), system include/lib paths only.
- Runtime precondition (documented, not coded): GNOME session bus + xdg-desktop-portal + Mutter (ScreenCast/RemoteDesktop/Clipboard/Notifications/GlobalShortcuts backends), PipeWire, XWayland (orb/marker). Missing backend → portal error surfaced verbatim, never a fallback to synthetic XTest input (that would bypass the portal permission model entirely).

---

## 4. Test matrix (24 named tests: 18 offline + 6 live smoke checks)

Conventions: offline tests run under `blood test` with fake EI socketpairs, fake portal/shim fixtures, and `std.sys.Signals.Test` injection — no GNOME required. Live checks require a GNOME Wayland session and are run manually/scripted by DeepSeek-style smoke tooling (Neon decides harness home; blueprint fixes the assertions). Oracle test names are cited where Gate 7 ports an oracle test — port the *assertions*, not the Rust.

### 4.1 Offline unit / protocol tests (18)

| # | Test name | Pins (oracle ref) |
|---|---|---|
| 1 | `ei_handshake_sender_completes_and_binds_caps` | Handshake as Sender (`input.rs:677,691-695`) over socketpair fixture; seat binds exactly `PointerAbsolute\|Button\|Scroll\|Keyboard` (`input.rs:709-711`); partial-packet stall regression: feed byte-by-byte, must still complete (oracle stall note `:672-673`) |
| 2 | `ei_frame_timestamps_monotonic_and_emulation_refcount` | `start_emulating` seq++, `frame(CLOCK_MONOTONIC µs)` per event, stop on last grip drop (`input.rs:604-643`) — assert emitted byte frames carry non-decreasing timestamps |
| 3 | `ei_regions_bind_strict_or_fail` | `Streams::areas` matrix ported (`input.rs:1172-1188` oracle test): strict fails on missing/None mapping; non-strict single↔single tolerated; multi-region non-strict fails |
| 4 | `keys_german_chord_codes` | Port of `german_shortcuts` (`input.rs:1191-1217`) against real xkbcommon `"de"` keymap via shim: `ctrl+v→[29,47]`, `ctrl+z→[29,21]`, `Enter→[28]`, `super→[125]`, `ctrl+plus→[29,27]`, `A→[42,30]`, `ctrl+/→[29,42,8]`, `alt+F4→[56,62]` |
| 5 | `keys_rejects_hex_and_unknown_names` | `0xff0d`, `U000D`, `ctrl+0x6a`, `ctrl+quatsch`, `""` all error (`input.rs:921-950,1198-1216`); aliases `strg/option/win/esc/del/pgdn/arrowup` resolve |
| 6 | `keys_strokes_for_guard` | Port of `strokes_for_the_guard` (`input.rs:1220-1253`): DE `shift+7→Char('/')`, held-ctrl `v→Paste`, held-ctrl `w→Word`, `ctrl+shift+u→Hidden`, `r+m→[Char r, Char m]`; held-context rule (`input.rs:916-917`) |
| 7 | `keys_holdable_whitelist` | Port of `only_keys_that_write_nothing_can_be_held` (`input.rs:1149-1169`): letters/`Enter`/`BackSpace`/`Tab`/`Escape` refused for hold; modifiers/arrows/`F5`/`space` allowed; zero EI bytes emitted on refusal |
| 8 | `capture_fit_never_enlarges` | Port of `fits_into_the_limit_without_enlarging` (`capture.rs:714-720`): `(1920,1080,1600×900)→(1600,900)`, `(1280,720,1600×900)` unchanged, `(3440,1440)→(1855,776)` |
| 9 | `capture_resize_solid_color_and_jpeg_header` | Solid-color frames survive `image.resize` exactly (oracle `shrinking_averages_the_covered_area` invariant `:730-732`, kernel differs → assert decoded-pixel equality with tolerance for gradients, exact for solids); JPEG magic `FF D8`, dims = fit dims, quality bounds enforced (`session.rs:591-593`: `max_pixels<10000` / quality outside `1..100` refused) |
| 10 | `capture_calm_pixels_threshold` | Port of `small_changes_count_as_calm` (`capture.rs:703-712`): 600 changed px = calm, 601 = not; length change = not calm |
| 11 | `capture_settle_timing_matrix` | Ports of `waits_until_picture_is_calm`, `a_change_during_input_only_waits_for_calm`, `a_long_input_without_a_change_waits_for_reaction_from_its_end`, `a_change_after_input_restarts_the_calm_period`, `a_calm_screen_only_waits_for_the_next_frame` (`capture.rs:760-867`) with fake frame clocks (paused-time equivalents): grace 40ms, react-from-finish, timeout→`settled=false`, early-encode reuse-on-same-frame |
| 12 | `capture_marker_exclusion_and_differs` | Port of `the_marker_is_never_in_the_picture` + `notices_a_changed_target` (`capture.rs:737-757,870-916`): BGR±6 tolerance, 20px/60px reach, LAG 700ms extension, `differs` >1% on 120×60 patch (40px cursor wiggle = no diff) |
| 13 | `held_releases_on_error_cutoff_everywhere` | Port of `an_action_cut_off_anywhere_leaves_nothing_down` (`input.rs:1066-1077`): cancel a drag at every 5ms step 0..600 → every press matched by release; `Action` drop semantics (`input.rs:590-596`) |
| 14 | `held_failsafe_30s_counter` | Port of failsafe segment of `what_is_held_goes_up_in_every_case` (`input.rs:1098-1105`): hold ctrl, advance 29s, hold shift, advance 2s → both still held; advance past newest deadline → both released reverse-order; sealed-close refuses new holds (`input.rs:1113-1124`) |
| 15 | `held_lift_for_approval` | Port of `a_question_lifts_the_keys_and_only_a_yes_presses_them_again` (`input.rs:1128-1146`): lift releases keys; `press_again` only on yes; held button → lift error + released; close-during-lift → press_again error, nothing held |
| 16 | `confirm_timeout_changed_and_kill_precedence` | Ports of `a_question_gets_free_keys_and_only_a_yes_presses_them_again` (`session.rs:1330-1362`): 60s-default timeout → `allowed=false` + notification closed; `changed=true` (patch differs >1%) → keys stay up; kill-mid-question → error, keys never re-pressed; button-held → question refused |
| 17 | `guard_blocks_before_ei_emit` | §3.2 negative proof: type `sudo rm -rf /` char-by-char via `input.key` (DE slash = shift+7 two-step, oracle `session.rs:1313-1321` scenario) → `BLOCKED` at the `/` stroke, **zero EI key bytes** emitted, held shift released; `input.text` of `rm -rf /` blocked at `check_text`; paste-stroke with hostile clipboard (`rm -rf ~` read under lock) blocked; approval-Allow + guard-blocked still blocked (approval is not a guard input); emit-without-proof does not compile or is refused (structural test per §3.2) |
| 18 | `kill_latch_cancel_watermark_and_unlock_delay` | Ports: latch first-wins + stays locked until reset (`kill.rs`, `rpc.rs:228-272` scenarios); `Signals.Test.inject(.Usr1)` → trigger `"SIGUSR1"` (no real signal); cancel revokes old clients without latching (`session.rs:425-445`); supervisor unexpected-end locks (`session.rs:543-549` fake-stream break); reset refused while closing (`BUSY`); **1.5s unlock gate**: reset/unlock attempted <1500ms after kill refused, ≥1500ms accepted (`app.rs:49-51,789-797`); AT-SPI check: status surface reports `atspi=false` and no AT-SPI bus names appear in shim sources (grep gate) |

Clipboard offline coverage note: full paste sequencing needs a portal; offline, test the Blood state machine against a fake shim (§1.8 quiet windows `500ms/3s/5s`, `finish()` gating, empty-restore sacrificial offer, `lost`-types refusal when nothing saved). Live correctness is smoke check S4 below. Do not fake-pass this by testing only the shim.

### 4.2 Live GNOME Wayland smoke checklist (6 checks, manual/scripted)

Run on a real GNOME Wayland session (XWayland present). Each check lists the observable pass condition; record portal responses/screenshots as evidence (Neon gate discipline).

| # | Check | Pass condition |
|---|---|---|
| S1 | `smoke_portal_dialogs_and_tokens` | With no saved token: ScreenCast/RemoteDesktop dialogs appear with correct source (monitor pick → `Monitor(n)` honored; window pick → exactly one window). Second start with saved token: no dialog, same source. Wrong-monitor pick in dialog → refused, no stream (fail-closed `check`, §1.3). Tokens on disk `0600`, correct per-choice names (§1.2). |
| S2 | `smoke_capture_calm_and_marker` | Screenshot after click settles (`calm=true`) within `timeout_ms`; blinking cursor doesn't stall; click marker visible in first screenshot attempt region then absent from delivered picture (`marks` path, §1.4); multi-monitor stitch + `spot()` clicks land on the intended monitor. |
| S3 | `smoke_input_timing_german` | DE layout: `ctrl+z`/`ctrl+v`, umlauts via keys, `shift+7`→`/` in terminal all correct; drag across monitors moves window; double-click gap works; held `ctrl`+click chords work; **no key stuck after each** (screenshot + `held` empty). |
| S4 | `smoke_clipboard_paste_restore_freeze` | Paste into editor/terminal (incl. `ctrl+shift+v` terminal variant): user's previous clipboard restored after ~3s quiet; new-copy-during-paste wins over restore; induced 0.35s portal freeze paste still delivered correctly (oracle benchmark §1.8); `delivered`/`clipboard_lost` reported truthfully. |
| S5 | `smoke_approval_kill_orb` | Critical action → notification Allow/Deny, no focus theft, input locked during ask; Deny & 60s-timeout deny; target-changed-under-approval → `changed=true` abort; `Super+Alt+O` toggles orb; orb Stop cancels run; **kill mid-drag** (`safety.kill`, then real `SIGUSR1` to daemon pid) → input stops, nothing held, daemon locked, unlock refused <1.5s then accepted via reset. |
| S6 | `smoke_session_end_locks` | End sharing from GNOME side mid-session (portal revoke / close shared window) → daemon latches killed, saved token does **not** resurrect on next start without fresh dialog (§1.1 supervisor rule); clean `session.stop` afterwards does not latch. |

### 4.3 Gate 7 exit criteria (proposed, Neon confirms)

- All 18 offline tests pass under `blood test` (flock-serialized per AGENTS.md §6); S1–S6 recorded with evidence.
- Auditor grep gates: (a) EI/shim emission sites for keyboard paths only behind `guard_bridge` (§3.2); (b) no `atspi` references except the explicit `false` status; (c) no `HardGuard` alternative layer provided anywhere in `packages/desktop`; (d) portal FD/`CStr`/buffer `keep` discipline spot-checked in shim (§2.2).
- Differential spot-check vs oracle on recorded inputs: screenshot *contract* (dims/calm semantics) and input *effects* (final screen state) match; JPEG bytes explicitly not compared (§2.4 caveat).

---

## 5. Risks, open builder verifications & explicit non-goals

1. **EI wire framing is the largest unknown** (§2.5 option A). Mitigation: tests 1–3 first, byte fixtures before live GNOME. Fallback B (`libei-dev`, candidate verified) needs Neon's apt decision — flag at Gate 7 kickoff, not mid-implementation.
2. **GDBus `GVariant` shapes** for `Start` responses/`streams` and Mutter `GetCurrentState` tuple offsets (§3.3) are version-shaped. Builder pins with recorded fixtures; a GNOME upgrade changing portal dicts must fail loudly (missing field → refuse session), never default-accept.
3. **App-ID registration over GDBus** (§3.3) is the one shim item this blueprint could not verify from `guide/ffi.md` alone — verify against ashpd `register_host_app` semantics before coding; worst case tokens never persist (oracle-documented degradation), correctness unaffected.
4. **Blood `image.resize` kernel ≠ oracle box average** (§2.4). Acceptance is contract-level (dims, aspect, solids exact, gradients within tolerance). If Neon requires byte-parity JPEGs, the box-average `shrink` must be ported to pure Blood instead — small, known algorithm (`capture.rs:222-260`), decide before builder starts resize work.
5. **FD adoption across FFI** (EIS/PipeWire FDs → `std.os.Fd`, §2.4) needs the `std.Unsafe` nesting pattern proven in a hello-shim spike before session code is written.
6. **Two-thread timing** (EI reader, PipeWire callback vs Blood tasks): oracle uses watch-channel snapshots; Blood equivalent (snapshot swap + retire) must be spiked early — layout-switch stickiness (§1.6) is the canary test.
7. **Non-goals for Gate 7:** AT-SPI (permanently off, §1.12), X11/XTest synthetic fallback input, DMA-BUF formats (MemFd only, §1.4), evdev/GlobalShortcuts-as-kill-path (oracle comment only, §1.9), byte-identical JPEGs, multi-type clipboard fidelity across session end (§1.8 GNOME limit), any edit to root core planner/guard semantics (desktop consumes `HardGuard.Strict` as-is).

## Appendix A — Evidence index (files read, this task)

Oracle (read-only): `daemon/src/session.rs` (full), `capture.rs` (full+tests), `input.rs` (full+tests), `clipboard.rs` (full), `confirm.rs` (full), `kill.rs` (full), `source.rs` (full), `token.rs` (full), `guard.rs` (head+structure), `main.rs` (full); `ui/src/floating.rs` (full incl. `Place`), `marker.rs` (full), `shortcut.rs` (full); targeted `ui/src/app.rs` (kill/unlock/HOLD lines), `ui/src/stoopd.rs` (kill RPC), `daemon/Cargo.toml` (reis/ashpd/pipewire versions), `README.md` (benchmark + caveat lines).

Host/toolchain (read-only): `pkg-config --modversion/--cflags/--libs` for `libpipewire-0.3 libspa-0.2 gio-2.0 xkbcommon x11 xext xrandr libei-1.0 dbus-1`; header existence under `/usr/include/{pipewire-0.3,spa-0.2,glib-2.0,xkbcommon,X11}`; `ldconfig -p`; `dpkg -l`; `apt-cache policy libei-dev libpipewire-0.3-dev`; Blood `0.0.26` `guide/ffi.md` (full), `pkg.sig` image section, `std.sig` Signals/Unix/Signal sections.

Target repo (read-only except this file): `package.blood`, `workspace.blood`, `packages/gui/package.blood`, `packages/gui/src/orb.blood` (API grep), `src/guard.blood:1-120,619-630` region, `src/loop.blood` orb line, `docs/STDIO_PROTOCOL.md` method lines. Baseline `git status` before writing: `M package.blood`, untracked `docs/ETAPPE2_GUI_BLUEPRINT.md`, `docs/ETAPPE2_PROVIDERS_BLUEPRINT.md`, `package.lock`, `packages/`, `workspace.blood` (pre-existing; this task adds exactly one untracked file: this blueprint).





