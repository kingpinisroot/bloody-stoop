# ETAPPE 2c / Gate 7 — Complete Desktop Protocol & Lookup Tables (bloody-stoop)

Programmatically dumped (inline Python, regex/line parsers over the files below; no hand-summarized partial cases).

Sources:
- EI: `/home/leon211/.cargo/registry/src/index.crates.io-1949cf8c6b5b557f/reis-0.7.1` (reis 0.7.1, `LIBEI_VERSION` = "1.6.0") — `src/wire/mod.rs`, `src/wire/arg.rs`, `src/wire/backend.rs`, `src/util.rs`, `src/eiproto_ei.rs`, `src/eiproto_enum.rs`, `src/event.rs`, `src/handshake.rs`
- ashpd 0.14.3: `/home/leon211/.cargo/registry/src/index.crates.io-1949cf8c6b5b557f/ashpd-0.14.3/src/{proxy.rs,registry.rs,desktop/{screencast,remote_desktop,clipboard,global_shortcuts,request,session,notification}.rs}`
- stoop oracle (`b74bb2e`): `/home/leon211/Projects/cua-agent-turbo/daemon/src/{input,session,source,clipboard,confirm,rpc,capture,main}.rs`, `ui/src/{shortcut,floating,marker,orb}.rs`
- `/usr/include/xkbcommon/xkbcommon-keysyms.h`

## 1. EI Wire Protocol (reis 0.7.1 / libei 1.6.0)

### 1.1 Framing header — exact (`src/wire/mod.rs` `Header`, `src/wire/backend.rs`)

| Field | Type | Byte offset | Encoding |
|---|---|---|---|
| `object_id` | `u64` | 0..8 | native-endian (`to_ne_bytes`/`from_ne_bytes`) |
| `length` | `u32` | 8..12 | native-endian; **total message length including the 16-byte header** |
| `opcode` | `u32` | 12..16 | native-endian |

Header is exactly 16 bytes, no padding/alignment between fields. `MAX_MSGLEN = 1024*1024` (1 MiB, `backend.rs`, comment "Matches `max_msglen` in libei"): `length < 16 || length > MAX_MSGLEN` → `ParseError::HeaderLength(length)`. Receiver waits until `buffer.len() >= length`, drains header, parses `length-16` argument bytes, then requires zero leftover bytes else `ParseError::MessageLength(header.length + leftover, header.length)`. Unknown object id → whole message drained, `PendingRequestResult::InvalidObject(id)`. Socket read chunk is 2048 bytes in `Backend::read` (internal buffer only).

Object-id allocation (`backend.rs::Backend::new`): handshake object fixed id `0` (`ei_handshake`, version 1). Client (`client=true`): own `next_id` starts `1`, peer ids start `0xff00_0000_0000_0000`. Server: own starts `0xff00_0000_0000_0000`, peer starts `1`. `new_peer_object` rejects `id < next_peer_id` (client: also rejects server-side `id >= 0xff00_0000_0000_0000`) with `ParseError::InvalidId(id)`; `next_peer_id = id+1`.

### 1.2 Argument wire types (`src/wire/arg.rs` `Arg` / `OwnedArg` — complete)

| Wire arg (`Arg::`) | Rust parse type | Size | Encoding |
|---|---|---|---|
| `Uint32(v)` | `u32` | 4 B | `v.to_ne_bytes()` |
| `Int32(v)` | `i32` | 4 B | `v.to_ne_bytes()` |
| `Uint64(v)` / `NewId(v)` / `Id(v)` | `u64` | 8 B | `v.to_ne_bytes()` (all three identical on wire) |
| `Int64(v)` | `i64` | 8 B | `v.to_ne_bytes()` |
| `Float(v)` | `f32` | 4 B | `v.to_ne_bytes()` (IEEE-754 bits, native endian) |
| `Fd(v)` | `OwnedFd` | 0 B in stream | **Not serialized**: cloned into the FD outbox, sent out-of-band (see 1.3); parser pops front of received-FD queue, empty → `ParseError::NoFd` |
| `String(None)` | `Option<String> = None` | 4 B | single `0u32` (length 0 = null) |
| `String(Some(s))` | `String` / `Option<String>` | 4 + padded(len) | `u32 len = byte_len(s)+1` (includes NUL), then UTF-8 bytes, then one `0x00`, then zero padding to a multiple of 4 bytes (`len % 4` → pad `4-(len%4)`) |

Parse rules: non-nullable `String` over a null → `ParseError::InvalidNull`. Invalid UTF-8 → `ParseError::Utf8`. Short buffer mid-arg → `ParseError::EndOfMessage`. **There is no generic array/vector wire type and no other padding**: scalar args are packed back-to-back with no per-arg alignment (only strings pad, to 4-byte boundary). Enum args travel as `Uint32` (see 1.5).

### 1.3 FD passing — `SCM_RIGHTS` (`src/util.rs::send_with_fds/recv_with_fds`, used from `backend.rs`)

- Transport: Unix stream socket (`std::os::unix::net::UnixStream`), set non-blocking (`set_nonblocking(true)`).
- Send: `rustix::net::sendmsg(socket, iov, SendAncillaryBuffer[ScmRights(fds)], SendFlags::NOSIGNAL)` wrapped in `retry_on_intr`; ancillary buffer sized `cmsg_space!(ScmRights(fds.len()))`. All FDs queued for the flushed byte chunk are attached to that one `sendmsg`.
- Receive: `rustix::net::recvmsg(..., RecvFlags::CMSG_CLOEXEC)` (received FDs close-on-exec), ancillary capacity `ScmRights(MAX_FDS=32)` per recv; decoded `ScmRights` FDs are appended in order to a `VecDeque<OwnedFd>` and consumed FIFO by `Fd` args (`read_fd` pops front).
- Write path: `Backend::request` appends args (FDs diverted to write-FD queue), patches header length in place; `flush_write` sends `VecDeque` slices as 2 `IoSlice`s with the queued FDs, then clears the FD queue. Debug tracing gated on env `REIS_DEBUG` (non-empty).
- Time helper (for serials/timestamps): `now_micros()` = `clock_gettime(Monotonic)` in microseconds.

### 1.4 Interfaces, requests, events — complete (13 interfaces from `eiproto_ei.rs`)

Request wire-arg types are the `wire::Arg::…` sequence in the generated `args` slice; event wire-arg order is the `read_arg()` sequence in the generated `Event::parse` branch; event field Rust types are from the `Event` enum variants. `new_id` args travel as `NewId` (u64), object refs as `Id` (u64) — see events carrying a trailing version `read_arg` (peer-interface construction) in the parse code.

#### `ei_handshake` — version 1, client_side=true

Requests (5):

| opcode | name | Rust params (after `&self`) | wire args in order |
|---:|---|---|---|
| 0 | `handshake_version` | `version: u32` | Uint32 |
| 1 | `finish` | `` | *(none)* |
| 2 | `context_type` | `context_type: super::handshake::ContextType` | Uint32 |
| 3 | `name` | `name: &str` | String |
| 4 | `interface_version` | `name: &str, version: u32` | String, Uint32 |

Events (3):

| opcode | name | variant | `read_arg` order | enum fields (name: type) |
|---:|---|---|---|---|
| 0 | `handshake_version` | `HandshakeVersion` | version | version: u32 |
| 1 | `interface_version` | `InterfaceVersion` | name, version | name: String, version: u32 |
| 2 | `connection` | `Connection` | serial, connection, version | serial: u32, connection: super::connection::Connection |

#### `ei_connection` — version 1, client_side=true

Requests (2):

| opcode | name | Rust params (after `&self`) | wire args in order |
|---:|---|---|---|
| 0 | `sync` | `version: u32` → returns `super::callback::Callback` (new `ei_callback` object) | NewId, Uint32 |
| 1 | `disconnect` | `` | *(none)* |

Events (4):

| opcode | name | variant | `read_arg` order | enum fields (name: type) |
|---:|---|---|---|---|
| 0 | `disconnected` | `Disconnected` | last_serial, reason, explanation | last_serial: u32, reason: super::connection::DisconnectReason, explanation: Option<String> |
| 1 | `seat` | `Seat` | seat, version | seat: super::seat::Seat |
| 2 | `invalid_object` | `InvalidObject` | last_serial, invalid_id | last_serial: u32, invalid_id: u64 |
| 3 | `ping` | `Ping` | ping, version | ping: super::pingpong::Pingpong |

#### `ei_callback` — version 1, client_side=true

Requests (0):

| opcode | name | Rust params (after `&self`) | wire args in order |
|---:|---|---|---|

Events (1):

| opcode | name | variant | `read_arg` order | enum fields (name: type) |
|---:|---|---|---|---|
| 0 | `done` | `Done` | callback_data | callback_data: u64 |

#### `ei_pingpong` — version 1, client_side=true

Requests (1):

| opcode | name | Rust params (after `&self`) | wire args in order |
|---:|---|---|---|
| 0 | `done` | `callback_data: u64` | Uint64 |

Events (0):

| opcode | name | variant | `read_arg` order | enum fields (name: type) |
|---:|---|---|---|---|

#### `ei_seat` — version 2, client_side=true

Requests (3):

| opcode | name | Rust params (after `&self`) | wire args in order |
|---:|---|---|---|
| 0 | `release` | `` | *(none)* |
| 1 | `bind` | `capabilities: u64` | Uint64 |
| 2 | `request_device` | `capabilities: u64` | Uint64 |

Events (5):

| opcode | name | variant | `read_arg` order | enum fields (name: type) |
|---:|---|---|---|---|
| 0 | `destroyed` | `Destroyed` | serial | serial: u32 |
| 1 | `name` | `Name` | name | name: String |
| 2 | `capability` | `Capability` | mask, interface | mask: u64, interface: String |
| 3 | `done` | `done` | *(none)* | *(none)* |
| 4 | `device` | `Device` | device, version | device: super::device::Device |

#### `ei_device` — version 3, client_side=true

Requests (5):

| opcode | name | Rust params (after `&self`) | wire args in order |
|---:|---|---|---|
| 0 | `release` | `` | *(none)* |
| 1 | `start_emulating` | `last_serial: u32, sequence: u32` | Uint32, Uint32 |
| 2 | `stop_emulating` | `last_serial: u32` | Uint32 |
| 3 | `frame` | `last_serial: u32, timestamp: u64` | Uint32, Uint64 |
| 4 | `ready` | `` | *(none)* |

Events (13):

| opcode | name | variant | `read_arg` order | enum fields (name: type) |
|---:|---|---|---|---|
| 0 | `destroyed` | `Destroyed` | serial | serial: u32 |
| 1 | `name` | `Name` | name | name: String |
| 2 | `device_type` | `DeviceType` | device_type | device_type: super::device::DeviceType |
| 3 | `dimensions` | `Dimensions` | width, height | width: u32, height: u32 |
| 4 | `region` | `Region` | offset_x, offset_y, width, hight, scale | offset_x: u32, offset_y: u32, width: u32, hight: u32, scale: f32 |
| 5 | `interface` | `Interface` | object, interface_name, version | object: crate::Object |
| 6 | `done` | `done` | *(none)* | *(none)* |
| 7 | `resumed` | `Resumed` | serial | serial: u32 |
| 8 | `paused` | `Paused` | serial | serial: u32 |
| 9 | `start_emulating` | `StartEmulating` | serial, sequence | serial: u32, sequence: u32 |
| 10 | `stop_emulating` | `StopEmulating` | serial | serial: u32 |
| 11 | `frame` | `Frame` | serial, timestamp | serial: u32, timestamp: u64 |
| 12 | `region_mapping_id` | `RegionMappingId` | mapping_id | mapping_id: String |

#### `ei_pointer` — version 1, client_side=true

Requests (2):

| opcode | name | Rust params (after `&self`) | wire args in order |
|---:|---|---|---|
| 0 | `release` | `` | *(none)* |
| 1 | `motion_relative` | `x: f32, y: f32` | Float, Float |

Events (2):

| opcode | name | variant | `read_arg` order | enum fields (name: type) |
|---:|---|---|---|---|
| 0 | `destroyed` | `Destroyed` | serial | serial: u32 |
| 1 | `motion_relative` | `MotionRelative` | x, y | x: f32, y: f32 |

#### `ei_pointer_absolute` — version 1, client_side=true

Requests (2):

| opcode | name | Rust params (after `&self`) | wire args in order |
|---:|---|---|---|
| 0 | `release` | `` | *(none)* |
| 1 | `motion_absolute` | `x: f32, y: f32` | Float, Float |

Events (2):

| opcode | name | variant | `read_arg` order | enum fields (name: type) |
|---:|---|---|---|---|
| 0 | `destroyed` | `Destroyed` | serial | serial: u32 |
| 1 | `motion_absolute` | `MotionAbsolute` | x, y | x: f32, y: f32 |

#### `ei_scroll` — version 1, client_side=true

Requests (4):

| opcode | name | Rust params (after `&self`) | wire args in order |
|---:|---|---|---|
| 0 | `release` | `` | *(none)* |
| 1 | `scroll` | `x: f32, y: f32` | Float, Float |
| 2 | `scroll_discrete` | `x: i32, y: i32` | Int32, Int32 |
| 3 | `scroll_stop` | `x: u32, y: u32, is_cancel: u32` | Uint32, Uint32, Uint32 |

Events (4):

| opcode | name | variant | `read_arg` order | enum fields (name: type) |
|---:|---|---|---|---|
| 0 | `destroyed` | `Destroyed` | serial | serial: u32 |
| 1 | `scroll` | `Scroll` | x, y | x: f32, y: f32 |
| 2 | `scroll_discrete` | `ScrollDiscrete` | x, y | x: i32, y: i32 |
| 3 | `scroll_stop` | `ScrollStop` | x, y, is_cancel | x: u32, y: u32, is_cancel: u32 |

#### `ei_button` — version 1, client_side=true

Requests (2):

| opcode | name | Rust params (after `&self`) | wire args in order |
|---:|---|---|---|
| 0 | `release` | `` | *(none)* |
| 1 | `button` | `button: u32, state: super::button::ButtonState` | Uint32, Uint32 |

Events (2):

| opcode | name | variant | `read_arg` order | enum fields (name: type) |
|---:|---|---|---|---|
| 0 | `destroyed` | `Destroyed` | serial | serial: u32 |
| 1 | `button` | `Button` | button, state | button: u32, state: super::button::ButtonState |

#### `ei_keyboard` — version 1, client_side=true

Requests (2):

| opcode | name | Rust params (after `&self`) | wire args in order |
|---:|---|---|---|
| 0 | `release` | `` | *(none)* |
| 1 | `key` | `key: u32, state: super::keyboard::KeyState` | Uint32, Uint32 |

Events (4):

| opcode | name | variant | `read_arg` order | enum fields (name: type) |
|---:|---|---|---|---|
| 0 | `destroyed` | `Destroyed` | serial | serial: u32 |
| 1 | `keymap` | `Keymap` | keymap_type, size, keymap | keymap_type: super::keyboard::KeymapType, size: u32, keymap: std::os::unix::io::OwnedFd |
| 2 | `key` | `Key` | key, state | key: u32, state: super::keyboard::KeyState |
| 3 | `modifiers` | `Modifiers` | serial, depressed, locked, latched, group | serial: u32, depressed: u32, locked: u32, latched: u32, group: u32 |

#### `ei_touchscreen` — version 2, client_side=true

Requests (5):

| opcode | name | Rust params (after `&self`) | wire args in order |
|---:|---|---|---|
| 0 | `release` | `` | *(none)* |
| 1 | `down` | `touchid: u32, x: f32, y: f32` | Uint32, Float, Float |
| 2 | `motion` | `touchid: u32, x: f32, y: f32` | Uint32, Float, Float |
| 3 | `up` | `touchid: u32` | Uint32 |
| 4 | `cancel` | `touchid: u32` | Uint32 |

Events (5):

| opcode | name | variant | `read_arg` order | enum fields (name: type) |
|---:|---|---|---|---|
| 0 | `destroyed` | `Destroyed` | serial | serial: u32 |
| 1 | `down` | `Down` | touchid, x, y | touchid: u32, x: f32, y: f32 |
| 2 | `motion` | `Motion` | touchid, x, y | touchid: u32, x: f32, y: f32 |
| 3 | `up` | `Up` | touchid | touchid: u32 |
| 4 | `cancel` | `Cancel` | touchid | touchid: u32 |

#### `ei_text` — version 1, client_side=true

Requests (3):

| opcode | name | Rust params (after `&self`) | wire args in order |
|---:|---|---|---|
| 0 | `release` | `` | *(none)* |
| 1 | `keysym` | `keysym: u32, state: super::keyboard::KeyState` | Uint32, Uint32 |
| 2 | `utf8` | `text: &str` | String |

Events (3):

| opcode | name | variant | `read_arg` order | enum fields (name: type) |
|---:|---|---|---|---|
| 0 | `destroyed` | `Destroyed` | serial | serial: u32 |
| 1 | `keysym` | `Keysym` | keysym, state | keysym: u32, state: super::keyboard::KeyState |
| 2 | `utf8` | `Utf8` | text | text: String |

EI totals: 13 interfaces, 36 requests, 48 events.

### 1.5 Enum / bitmask numeric values — complete

From `src/eiproto_enum.rs` (`pub enum`, explicit discriminants; wire name = string in `enum_name()`):

- **`ContextType`** (wire enum name `?`): `Receiver` = `1` (`"receiver"`) ; `Sender` = `2` (`"sender"`) 
- **`DisconnectReason`** (wire enum name `?`): `Disconnected` = `0` (`"disconnected"`) ; `Error` = `1` (`"error"`) ; `Mode` = `2` (`"mode"`) ; `Protocol` = `3` (`"protocol"`) ; `Value` = `4` (`"value"`) ; `Transport` = `5` (`"transport"`) 
- **`DeviceType`** (wire enum name `?`): `Virtual` = `1` (`"virtual"`) ; `Physical` = `2` (`"physical"`) 
- **`ButtonState`** (wire enum name `?`): `Released` = `0` (`"released"`) ; `Press` = `1` (`"press"`) 
- **`KeyState`** (wire enum name `?`): `Released` = `0` (`"released"`) ; `Press` = `1` (`"press"`) 
- **`KeymapType`** (wire enum name `?`): `Xkb` = `1` (`"xkb"`) 

`DeviceCapability` — **bitmask, not a plain enum** (`src/event.rs`, `#[enumflags2::bitflags] #[repr(u64)] pub enum DeviceCapability`, `X = 1 << n`):

- `Pointer` = `1 << 0` = `1` (`0x1`) — interface `ei::Pointer::NAME`
- `PointerAbsolute` = `1 << 1` = `2` (`0x2`) — interface `ei::PointerAbsolute::NAME`
- `Keyboard` = `1 << 2` = `4` (`0x4`) — interface `ei::Keyboard::NAME`
- `Touch` = `1 << 3` = `8` (`0x8`) — interface `ei::Touchscreen::NAME`
- `Scroll` = `1 << 4` = `16` (`0x10`) — interface `ei::Scroll::NAME`
- `Button` = `1 << 5` = `32` (`0x20`) — interface `ei::Button::NAME`
- `Text` = `1 << 6` = `64` (`0x40`) — interface `ei::Text::NAME`
- `ALL` (union of all flags) = `127` (`0x7f`). Protocol note: on the wire the seat/device capability values are opaque `u64` masks assigned by the EIS implementation (`ei_seat.capability` event: mask `u64`, interface `String`; `ei_device.capability` event) — the constants above are reis's local bit indices (`index()` = trailing zeros), mapped to/from the peer mask via `CapabilityMap`.

### 1.6 Sender handshake sequence (exact)

Server→client first: `ei_handshake` event `handshake_version` (opcode 0, `{version: u32}`) sent immediately on physical connection. Client (`src/handshake.rs::EiHandshaker::handle_event`, on `HandshakeVersion`) then sends, in this exact order:

1. `ei_handshake.handshake_version` (request opcode 0, `Uint32`) — hardcoded `1` in reis (must be ≤ server-announced version; exactly once, must be first client request).
2. `ei_handshake.name` (request opcode 3, `String`) — client name argument.
3. `ei_handshake.context_type` (request opcode 2, `Uint32` enum) — `Sender = 2` for a sender client (`Receiver = 1` default if omitted; at most once, before `finish`).
4. `ei_handshake.interface_version` (request opcode 4, `String, Uint32`) — once per interface, for every interface in reis's table (dumped below); must include `ei_connection` (missing → disconnect at `finish`); must not be sent for `ei_handshake` itself.
5. `ei_handshake.finish` (request opcode 1, no args) — then flush.

Server may send `ei_handshake.interface_version` events (opcode 1, `{name: String, version: u32}`) before the connection event (never for `ei_handshake`). Handshake ends with `ei_handshake.connection` event (opcode 2, destructor, `{serial: u32, connection: new_id+version}`); the `ei_handshake` object (id 0) is destroyed immediately after. Serial is the start of the server sequence; future serials increase monotonically by unspecified amounts.

reis `interfaces()` table (12 entries, in source order; versions are the client-side `Interface::VERSION` from §1.4):

| # | `ei::` type | interface | announced version |
|---:|---|---|---:|
| 0 | `ei::Connection` | `ei_connection` | 1 |
| 1 | `ei::Callback` | `ei_callback` | 1 |
| 2 | `ei::Pingpong` | `ei_pingpong` | 1 |
| 3 | `ei::Seat` | `ei_seat` | 2 |
| 4 | `ei::Device` | `ei_device` | 3 |
| 5 | `ei::Pointer` | `ei_pointer` | 1 |
| 6 | `ei::PointerAbsolute` | `ei_pointer_absolute` | 1 |
| 7 | `ei::Scroll` | `ei_scroll` | 1 |
| 8 | `ei::Button` | `ei_button` | 1 |
| 9 | `ei::Keyboard` | `ei_keyboard` | 1 |
| 10 | `ei::Touchscreen` | `ei_touchscreen` | 2 |
| 11 | `ei::Text` | `ei_text` | 1 |

## 2. GDBus / XDG Portal & Mutter Table (ashpd 0.14.3 + stoop daemon usage)

### 2.0 Common portal plumbing (`ashpd/src/proxy.rs`, `desktop/request.rs`, `desktop/session.rs`)

- Portal bus name (`DESKTOP_DESTINATION`): `org.freedesktop.portal.Desktop`; portal object path (`DESKTOP_PATH`): `/org/freedesktop/portal/desktop`. Every `Proxy::new_desktop("<iface>")` below targets that bus+path with the named interface; `new_desktop_with_path` is used for per-request/per-session objects on the same bus.
- Request object path prefix: `/org/freedesktop/portal/desktop/request/<unique-connection-name-with-underscores>/<handle_token>` (`Proxy::unique_name`); Session object path prefix: `/org/freedesktop/portal/desktop/session/<...>/<handle_token>`. `handle_token`/`session_handle_token` options are `HandleToken` strings sent as variant values inside the `a{sv}` (`dict`) options.

`org.freedesktop.portal.Request` (from `desktop/request.rs`):

- `pub enum ResponseError`: Cancelled; Other
- `pub enum ResponseType`: Success = 0; Cancelled = 1; Other = 2
- `Response<T>` zbus signature: `"(ua{sv})"` = `(u, a{sv})` — tuple `(response_code u, results a{sv})`; code `0` = Success/Ok, `1` = Cancelled (user cancelled), `2` = Other. Backend-side `Serialize` writes `(ResponseType, HashMap)` on error (empty dict) and `(Success, response)` on success.
- `Request::close()` aborts the interaction (method `Close` on the Request object; see `close` fn below); the `Response` signal on the Request object ends the interaction. Request has no properties (`CacheProperties::No`).

| Rust fn | params | return |
|---|---|---|
| `response_type` | `self` | `ResponseType` |
| `ok` | `inner: T` | `Self` |
| `cancelled` | `` | `Self` |
| `other` | `` | `Self` |
| `response` | `&self` | `Result<T, Error>` |
| `close` | `&self` | `Result<(), Error>` |

`org.freedesktop.portal.Session` (from `desktop/session.rs`): zbus signature `"o"` (object path). Methods/signals wired in ashpd: `receive_closed()` → signal `Closed` (body `a{sv}` dict), `close()` → method `Close` (no args `&()`). `CreateSessionResponse` is signature `"dict"` (`a{sv}`) with key `session_handle` (`s` string or `o` object path — ashpd accepts both).

Rust→D-Bus type map used in §2.1–2.7 (zbus `Type`/`signature`): `u32`→`u`, `i32`→`i`, `u64`→`t`, `i64`→`x`, `f64`→`d`, `bool`→`b`, `String`/`&str`→`s`, `OwnedFd`→`h`, `ObjectPath`→`o` (`Session<T>` serializes as `o`), `HandleToken`→`s` (inside variant), option structs → `dict` = `a{sv}` (each field a variant; `#[serde(with="as_variant")]`/`optional` wrappers), `Vec<T>`→`aT`, tuple struct → `(...)`. Where ashpd passes `&(session, options)` etc., the wire signature is the tuple of those types in that order (shown per method).

### 2.1 `ScreenCast` — `ashpd/src/desktop/screencast.rs`

- Bus: `org.freedesktop.portal.Desktop`, path: `/org/freedesktop/portal/desktop`, interface(s): `org.freedesktop.portal.ScreenCast`, `org.freedesktop.portal.ScreenCast`
- Bitflags (`bitflags! impl X: u32`, 6 consts):
  - `SourceType` (u32): `MONITOR` = `1` (alias `XDP_OUTPUT_MONITOR`); `WINDOW` = `2` (alias `XDP_OUTPUT_WINDOW`); `VIRTUAL` = `4` (alias `XDP_OUTPUT_VIRTUAL`)
  - `CursorMode` (u32): `HIDDEN` = `1` (alias `XDP_CURSOR_MODE_HIDDEN`); `EMBEDDED` = `2` (alias `XDP_CURSOR_MODE_EMBEDDED`); `METADATA` = `4` (alias `XDP_CURSOR_MODE_METADATA`)
- Structs (incl. zbus signature attr and fields; `pub(crate)`/private response structs included; field types split at top-level commas):
  - `enum PersistMode` (defined in `desktop/mod.rs`, explicit discriminants): `DoNot` = `0` (alias `XDP_PERSIST_MODE_NONE`, `#[default]`); `Application` = `1` (alias `XDP_PERSIST_MODE_TRANSIENT`); `ExplicitlyRevoked` = `2` (alias `XDP_PERSIST_MODE_PERSISTENT`)
  - `struct SelectSourcesOptions` signature `"dict"`: `handle_token: HandleToken` [serde(with = "as_variant", skip_deserializing)]; `types: Option<SourceType>` [serde(default, with = "optional", skip_serializing_if = "Option::is_none")]; `multiple: Option<bool>` [serde(default, with = "optional", skip_serializing_if = "Option::is_none")]; `cursor_mode: Option<CursorMode>` [serde(default, with = "optional", skip_serializing_if = "Option::is_none")]; `restore_token: Option<String>` [serde( with = "optional", skip_serializing_if = "Option::is_none", skip_deserializing )]; `restore_data: Option<(String, u32, OwnedVariant)>` [serde(default, with = "optional", skip_serializing)]; `persist_mode: Option<PersistMode>` [serde(default, with = "optional", skip_serializing_if = "Option::is_none")]
  - `struct StartCastOptions` signature `"dict"`: `handle_token: HandleToken` [serde(with = "as_variant", skip_deserializing)]
  - `struct Streams` signature `"dict"`: `streams: Vec<Stream>` [serde(default, with = "as_variant", skip_serializing_if = "Vec::is_empty")]; `restore_token: Option<String>` [serde(default, with = "optional", skip_serializing_if = "Option::is_none")]; `persist_mode: Option<PersistMode>` [serde(default, with = "optional", skip_serializing_if = "Option::is_none")]; `restore_data: Option<(String, u32, OwnedVariant)>` [serde(default, with = "optional", skip_serializing_if = "Option::is_none")]
  - `struct StreamsBuilder`: `streams: Streams`
  - `struct StreamProperties` signature `"dict"`: `id: Option<String>` [serde(default, with = "optional", skip_serializing_if = "Option::is_none")]; `position: Option<(i32, i32)>` [serde(default, with = "optional", skip_serializing_if = "Option::is_none")]; `size: Option<(i32, i32)>` [serde(default, with = "optional", skip_serializing_if = "Option::is_none")]; `source_type: Option<SourceType>` [serde(default, with = "optional", skip_serializing_if = "Option::is_none")]; `mapping_id: Option<String>` [serde(default, with = "optional", skip_serializing_if = "Option::is_none")]; `pipewire_serial: Option<u64>` [serde( default, with = "optional", skip_serializing_if = "Option::is_none", rename = "pipewire-serial" )]
  - `struct StreamBuilder`: `stream: Stream`
  - `struct SourceType(...)` tuple/newtype: `u32`
  - `struct CursorMode(...)` tuple/newtype: `u32`
  - `struct Stream(...)` tuple/newtype: `u32, StreamProperties`
  - `struct Screencast(...)` tuple/newtype: `Proxy<'static>`

Methods (8; wire name = call-string in body, else nearest preceding PascalCase `#[doc(alias)]`):

| Rust fn | D-Bus name | params | return |
|---|---|---|---|---|
| `new` | `*(constructor)*` | `` | `Result<Self, Error>` |
| `with_connection` | `*(constructor)*` | `connection: zbus::Connection` | `Result<Self, Error>` |
| `create_session` | `CreateSession` | `&self, options: CreateSessionOptions` | `Result<Session<Self>, Error>` |
| `open_pipe_wire_remote` | `OpenPipeWireRemote` | `&self, session: &Session<impl IsScreencastSession>, options: OpenPipeWireRemoteOptions` | `Result<OwnedFd, Error>` |
| `select_sources` | `SelectSources` | `&self, session: &Session<impl IsScreencastSession>, options: SelectSourcesOptions` | `Result<Request<()>, Error>` |
| `start` | `Start` | `&self, session: &Session<impl IsScreencastSession>, identifier: Option<&WindowIdentifier>, options: StartCastOptions` | `Result<Request<Streams>, Error>` |
| `available_cursor_modes` | `AvailableCursorModes` | `&self` | `Result<CursorMode, Error>` |
| `available_source_types` | `AvailableSourceTypes` | `&self` | `Result<SourceType, Error>` |

### 2.2 `RemoteDesktop` — `ashpd/src/desktop/remote_desktop.rs`

- Bus: `org.freedesktop.portal.Desktop`, path: `/org/freedesktop/portal/desktop`, interface(s): `org.freedesktop.portal.RemoteDesktop`, `org.freedesktop.portal.RemoteDesktop`
- Bitflags (`bitflags! impl X: u32`, 3 consts):
  - `DeviceType` (u32): `KEYBOARD` = `1` (alias `XDP_DEVICE_KEYBOARD`); `POINTER` = `2` (alias `XDP_DEVICE_POINTER`); `TOUCHSCREEN` = `4` (alias `XDP_DEVICE_TOUCHSCREEN`)
- Structs (incl. zbus signature attr and fields; `pub(crate)`/private response structs included; field types split at top-level commas):
  - `struct NotifyPointerAxisOptions` signature `"dict"`: `finish: bool` [serde(with = "as_variant")]
  - `struct SelectDevicesOptions` signature `"dict"`: `handle_token: HandleToken` [serde(with = "as_variant")]; `types: Option<DeviceType>` [serde(with = "optional", skip_serializing_if = "Option::is_none")]; `restore_token: Option<String>` [serde(with = "optional", skip_serializing_if = "Option::is_none")]; `persist_mode: Option<PersistMode>` [serde(with = "optional", skip_serializing_if = "Option::is_none")]
  - `struct StartOptions` signature `"dict"`: `handle_token: HandleToken` [serde(with = "as_variant")]
  - `struct SelectedDevices` signature `"dict"`: `devices: DeviceType` [serde(default, with = "as_variant")]; `streams: Vec<Stream>` [serde(default, with = "as_variant")]; `restore_token: Option<String>` [serde(default, with = "optional")]; `clipboard_enabled: Option<bool>` [serde(default, with = "optional")]
  - `struct DeviceType(...)` tuple/newtype: `u32`
  - `struct RemoteDesktop(...)` tuple/newtype: `Proxy<'static>`

Methods (17; wire name = call-string in body, else nearest preceding PascalCase `#[doc(alias)]`):

| Rust fn | D-Bus name | params | return |
|---|---|---|---|---|
| `new` | `*(constructor)*` | `` | `Result<Self, Error>` |
| `with_connection` | `*(constructor)*` | `connection: zbus::Connection` | `Result<Self, Error>` |
| `create_session` | `CreateSession` | `&self, options: CreateSessionOptions` | `Result<Session<Self>, Error>` |
| `select_devices` | `SelectDevices` | `&self, session: &Session<Self>, options: SelectDevicesOptions` | `Result<Request<()>, Error>` |
| `start` | `Start` | `&self, session: &Session<Self>, identifier: Option<&WindowIdentifier>, options: StartOptions` | `Result<Request<SelectedDevices>, Error>` |
| `notify_keyboard_keycode` | `NotifyKeyboardKeycode` | `&self, session: &Session<Self>, keycode: i32, state: KeyState, options: NotifyKeyboardKeycodeOptions` | `Result<(), Error>` |
| `notify_keyboard_keysym` | `NotifyKeyboardKeysym` | `&self, session: &Session<Self>, keysym: i32, state: KeyState, options: NotifyKeyboardKeysymOptions` | `Result<(), Error>` |
| `notify_touch_up` | `NotifyTouchUp` | `&self, session: &Session<Self>, slot: u32, options: NotifyTouchUpOptions` | `Result<(), Error>` |
| `notify_touch_down` | `NotifyTouchDown` | `&self, session: &Session<Self>, stream: u32, slot: u32, x: f64, y: f64, options: NotifyTouchDownOptions` | `Result<(), Error>` |
| `notify_touch_motion` | `NotifyTouchMotion` | `&self, session: &Session<Self>, stream: u32, slot: u32, x: f64, y: f64, options: NotifyTouchMotionOptions` | `Result<(), Error>` |
| `notify_pointer_motion_absolute` | `NotifyPointerMotionAbsolute` | `&self, session: &Session<Self>, stream: u32, x: f64, y: f64, options: NotifyPointerMotionAbsoluteOptions` | `Result<(), Error>` |
| `notify_pointer_motion` | `NotifyPointerMotion` | `&self, session: &Session<Self>, dx: f64, dy: f64, options: NotifyPointerMotionOptions` | `Result<(), Error>` |
| `notify_pointer_button` | `NotifyPointerButton` | `&self, session: &Session<Self>, button: i32, state: KeyState, options: NotifyPointerButtonOptions` | `Result<(), Error>` |
| `notify_pointer_axis_discrete` | `NotifyPointerAxisDiscrete` | `&self, session: &Session<Self>, axis: Axis, steps: i32, options: NotifyPointerAxisDiscreteOptions` | `Result<(), Error>` |
| `notify_pointer_axis` | `NotifyPointerAxis` | `&self, session: &Session<Self>, dx: f64, dy: f64, options: NotifyPointerAxisOptions` | `Result<(), Error>` |
| `connect_to_eis` | `ConnectToEIS` | `&self, session: &Session<Self>, options: ConnectToEISOptions` | `Result<OwnedFd, Error>` |
| `available_device_types` | `AvailableDeviceTypes` | `&self` | `Result<DeviceType, Error>` |

### 2.3 `Clipboard` — `ashpd/src/desktop/clipboard.rs`

- Bus: `org.freedesktop.portal.Desktop`, path: `/org/freedesktop/portal/desktop`, interface(s): `org.freedesktop.portal.Clipboard`, `org.freedesktop.portal.Clipboard`
- Structs (incl. zbus signature attr and fields; `pub(crate)`/private response structs included; field types split at top-level commas):
  - `struct SetSelectionOptions` signature `"dict"`: `mime_types: &'a [&'a str]` [serde(borrow)]
  - `struct RequestClipboardOptions` signature `"dict"`: *(empty struct, no fields)*
  - `struct SelectionOwnerChanged` signature `"dict"`: `mime_types: Vec<String>` [serde(default, with = "as_variant")]; `session_is_owner: Option<bool>` [serde(default, with = "optional")]
  - `struct Clipboard(...)` tuple/newtype: `Proxy<'static>`

Methods (9; wire name = call-string in body, else nearest preceding PascalCase `#[doc(alias)]`):

| Rust fn | D-Bus name | params | return |
|---|---|---|---|
| `new` | `*(constructor)*` | `` | `Result<Self>` |
| `with_connection` | `*(constructor)*` | `connection: zbus::Connection` | `Result<Self>` |
| `request` | `RequestClipboard` | `<T: IsClipboardSession> &self, session: &Session<T>, options: RequestClipboardOptions` | `Result<()>` |
| `set_selection` | `SetSelection` | `<'a, T: IsClipboardSession> &self, session: &Session<T>, options: SetSelectionOptions<'a>` | `Result<()>` |
| `selection_write` | `SelectionWrite` | `<T: IsClipboardSession> &self, session: &Session<T>, serial: u32` | `Result<OwnedFd>` |
| `selection_write_done` | `SelectionWriteDone` | `<T: IsClipboardSession> &self, session: &Session<T>, serial: u32, success: bool` | `Result<()>` |
| `selection_read` | `SelectionRead` | `<T: IsClipboardSession> &self, session: &Session<T>, mime_type: &str` | `Result<OwnedFd>` |
| `receive_selection_owner_changed` | `SelectionOwnerChanged` (signal) | `<T: IsClipboardSession> &self` | `Result<impl Stream<Item = (Session<T>, SelectionOwnerChanged)>>` |
| `receive_selection_transfer` | `SelectionTransfer` (signal) | `<T: IsClipboardSession> &self` | `Result<impl Stream<Item = (Session<T>, String, u32)>>` |
### 2.4 `GlobalShortcuts` — `ashpd/src/desktop/global_shortcuts.rs`

- Bus: `org.freedesktop.portal.Desktop`, path: `/org/freedesktop/portal/desktop`, interface(s): `org.freedesktop.portal.GlobalShortcuts`, `org.freedesktop.portal.GlobalShortcuts`
- Structs (incl. zbus signature attr and fields; `pub(crate)`/private response structs included; field types split at top-level commas):
  - `struct NewShortcutInfo` signature `"dict"`: `description: String` [serde(with = "as_variant")]; `preferred_trigger: Option<String>` [serde(with = "optional", skip_serializing_if = "Option::is_none")]
  - `struct ShortcutInfo` signature `"dict"`: `description: String` [serde(with = "as_variant")]; `trigger_description: String` [serde(with = "as_variant")]
  - `struct BindShortcutsOptions` signature `"dict"`: `handle_token: HandleToken` [serde(with = "as_variant")]
  - `struct BindShortcuts` signature `"dict"`: `shortcuts: Vec<Shortcut>` [serde(default, with = "as_variant")]
  - `struct ConfigureShortcutsOptions` signature `"dict"`: `activation_token: Option<ActivationToken>` [serde(with = "optional", skip_serializing_if = "Option::is_none")]
  - `struct ListShortcutsOptions` signature `"dict"`: `handle_token: HandleToken` [serde(with = "as_variant")]
  - `struct ListShortcuts` signature `"dict"`: `shortcuts: Vec<Shortcut>` [serde(default, with = "as_variant")]
  - `struct NewShortcut(...)` tuple/newtype: `String, NewShortcutInfo`
  - `struct Shortcut(...)` tuple/newtype: `String, ShortcutInfo`
  - `struct Activated(...)` tuple/newtype: `OwnedObjectPath, String, u64, HashMap<String, OwnedVariant>`
  - `struct Deactivated(...)` tuple/newtype: `OwnedObjectPath, String, u64, HashMap<String, OwnedVariant>`
  - `struct ShortcutsChanged(...)` tuple/newtype: `OwnedObjectPath, Vec<Shortcut>`
  - `struct GlobalShortcuts(...)` tuple/newtype: `Proxy<'static>`

Methods (9; wire name = call-string in body, else nearest preceding PascalCase `#[doc(alias)]`):

| Rust fn | D-Bus name | params | return |
|---|---|---|---|---|
| `new` | `*(constructor)*` | `` | `Result<GlobalShortcuts, Error>` |
| `with_connection` | `*(constructor)*` | `connection: zbus::Connection` | `Result<GlobalShortcuts, Error>` |
| `create_session` | `CreateSession` | `&self, options: CreateSessionOptions` | `Result<Session<Self>, Error>` |
| `bind_shortcuts` | `BindShortcuts` | `&self, session: &Session<Self>, shortcuts: &[NewShortcut], identifier: Option<&WindowIdentifier>, options: BindShortcutsOptions` | `Result<Request<BindShortcuts>, Error>` |
| `list_shortcuts` | `ListShortcuts` | `&self, session: &Session<Self>, options: ListShortcutsOptions` | `Result<Request<ListShortcuts>, Error>` |
| `configure_shortcuts` | `ConfigureShortcuts` | `&self, session: &Session<Self>, identifier: Option<&WindowIdentifier>, options: ConfigureShortcutsOptions` | `Result<(), Error>` |
| `receive_activated` | `Activated` | `&self` | `Result<impl Stream<Item = Activated> + use<>, Error>` |
| `receive_deactivated` | `Deactivated` | `&self` | `Result<impl Stream<Item = Deactivated> + use<>, Error>` |
| `receive_shortcuts_changed` | `ShortcutsChanged` | `&self` | `Result<impl Stream<Item = ShortcutsChanged> + use<>, Error>` |

Signal names in code: `Activated`, `Deactivated`, `ShortcutsChanged`

### 2.5 `Notification (portal, ashpd)` — `ashpd/src/desktop/notification.rs`

- Bus: `org.freedesktop.portal.Desktop`, path: `/org/freedesktop/portal/desktop`, interface(s): `org.freedesktop.portal.Notification`, `org.freedesktop.portal.Notification`
- Enums (simple):
  - `Priority`: `Low`; `Normal`; `High`; `Urgent`
- Structs (incl. zbus signature attr and fields; `pub(crate)`/private response structs included; field types split at top-level commas):
  - `struct Notification` signature `"dict"`: `title: String` [serde(with = "as_variant")]; `body: Option<String>` [serde(with = "optional", skip_serializing_if = "Option::is_none")]; `markup_body: Option<String>` [serde(with = "optional", skip_serializing_if = "Option::is_none")]; `icon: Option<Icon>` [serde(with = "optional", skip_serializing_if = "Option::is_none")]; `priority: Option<Priority>` [serde(with = "optional", skip_serializing_if = "Option::is_none")]; `default_action: Option<String>` [serde(with = "optional", skip_serializing_if = "Option::is_none")]; `default_action_target: Option<OwnedVariant>` [serde(with = "optional", skip_serializing_if = "Option::is_none")]; `buttons: Vec<Button>` [serde(with = "as_variant", skip_serializing_if = "Vec::is_empty")]; `category: Option<Category>` [serde(with = "optional", skip_serializing_if = "Option::is_none")]; `display_hint: Vec<DisplayHint>` [serde(with = "as_variant", skip_serializing_if = "Vec::is_empty")]; `sound: Option<OwnedVariant>` [serde(with = "optional", skip_serializing_if = "Option::is_none")]
  - `struct Button` signature `"dict"`: `label: String` [serde(with = "as_variant")]; `action: String` [serde(with = "as_variant")]; `target: Option<OwnedVariant>` [serde(with = "optional", skip_serializing_if = "Option::is_none")]; `purpose: Option<ButtonPurpose>` [serde(with = "optional", skip_serializing_if = "Option::is_none")]
  - `struct SupportedOptions`: `category: Vec<String>` [serde(default, with = "as_variant")]; `button_purpose: Vec<String>` [serde(default, with = "as_variant")]
  - `struct Action(...)` tuple/newtype: `String, String, Vec<OwnedVariant>`
  - `struct NotificationProxy(...)` tuple/newtype: `Proxy<'static>`

Methods (6; wire name = call-string in body, else nearest preceding PascalCase `#[doc(alias)]`):

| Rust fn | D-Bus name | params | return |
|---|---|---|---|---|
| `new` | `*(constructor)*` | `` | `Result<Self, Error>` |
| `with_connection` | `*(constructor)*` | `connection: zbus::Connection` | `Result<Self, Error>` |
| `receive_action_invoked` | `ActionInvoked` | `&self` | `Result<impl Stream<Item = Action>, Error>` |
| `add_notification` | `AddNotification` | `&self, id: &str, notification: Notification` | `Result<(), Error>` |
| `remove_notification` | `RemoveNotification` | `&self, id: &str` | `Result<(), Error>` |
| `supported_options` | `SupportedOptions` | `&self` | `Result<(Vec<Category>, Vec<ButtonPurpose>), Error>` |

Signal names in code: `ActionInvoked`

§2.1–2.5 subtotals (first-pass count; final recount in Verification): 9 flag consts, 4 simple-enum variants, 33 structs, 47 struct fields, 42 portal methods.

### 2.6 `register_host_app` (`org.freedesktop.host.portal.Registry.Register`)

- Interface: `org.freedesktop.host.portal.Registry` on bus `org.freedesktop.portal.Desktop` path `/org/freedesktop/portal/desktop`.
- `RegisterOptions` struct: `#[zbus(signature = "dict")]`, empty (no fields) → wire `a{sv}` empty dict.
- Call: `call_method("Register", &(app_id, options))` → method `Register`, arg tuple `(s, a{sv})` (`AppID` serializes as string). No return value.
- `register_host_app(app_id)`: no-op if `is_sandboxed()`, else creates `RegistryProxy` and registers. Stoop call sites: daemon `APP_ID = "io.github.kingpinisroot.stoopd"` (`session.rs:42`, via `register().await` at session start) and UI shortcut `AppID::try_from(crate::launcher::ID)` (`ui/src/shortcut.rs:38`; `launcher::ID` dumped in §2.8). Errors are logged, not fatal, in daemon (`register()` logs "App ID … is not registered, so GNOME will ask for permission every time").

### 2.7 `org.gnome.Mutter.DisplayConfig.GetCurrentState` (daemon `source.rs::monitors()`)

- `type Id = (String, String, String, String)`
- `type Mode = (String, i32, i32, f64, f64, Vec<f64>, HashMap<String, OwnedVariant>)`
- `type Physical = (Id, Vec<Mode>, HashMap<String, OwnedVariant>)`
- `type Logical = (i32, i32, f64, u32, bool, Vec<Id>, HashMap<String, OwnedVariant>)`
- `type State = (u32, Vec<Physical>, Vec<Logical>, HashMap<String, OwnedVariant>)`

Derived GVariant signatures (computed from the aliases above; `OwnedVariant` values are `a{sv}` entries):
- `Id` → `(ssss)`
- `Mode` → `(siiddada{sv})`
- `Physical` → `((ssss)a(siiddada{sv})a{sv})`
- `Logical` → `(iiduba(ssss)a{sv})`
- `State` → `(ua((ssss)a(siiddada{sv})a{sv})a(iiduba(ssss)a{sv})a{sv})`
- Full `GetCurrentState` reply signature: `(ua((ssss)a(siiddada{sv})a{sv})a(iiduba(ssss)a{sv})a{sv})` (i.e. `(u a(Physical) a(Logical) a{sv})` expanded).

`State` fields by index: [0] `u32`; [1] `Vec<Physical>`; [2] `Vec<Logical>`; [3] `HashMap<String, OwnedVariant>`
`Physical` fields by index: [0] `Id`; [1] `Vec<Mode>`; [2] `HashMap<String, OwnedVariant>`
`Logical` fields by index: [0] `i32`; [1] `i32`; [2] `f64`; [3] `u32`; [4] `bool`; [5] `Vec<Id>`; [6] `HashMap<String, OwnedVariant>`
`Mode` fields by index: [0] `String`; [1] `i32`; [2] `i32`; [3] `f64`; [4] `f64`; [5] `Vec<f64>`; [6] `HashMap<String, OwnedVariant>`
`Id` fields by index: [0] `String`; [1] `String`; [2] `String`; [3] `String`

- Call site (verbatim structure): bus `Connection::session()`, name/interface `"org.gnome.Mutter.DisplayConfig"`, object path `"/org/gnome/Mutter/DisplayConfig"`, method `"GetCurrentState"` with no args (`&()`), reply destructured as `let (_, _, logical, _): State` — daemon uses only index `[2]` (logical monitors), then `monitor.0`/`monitor.1` = Logical `[0]`=x (`i32`), `[1]`=y (`i32`), sorted ascending, 1-based numbering for the user.

### 2.8 `org.freedesktop.Notifications` (daemon `confirm.rs`) + GlobalShortcuts usage (`ui/src/shortcut.rs`)

- `const NAME = "org.freedesktop.Notifications"`
- `const CENTER = "io.github.kingpinisroot.stoop"`
- Bus/object: session bus, interface/name `org.freedesktop.Notifications`, object path `/org/freedesktop/Notifications` (`Proxy::new(&bus, NAME, "/org/freedesktop/Notifications", NAME)`).
- Method `Notify` (called twice, exact arg tuples):
  - ask: `("stoop", 0u32, "", title, text, actions.as_slice(), urgent, 0i32)` → signature `(susssasa{sv}i)` = app_name `s`="stoop", replaces_id `u`=0, app_icon `s`="", summary `s`=title, body `s`=text (XML-escaped `&`/`<`/`>`), actions `as`=["allow","Allow","deny","Deny"], hints `a{sv}`, expire_timeout `i`=0 (never expire). Returns `id: u32`.
  - show: `("stoop", last, "", title, text, [""; 0].as_slice(), hints, -1i32)` → same signature, replaces_id = previous id (0 first time), actions empty, expire_timeout `-1` (server default). Returns `id: u32`, stored in `LAST`.
- Hints (`a{sv}`): ask uses `[("urgency", Variant(2u8))]` (urgency=2 critical, `u` inside variant from `2u8`); show uses `[("desktop-entry", Variant(CENTER))]` (`s`). No `desktop-entry` in ask (deliberate, avoids focus theft).
- Method `CloseNotification`: `server.call::<_,_,()>("CloseNotification", &id)` → arg `(u)` = notification id; called on stop/error in ask, and in show when text empty (with last id) to remove it.
- Signals consumed (subscribed via `receive_all_signals()` **before** `Notify`):
  - `ActionInvoked` → body `(u32, String)` = (id, action_key); matches only its own id; `key == "allow"` → true, anything else (incl. "deny") → false path returns on first own-id action.
  - `NotificationClosed` → body `(u32, u32)` = (id, reason); own id → return false. (Reason value is not inspected by the daemon.)
- Ashpd portal `Notification` interface (`desktop/notification.rs`, distinct from the above freedesktop spec interface): its wire name/structs/enums/methods are dumped in §2.5 `Notification (portal, ashpd)` above; daemon does **not** use it (uses raw `org.freedesktop.Notifications` proxy calls).

GlobalShortcuts usage in stoop UI (`ui/src/shortcut.rs`):
- `const ORB: &str = "orb"` (shortcut id); preferred trigger `"LOGO+ALT+o"`; title `"Show or hide the orb"`.
- Launcher app id line from `ui/src/launcher.rs`: `const ID: &str = "io.github.kingpinisroot.stoop";`
- Flow: `register_host_app(AppID::try_from(launcher::ID))` → `GlobalShortcuts::new()` → `create_session(Default::default())` (options `a{sv}` with handle/session tokens) → `receive_activated()` (signal `Activated`) → `bind_shortcuts(&session, &[NewShortcut::new("orb", "Show or hide the orb").preferred_trigger("LOGO+ALT+o")], None, Default::default())` → `.response()?` (Response code handling §2.0; `ResponseError::Cancelled` → `Event::Declined`). Activated presses filtered by `shortcut_id() == "orb"` → `Event::Pressed`.

Clipboard portal usage in daemon (`clipboard.rs`, method calls on the ashpd `Clipboard` portal):
- `.receive_all_signals(...)`
- `.request(...)`
- `.selection_read(...)`
- `.selection_write(...)`
- `.selection_write_done(...)`
- `.set_selection(...)`
- Session creation / signal subscription lines are in `clipboard.rs` `allow()`/`start()` — see §2.3 Clipboard methods for exact signatures (`RequestClipboard`, `SetSelection`, `SelectionWrite`, `SelectionWriteDone`, `SelectionRead`, signals `SelectionTransfer`/`SelectionOwnerChanged`).

## 3. Keyboard / Keysym / Alias / Holdable / Strokes / Button / Timing Tables (daemon `input.rs` + xkbcommon header)

XKB header keysyms parsed: 2629 `#define XKB_KEY_*` entries from `/usr/include/xkbcommon/xkbcommon-keysyms.h` (comment-example lines excluded). Hex values below are looked up in that header by keysym name (`XKB_KEY_<name>`); `?` would mean absent (none expected).

### 3.1 Timing & motion constants (daemon `input.rs`, top-level `const`s + inline sleeps)

- `HOLD: Duration` = `Duration::from_millis(20)`
- `DOUBLE_CLICK_GAP: Duration` = `Duration::from_millis(60)`
- `DRAG_STEPS: std::ops::RangeInclusive<f64>` = `12.0..=40.0`
- `DRAG_STEP: Duration` = `Duration::from_millis(8)`
- `DRAG_DWELL: Duration` = `Duration::from_millis(80)`
- `LONGEST_HOLD: Duration` = `Duration::from_secs(30)`
- Derived drag steps: `steps = (dx.hypot(dy)/20.0).clamp(DRAG_STEPS.start, DRAG_STEPS.end).round()` (i.e. distance/20 px, clamped 12..=40), one `DRAG_STEP` (8 ms) sleep per glide step.
- Inline sleeps in `input.rs` (all `Duration::from_millis` occurrences outside const defs, with counts):
  - `from_millis(8)` ×3
  - `from_millis(12)` ×1
  - `from_millis(20)` ×1
  - `from_millis(60)` ×1
  - `from_millis(80)` ×1
  - `from_secs(1)` ×1
  - `from_secs(2)` ×1
  - `from_secs(3)` ×1
  - `from_secs(30)` ×1
- EIS-ready timeout in `Input::start`: `timeout(Duration::from_secs(3), ...)` ("GNOME did not provide mouse and keyboard within 3 s"). Scroll: per-notch `120 * signum` wheel delta, 12 ms between notches, count = `max(|dx|,|dy|)`. Chord: 8 ms between key presses, then `HOLD` (20 ms/all). Click: `HOLD` after move, `HOLD` after each press, `DOUBLE_CLICK_GAP` (60 ms) between repeats, final `HOLD` if modifiers. Drag: `HOLD` after move, `HOLD*2` after button press before glide, `DRAG_DWELL` (80 ms) before release.

### 3.2 Linux evdev button codes (`Button::code()`, `input.rs`)

- `Left` → `0x110` (decimal 272)
- `Right` → `0x111` (decimal 273)
- `Middle` → `0x112` (decimal 274)
- `Modifier` enum (click modifiers, `serde(rename_all="lowercase")`): `Ctrl`, `Shift`, `Alt`, `Super` → chord names "ctrl"/"shift"/"alt"/"super". Held-button log name offset: `code - 0x110` (0=left,1=right,2=middle) in test fake.

### 3.3 `symbol()` — every alias entry with exact hex keysym (`input.rs::symbol`, xkb header lookup)

Rules before the alias table: (1) single-character name → `xkb::utf32_to_keysym(char)` directly (so `a`=`0x61`, `A`=`0x41`, `+` handled by chord suffix rule, digits/punct = their Unicode codepoint as keysym); (2) lowercased name starting `0x` or `u` followed by >1 all-hexdigit chars → rejected (`None`, unknown key); (3) otherwise alias-mapped (below) or passed through to `xkb::keysym_from_name(name, KEYSYM_CASE_INSENSITIVE)`, accepted iff raw != 0.

Alias arms (13 arms, 22 alias strings):

| alias string(s) | canonical xkb name passed to `keysym_from_name` | keysym hex (header) |
|---|---|---|---|
| `"ctrl"`, `"control"`, `"strg"` | `Control_L` | `0x00ffe3` |
| `"alt"`, `"option"` | `Alt_L` | `0x00ffe9` |
| `"shift"` | `Shift_L` | `0x00ffe1` |
| `"super"`, `"win"`, `"windows"`, `"meta"`, `"cmd"` | `Super_L` | `0x00ffeb` |
| `"enter"` | `Return` | `0x00ff0d` |
| `"esc"` | `Escape` | `0x00ff1b` |
| `"del"` | `Delete` | `0x00ffff` |
| `"pageup"`, `"pgup"` | `Page_Up` | `0x00ff55` |
| `"pagedown"`, `"pgdn"` | `Page_Down` | `0x00ff56` |
| `"arrowup"` | `Up` | `0x00ff52` |
| `"arrowdown"` | `Down` | `0x00ff54` |
| `"arrowleft"` | `Left` | `0x00ff51` |
| `"arrowright"` | `Right` | `0x00ff53` |

Pass-through (no alias): any other name is looked up case-insensitively in the xkb keymap symbol table (e.g. `Return`, `Tab`, `F5`, `Page_Up`, `space`, `XF86...`); unresolvable → error `unknown key {name:?} in {chord:?}`. Hex for common pass-through names used elsewhere in `input.rs` (all from header):

- `Return` = `0x00ff0d`
- `Escape` = `0x00ff1b`
- `Tab` = `0x00ff09`
- `BackSpace` = `0x00ff08`
- `Delete` = `0x00ffff`
- `space` = `0x000020`
- `Up` = `0x00ff52`
- `Down` = `0x00ff54`
- `Left` = `0x00ff51`
- `Right` = `0x00ff53`
- `Home` = `0x00ff50`
- `End` = `0x00ff57`
- `Page_Up` = `0x00ff55`
- `Page_Down` = `0x00ff56`
- `Insert` = `0x00ff63`
- `KP_Enter` = `0x00ff8d`
- `ISO_Enter` = `0x00fe34`
- `KP_Delete` = `0x00ff9f`
- `KP_Insert` = `0x00ff9e`
- `XF86_Paste` = `?`
- `Control_L` = `0x00ffe3`
- `Control_R` = `0x00ffe4`
- `Shift_L` = `0x00ffe1`
- `Shift_R` = `0x00ffe2`
- `Alt_L` = `0x00ffe9`
- `Alt_R` = `0x00ffea`
- `Meta_L` = `0x00ffe7`
- `Meta_R` = `0x00ffe8`
- `Super_L` = `0x00ffeb`
- `Super_R` = `0x00ffec`
- `Hyper_L` = `0x00ffed`
- `Hyper_R` = `0x00ffee`
- `ISO_Level3_Shift` = `0x00fe03`
- `ISO_Level5_Shift` = `0x00fe11`
- `Mode_switch` = `0x00ff7e`
- `Multi_key` = `0x00ff20`
- `NoSymbol` = `0x000000`

- `F1` = `0x00ffbe`
- `F2` = `0x00ffbf`
- `F3` = `0x00ffc0`
- `F4` = `0x00ffc1`
- `F5` = `0x00ffc2`
- `F6` = `0x00ffc3`
- `F7` = `0x00ffc4`
- `F8` = `0x00ffc5`
- `F9` = `0x00ffc6`
- `F10` = `0x00ffc7`
- `F11` = `0x00ffc8`
- `F12` = `0x00ffc9`

### 3.4 `is_holdable` whitelist — complete (`Keys::is_holdable(code, layout)`, level-0 symbol)

Whitelist arms in source order (symbol must match one; level-0 keysym for the evdev code on the current layout):

| group | keysym names | hex values |
|---|---|---|
| modifiers + space | `Control_L`, `Control_R`, `Shift_L`, `Shift_R`, `Alt_L`, `Alt_R`, `Super_L`, `Super_R`, `space` | `0x00ffe3`, `0x00ffe4`, `0x00ffe1`, `0x00ffe2`, `0x00ffe9`, `0x00ffea`, `0x00ffeb`, `0x00ffec`, `0x000020` |
| navigation | `NoSymbol`, `Up`, `Down`, `Left`, `Right`, `Home`, `End`, `Page_Up`, `Page_Down` | `0x000000`, `0x00ff52`, `0x00ff54`, `0x00ff51`, `0x00ff53`, `0x00ff50`, `0x00ff57`, `0x00ff55`, `0x00ff56` |
| range | `F1..=F12` (`(K::F1.raw()..=K::F12.raw()).contains(&symbol.raw())`) | `0x00ffbe`, `0x00ffbf`, `0x00ffc0`, `0x00ffc1`, `0x00ffc2`, `0x00ffc3`, `0x00ffc4`, `0x00ffc5`, `0x00ffc6`, `0x00ffc7`, `0x00ffc8`, `0x00ffc9` |

Anything else (letters, digits, BackSpace, Delete, Enter, Tab, …) is **not** holdable: `hold()` errors `{name:?} cannot be held. Only modifiers, arrows, space and keys such as Home, PageDown or F5 can` (first offending code). `name()` maps Control/Shift/Alt/Super L/R to "ctrl"/"shift"/"alt"/"super", else `keysym_get_name`.

### 3.5 `strokes()` classification rules — complete (`Keys::strokes(chord, layout, held)`)

Iteration: codes of already-held keys (not in this chord) first, then chord codes in press order; `plain`=level-0 symbol, `typed`=symbol at current shift state. State flags latch as modifier keys are passed. Return is truncated to this chord's own strokes (`split_off(len-codes.len())`) — previously held keys were checked when pressed. Arms in exact source order (first match wins):

| plain-symbol pattern (hex where named) | condition → result |
|---|---|
| `Shift_L`/`Shift_R` (`0x00ffe1`/`0x00ffe2`) | `shift=true` → `Stroke::Other` |
| `Control_L`/`Control_R` (`0x00ffe3`/`0x00ffe4`) | `ctrl=true` → `Stroke::Other` |
| `Alt_L`/`Alt_R`/`Meta_L`/`Meta_R`/`Super_L`/`Super_R`/`Hyper_L`/`Hyper_R` (hex: `0x00ffe9`, `0x00ffea`, `0x00ffe7`, `0x00ffe8`, `0x00ffeb`, `0x00ffec`, `0x00ffed`, `0x00ffee`) | `alt=true` → `Stroke::Other` |
| `ISO_Level3_Shift`/`ISO_Level5_Shift`/`Mode_switch`/`Multi_key` (`0x00fe03`, `0x00fe11`, `0x00ff7e`, `0x00ff20`) | `hidden=true` → `Stroke::Other` |
| `Return`/`KP_Enter`/`ISO_Enter` (`0x00ff0d`, `0x00ff8d`, `0x00fe34`) **with** ctrl||alt||shift | `Stroke::Char('\n')` |
| `Return`/`KP_Enter`/`ISO_Enter` (no modifier) | `Stroke::Enter` |
| `BackSpace` (`0x00ff08`) with ctrl||alt | `Stroke::Word` |
| `w` (0x77) with ctrl | `Stroke::Word` |
| `BackSpace` (plain) | `Stroke::Back` |
| `h` (0x68) with ctrl | `Stroke::Back` |
| `Delete`/`KP_Delete` (`0x00ffff`/`0x00ff9f`) | `Stroke::Delete` |
| `d` (0x64) with ctrl | `Stroke::Delete` |
| `Tab` (`0x00ff09`) with !ctrl && !alt && !shift | `Stroke::Tab` |
| `i` (0x69) with ctrl | `Stroke::Tab` |
| `Insert`/`KP_Insert` (`0x00ff63`/`0x00ff9e`) with shift | `Stroke::Paste` |
| `XF86_Paste` (`?`) | `Stroke::Paste` |
| `v` (0x76) with ctrl | `Stroke::Paste` |
| `u` (0x75) with ctrl && shift | `Stroke::Hidden` (GNOME Unicode-entry prompt) |
| any other key with ctrl||alt | `Stroke::Other` |
| else: `typed.key_char()` is `Some(c)` and `!c.is_control()` | `Stroke::Hidden` if `hidden` latched, else `Stroke::Char(c.to_ascii_lowercase())` (Caps-Lock case folded down for the guard) |
| else: dead key, `(0xfe50..=0xfe93).contains(&typed.raw())` | `Stroke::Hidden` |
| else | `Stroke::Other` |

Dead-key range is exactly `0xfe50..=0xfe93` (inclusive, 68 values). `Stroke` variants consumed by the guard include `Char(char)`, `Enter`, `Back`, `Word`, `Delete`, `Tab`, `Paste`, `Hidden`, `Other`.

`chord()` parsing rules (context for strokes): trailing `+` → key "plus" (`+` literal, mods = rest); else `rsplit_once('+')` splits last component as key; names trimmed, empties dropped; last single-char component with modifiers present is lowercased directly (`Ctrl+C` = C key, not Ctrl+Shift+C); if a key's level-0 entry requires shift, `Shift_L` code is inserted before it (once). Unresolvable symbol on layout → `key {name:?} cannot be pressed directly on this keyboard layout`.

## 4. Daemon JSON-RPC Method, Field & Error-Code Table (`rpc.rs`, `session.rs`, `source.rs`, `capture.rs`, `main.rs`)

Transport (`rpc.rs::serve` + `main.rs::listen`): JSON-RPC 2.0, one JSON object per line over a Unix socket at `$XDG_RUNTIME_DIR/stoopd/daemon.sock` (dir mode `0o700`, owned by uid, socket mode `0o600`; peer uid must equal daemon uid else connection rejected). `MAX_LINE = 1024*1024` bytes: a line hitting the cap without `\n` → error `-32600 "Line too long"` and connection closed. Empty/whitespace lines skipped. Unparseable JSON → `-32700` (serde message). Missing/wrong `jsonrpc` (must be `"2.0"`) or missing `method` → `-32600 "Not a valid JSON-RPC 2.0 request"` (id echoed if present else null). Request without `id` is a notification: executed, never answered. `params` defaults to `null`→`{}` in `args()`; unknown-field params rejected (`deny_unknown_fields` on param structs) as `-32602` with the serde error text. Dispatch order: `daemon.*`/`safety.*` run concurrently (overtake), all other methods run sequentially on one worker in arrival order; non-`desktop.*` methods mark the connection as a session user. Success envelope: `{"jsonrpc":"2.0","id":<id>,"result":<value>}`; error envelope: `{"jsonrpc":"2.0","id":<id>,"error":{"code":<i64>,"message":<string>}}`.

### 4.1 Methods — complete dispatch table (`session.rs::Daemon::handle` + `Client::handle`)

| method | params struct (fields, defaults) | result fields | notes |
|---|---|---|---|
| `daemon.hello` | *(ignored)* — same handler as status | status object (§4.4) | alias of `daemon.status` |
| `daemon.status` | *(ignored)* | status object (§4.4) | state ∈ killed/active/busy/idle |
| `daemon.wait` | `Seen { state: String }` (required, `deny_unknown_fields`) | status object with `state` overwritten to killed/active/idle (never `busy`) | returns immediately if current state != given `state`; ends when connection closes |
| `daemon.reset` | *(ignored)* | `{"state":"idle"}` | clears kill switch; `BUSY -32007 "The session is still closing"` if lifecycle locked; also called implicitly? resets kill |
| `desktop.notify` | `Notice { title: String, text: String }` (both required) | `{}` | does NOT count as session use; shows buttonless notification (confirm::show); feature-gated (capture+input) else `DISABLED` |
| `safety.kill` | *(ignored)* | `{"state":"killed","closed":bool,"kill_ms":number}` | triggers kill, waits ≤3 s for session+ lifecycle release |
| `safety.cancel` | *(ignored)* | `{"stopped":bool,"cancel_ms":number}` | cancels all prior connections (client id > next), closes session without locking daemon |
| `safety.confirm` | `Confirm { title:String, text:String, at:Option<(f64,f64)>, to:Option<(f64,f64)>, timeout_ms:u64 default 60000 }` | `{"allowed":bool,"changed":bool,"held":[string]}` | requires capture+input session; moves pointer to `at` first; lifts held keys during question, re-presses after; `changed` = screenshot region differs before/after (1% rule, capture::differs) |
| `session.start` | `Want { capture:bool, input:bool, monitor:Option<Monitor>, window:bool }` — defaults: capture/input = compile-time features, monitor `None`, window `false`; `deny_unknown_fields` | `{"width":u32|null,"height":u32|null,"monitors":[stream-info],"token_used":string|null,"clipboard":bool,"portal_ms":number,"start_ms":number}` | `Monitor` = number ≥1 (1-based) or `"all"`; window+monitor mutually exclusive; at least one of capture/input must be true; monitor/window need capture. Stream-info (`source.rs::Shared::info`): `{"x":left,"width":w,"height":h,"desktop":{"x":x,"y":y,"width":w,"height":h}|null}` (desktop null for windows) |
| `session.stop` | *(ignored)* | `{"stopped":bool,"close_ms":number}` | cancelled-client guard: client id < cancelled watermark → `CANCELLED` error instead |
| `capture.screenshot` | `Screenshot { calm_ms:u64=120, react_ms:u64=400, timeout_ms:u64=2000, max_pixels:u32=u32::MAX, quality:u8=85, marks:Vec<(f64,f64)>=[] }` | `{"mime":"image/jpeg","data":<base64>,"width":u32,"height":u32,"image_width":u32,"image_height":u32,"calm":bool,"capture_ms":number,"encode_ms":number}` | validation: `max_pixels >= 10000` and `1<=quality<=100` else `-32602` |
| `input.pointer` | `Pointer` (serde tag `action`, lowercase, `deny_unknown_fields`) — variants in §4.2 | `{}` + `input_ms`, optional `held` (§4.3) | see §4.2 |
| `input.key` | `Keys { keys:String (required), action:Stay default press }`, `Stay` ∈ press(default)/hold/release (lowercase) | `{}` + `input_ms`, optional `held` | press runs guard on strokes first; hold checks `is_holdable`; release only releases |
| `input.text` | `Text { text:String (required), paste_keys:String default "ctrl+v" }` | `{"delivered":bool,"clipboard_lost":bool}` + `input_ms`, optional `held` (always empty here — held input is an error) | empty text → `-32602`; any held key/button → `INPUT -32005`; clipboard-set then paste-chord, all guard-checked (text + paste strokes) |
| `input.release` | *(ignored — params not parsed)* | `{"released":bool}` + `input_ms` | releases everything held; `released` = whether anything was held |
| *(any other)* | — | — | `-32601 "Unknown method {method}"` |

### 4.2 `input.pointer` action variants (serde `tag="action"`, all coordinates are shared-image pixels, `f64`)

| action | fields (required unless noted) | defaults / validation |
|---|---|---|
| `move` | `x, y` | — |
| `click` | `x, y`, `button?`, `count?`, `modifiers?` | button=`left`, count=`1` (must be 1..=3 else `-32602 "count must be 1 to 3"`), modifiers=`[]` |
| `drag` | `x, y, to_x, to_y`, `button?`, `modifiers?` | button=`left`, modifiers=`[]` |
| `hold` | `x, y`, `button?` | button=`left`; button stays down until release |
| `release` | `button?`, `at?` | button=`left`; `at: Option<(f64,f64)>` — glide there with button still down first (only if this button is held) |
| `scroll` | `x, y`, `dx?`, `dy?` | dx/dy default `0`; `max(|dx|,|dy|) > 50` → `-32602 "at most 50 wheel clicks at once"` |

Enums: `Button` ∈ `left`(default)/`right`/`middle` (lowercase); `Modifier` ∈ `ctrl`/`shift`/`alt`/`super` (lowercase), list default empty. Coordinates outside the shared view → `-32602 "Point {x},{y} is outside of what is shared ({w}x{h})"`.

### 4.3 Common input result augmentation

Every successful `input.*` result (`session.rs::input`) gets `"input_ms": <ms with 1 decimal>` appended; if anything is held afterwards, `"held": [<name>, ...]` is added (press order; key names via `Keys::name`, buttons as "left button"/"right button"/"middle button"). All `input.*` results start from `{}` except `input.text` (`delivered`/`clipboard_lost`) and `input.release` (`released`). On any input error, everything held is released and the message gets suffix `"Everything that was held is released."` when something was released (via `Error::and`).

### 4.4 `daemon.status` / `daemon.hello` JSON schema (exact, `session.rs::status`)

```json
{
  "protocol": 1,
  "version": "<CARGO_PKG_VERSION of stoopd>",
  "features": { "capture": <bool cfg>, "input": <bool cfg>, "atspi": false, "overlay": false },
  "state": "idle" | "active" | "busy" | "killed",
  "killed_by": <string|null>   // kill reason, null unless killed
}
```

State derivation: `killed` if kill reason present; else `active` if a session is current; else `busy` if lifecycle mutex is locked (setup/teardown in progress); else `idle`. `daemon.wait` returns this object with `state` replaced by killed/active/idle (never busy). Idle timeouts: session closes after 5 s with no session-using client (`IDLE_WITHOUT_CLIENT`), or 120 s without any request (`IDLE_WITHOUT_REQUEST`), checked every 1 s.

### 4.5 Error codes and labels — complete (parsed from `rpc.rs` consts + every `Error::new(code, ...)`)

Named codes (`rpc.rs::Error`):

- `NO_SESSION` = `-32001`
- `DISABLED` = `-32002`
- `PORTAL` = `-32003`
- `CAPTURE` = `-32004`
- `INPUT` = `-32005`
- `KILLED` = `-32006`
- `BUSY` = `-32007`
- `CANCELLED` = `-32008`
- `BLOCKED` = `-32009`

Literal codes: `-32700` parse error (serde message); `-32600` invalid request (`"Not a valid JSON-RPC 2.0 request"`, `"Line too long"`); `-32601` method not found (`"Unknown method {method}"`); `-32602` invalid params (serde error text from `args()`, plus the explicit validations listed below).

Distinct (file, code, label) triples parsed: 42 (label = first string literal in the `Error::new(...)` call; `format!` labels show their literal prefix):

| file | code | label (first string literal) |
|---|---|---|
| `rpc.rs` | `-32602` | "" |
| `rpc.rs` | `-32600` | "Line too long" |
| `rpc.rs` | `-32700` | "id" |
| `rpc.rs` | `-32600` | "Not a valid JSON-RPC 2.0 request" |
| `session.rs` | `-32601` | "Unknown method {method}" |
| `session.rs` | `PORTAL` | "capture" |
| `session.rs` | `BUSY` | "The session is still closing" |
| `session.rs` | `KILLED` | "Kill switch active ({}), continue with daemon.reset" |
| `session.rs` | `NO_SESSION` | "No session, call session.start first" |
| `session.rs` | `-32602` | "capture or input must be true" |
| `session.rs` | `-32602` | "monitor and window need capture" |
| `session.rs` | `BUSY` | "A session is already running" |
| `session.rs` | `-32602` | "max_pixels must be at least 10000 and quality 1 to 100" |
| `session.rs` | `CAPTURE` | "This session runs without capture" |
| `session.rs` | `CAPTURE` | "" |
| `session.rs` | `CAPTURE` | "mime" |
| `session.rs` | `INPUT` | "This session runs without input" |
| `session.rs` | `-32602` | "count must be 1 to 3" |
| `session.rs` | `-32602` | "at most 50 wheel clicks at once" |
| `session.rs` | `INPUT` | "" |
| `session.rs` | `BLOCKED` | "" |
| `session.rs` | `-32602` | "text is empty" |
| `session.rs` | `INPUT` | "Text cannot be entered while something is held: {}." |
| `session.rs` | `INPUT` | "Clipboard access was not allowed in the GNOME dialog" |
| `session.rs` | `INPUT` | "input" |
| `session.rs` | `BLOCKED` | "Blocked by the hard guard: {why}. The guard cannot be turned off." |
| `session.rs` | `INPUT` | "Approvals need a session with capture and input" |
| `session.rs` | `INPUT` | "allowed" |
| `session.rs` | `INPUT` | "The screen size is not known yet" |
| `session.rs` | `PORTAL` | "" |
| `session.rs` | `CAPTURE` | "capture" |
| `session.rs` | `PORTAL` | "Mouse and keyboard were not allowed in the GNOME dialog" |
| `session.rs` | `INPUT` | "capture" |
| `session.rs` | `CANCELLED` | "This run was cancelled. A new connection can start a new one" |
| `session.rs` | `DISABLED` | "Not included in this build" |
| `session.rs` | `-32602` | "Point {x},{y} is outside of what is shared ({width}x{height})" |
| `session.rs` | `INPUT` | "no" |
| `source.rs` | `-32602` | "monitor and window exclude each other" |
| `source.rs` | `-32602` | "monitors are counted from 1" |
| `source.rs` | `PORTAL` | "GNOME does not say which monitors there are, so none can be chosen by number: {e}" |
| `source.rs` | `-32602` | "There is no monitor {number}. {}" |
| `source.rs` | `PORTAL` | "GNOME did not share a screen" |


| file | code | label (first string literal) |
|---|---|---|

Label semantics by code: `NO_SESSION -32001` "No session, call session.start first"; `DISABLED -32002` "Not included in this build" (43x in tests etc.); `PORTAL -32003` portal/dialog failures + ashpd errors (`"Portal: {e}"`, cancelled → `"Permission was denied"`); `CAPTURE -32004` capture/stream/encode failures; `INPUT -32005` input device failures; `KILLED -32006` "Kill switch active ({reason}), continue with daemon.reset"; `BUSY -32007` "A session is already running" / "The session is still closing"; `CANCELLED -32008` "This run was cancelled. A new connection can start a new one"; `BLOCKED -32009` hard-guard blocks (`"Blocked by the hard guard: {why}. The guard cannot be turned off."`) and clipboard guard failures.

### 4.6 `main.rs` process surface

- Binary: `stoopd`; no args → serve until SIGTERM; `-h`/`--help` → HELP text; `-V`/`--version` → `stoopd {CARGO_PKG_VERSION}`; extra/unknown args → error message + `Run "stoopd --help" for all options.` exit FAILURE.
- Signals: `SIGUSR1` → kill switch triggered with reason `"SIGUSR1"`; `SIGTERM`/`SIGINT` → orderly `kill_now(reason)` then socket file removed, `process::exit(0)`. Compile-time guards: `atspi`/`overlay` features are `compile_error!` (reserved/not implemented); at least one of `capture`/`input` required.
- Startup: `listen()` creates `$XDG_RUNTIME_DIR/stoopd` (0o700, must be dir+owned+no group/other bits), socket `daemon.sock` (0o600); refuses if another live daemon answers (`AddrInUse` "stoopd is already running"), removes stale socket on `ConnectionRefused`. Tokio runtime `worker_threads = 2`. Log lines to stderr: `[{elapsed:9.3}] {text}` (seconds since start); only `*_ms` timing fields of results are logged, never content.

## 5. Floating Orb & Click Marker Protocol & Constants (`ui/src/floating.rs`, `marker.rs`, `orb.rs`; calm threshold in daemon `capture.rs`)

Process model: the orb is its own process (`stoop-ui orb [x y]`, spawned via `current_exe` + arg `"orb"` + optional center coords) with an X11 window (Wayland cannot place/raise windows). Parent→orb: one JSON object per line on stdin. Orb→parent: one JSON object per line on stdout, flushed per event. EOF on stdin (control center ended) → orb process exits. The marker is a second X11 window **inside** the orb process (`marker::start`), SHAPE-only, click-through (empty INPUT shape), override-redirect, never focused.

### 5.1 Parent→orb stdin messages (`floating.rs::Line`, `#[serde(untagged)]`, one JSON/line)

| variant | JSON shape | fields |
|---|---|---|
| `Line::Mark { mark }` | `{"mark": <Target>}` | `mark: Target` (§5.3) — tried first in untagged order |
| `Line::Look(Look)` | `<Look>` directly (no wrapper key) | `Look` (§5.2) |

Unparseable stdin lines are silently dropped (`Err(_) => {}` in `looks()`). Stream channel capacities: event stream `iced::stream::channel(16, ...)`; shortcut listen channel `4` (in `shortcut.rs`).

### 5.2 Orb→parent stdout messages (`floating.rs::Event`, `#[serde(rename_all="lowercase")]`, one JSON/line via `report()`)

Serde externally-tagged lowercase forms: unit variants serialize as plain strings; tuple variants as `{"name": [..]}` / `{"name": value}`.

| variant | JSON | payload |
|---|---|---|
| `Tap` | `"tap"` | — (press released quickly, not held, not dragged) |
| `Stop` | `"stop"` | — (mouse press on stop disc; also from mouse-process stop) |
| `Hold` | `"hold"` | — (held ≥ HOLD 250 ms; Release or Drag follows) |
| `Release` | `"release"` | — (held then released without drag) |
| `Drag` | `"drag"` | — (hold-move ≥ DRAG threshold; was start of a move) |
| `Dismiss` | `"dismiss"` | — (click on the answer pill) |
| `Moved(i32, i32)` | `{"moved":[x,y]}` | new center in X11-screen pixels |
| `Unmarked(u64)` | `{"unmarked":<id>}` | nothing of marker `<id>` (or earlier) is visible anymore — daemon waits for this before next screenshot |
| `Gone(String)` | `{"gone":"<reason>"}` | process ended; stream **always** ends with this (reason = io error string or `""` on clean end) |

Source enum (verbatim variants): `Tap, Stop, Hold, Release, Drag, Dismiss, Moved(i32, i32), Unmarked(u64), Gone(String)` with doc comments as in table. Classification (`Floating::mouse`): Stop disc → `Stop`; hold-release→`Hold` (then `Release`/`Drag`); press-move beyond DRAG→`Drag` at threshold crossing; plain press→`Tap`; moved window→`Moved(center)`; answer click→`Dismiss`.

`Look` (parent→orb state, `Serialize+Deserialize`):

- `Look.mood: Mood`
- `Look.still: bool`
- `Look.level: f32`
- `Look.text: String`
- `Look.answer: Option<Answer>`
- `Answer { id: u64, text: String }` (both required; `id` distinguishes repeated texts). `Look.answer: Option<Answer>` — `None` clears the pill.
- `Mood` (orb.rs, `#[default]` on first): `Offline`, `Idle`, `Listening`, `Thinking`, `Acting`, `Asking`, `Paused`, `Speaking`, `Locked` (activity labels: Listening→"Listening", Acting→"Working", Thinking→"Thinking", Speaking→"Speaking", Asking→"Confirm", Paused→"Paused"; Offline/Idle/Locked→none).

### 5.3 Click-marker messages (`marker.rs::Target` / `Area`, sent inside `Line::Mark`)

`Target` fields:

- `id: u64`
- `at: (f64`
- `to: Option<(f64`
- `desktop: Area`
- `until: u64`
- `pulse: bool` [#[serde(default)]]

`Area` fields:

- `x: f64`
- `y: f64`
- `width: f64`
- `height: f64`

Semantics: `id` counts up per marker; `at`/`to` are fractions (0..1) of the monitor's width/height; `desktop` is the monitor rect in logical (GNOME) pixels; `until` is ms since epoch — if `now + duration > until` the marker is skipped entirely (too-late guard); `pulse` defaults false and is filled in by the marker thread (ring shrinks once after PULSE unless `pulse` was false). `marker::is_wanted(is_hidden, env_var)`: shown iff not hidden and trimmed env var != `"0"`. Report callback sends the **last shown** target id once nothing is visible (also immediately if the marker could not be shown / no X11).

### 5.4 Geometry / timing / color / pixel-budget constants — complete

`floating.rs` (all top-level `const`s before `#[cfg(test)]`):

- `SIZE`: `f32` = `164.0`
- `TEXT`: `f32` = `250.0`
- `HEIGHT`: `f32` = `304.0`
- `WIDTH`: `f32` = `SIZE + 2.0 * TEXT`
- `REACH`: `f32` = `34.0`
- `MARGIN`: `f32` = `88.0`
- `HOLD`: `Duration` = `Duration::from_millis(250)`
- `DRAG`: `f32` = `8.0`
- `DRAG_WHILE_SPEAKING`: `f32` = `60.0`
- `READING`: `Duration` = `Duration::from_secs(6)`
- `ANSWER`: `f32` = `292.0`
- `ANSWER_LINES`: `usize` = `3`
- `ANSWER_SIZE`: `f32` = `14.0`
- `ANSWER_LINE`: `f32` = `19.0`
- `PADDING`: `(f32, f32)` = `(14.0, 8.0)`
- `NEAR`: `f32` = `47.0`
- `FAR`: `f32` = `76.0`
- `EDGE`: `f32` = `8.0`
- `PACE`: `f32` = `0.025`
- `UNHURRIED`: `usize` = `36`
- `HURRY`: `f32` = `0.009`

`marker.rs` (all top-level `const`s):

- `CLICK`: `Duration` = `Duration::from_millis(160)`
- `DRAG`: `Duration` = `Duration::from_millis(400)`
- `PULSE`: `Duration` = `Duration::from_millis(70)`
- `RING`: `f64` = `17.0`
- `PULSED`: `f64` = `11.0`
- `LINE`: `f64` = `2.0`
- `GAP`: `f64` = `16.0`
- `DOTS`: `f64` = `24.0`
- `COLOR`: `u32` = `0xB0_5C_F0`

`orb.rs` stop-disc constants:

- `STOP_X: f32` = `41.0`
- `STOP_Y: f32` = `52.0`
- `STOP_RADIUS: f32` = `13.0`

Daemon calm/movement thresholds (`capture.rs`, referenced by marker design):

- `CALM_PIXELS = 600` — screenshot is "calm" when ≤600 pixels changed since the previous frame (`changed > CALM_PIXELS` = still moving).
- `differs(before, now)` (confirm before/after check): true iff lengths differ or changed-pixel count `* 100 > len` (strictly more than 1% different).
- Marker pixel budget (marker.rs tests, `it_never_counts_as_movement`): at scales 1.0/1.25/1.5/2.0 and radii RING/PULSED, click marker pixel count must be in `60..600`; drag marker (0.1,0.1)→(0.9,0.9) must be `> click` and `< 1200`, and at scale 1.0 also `< 600` (never counts as movement vs CALM_PIXELS=600). Ring geometry: outer radius `RING*scale`, line width `LINE*sqrt(scale)`, drag end-ring radius `*0.6`, dots every `GAP*scale` px, at most `DOTS`=24 dots, free length = centre distance − `radius*1.6`. Monitor match tolerance ≤2.0 px per edge (left/top/height, scaled).
- Marker color: `COLOR = 0xB05CF0` (violet) used as X11 background_pixel; window is 1×1 at creation, resized to shape bounding box on draw, `StackMode::ABOVE`.

Derived floating-orb values: `WIDTH = SIZE + 2*TEXT = 664.0`; window height `HEIGHT = 304.0`; orb hit radius `REACH = 34.0`. Answer reveal pacing: `PACE` 0.025 s/char up to `UNHURRIED` 36 chars, then `HURRY` 0.009 s/char; pill dismissed after `READING` 6 s. Drag thresholds: `DRAG` 8.0 px (idle) / `DRAG_WHILE_SPEAKING` 60.0 px; listen threshold `HOLD` 250 ms.

## Verification

### Row/entry counts (source recount → document recount)

| table | source recount | in this document |
|---|---|---|
| §1 EI interfaces (`const NAME/VERSION` in `eiproto_ei.rs`) | 13 | 13 `####` sections |
| §1 EI requests (`self.0.request(` calls in `eiproto_ei.rs`, incl. `ei_connection.sync` returning a new callback object) | 36 | rows in §1.4 request tables (request+event numeric-opcode rows total 96; requests exactly 36, events 48) |
| §1 EI events (`op_name` operand→name entries) | 48 | 48 event rows in §1.4 |
| §1 enum variants (`eiproto_enum.rs`, 6 enums: ContextType/DisconnectReason/DeviceType/ButtonState/KeyState/KeymapType) | 15 | 15 (listed in §1.5) |
| §1 DeviceCapability bits (`event.rs` `1 << n`) | 7 | 7 |
| §1 handshake `interfaces()` entries | 12 | 12 (§1.6 table) |
| §2 portal methods (ashpd ScreenCast+RemoteDesktop+Clipboard+GlobalShortcuts+Notification `pub async fn`, incl. 2 constructors each) | see §2.1–§2.5 per-file "Methods (N)" headers | 55 method rows in §2.1–§2.5 (recounted by regex `^| \`fn\` \| \``) |
| §2 flag consts ScreenCast/RemoteDesktop (bitflags `impl X: u32`) | SourceType 3 + CursorMode 3 + DeviceType (see §2.2) | listed in §2.1/§2.2 |
| §3 xkb header `#define XKB_KEY_*` (anchored, real defines only) | 2629 | lookup source for all hex values in §3.3–§3.5 |
| §3 `symbol()` alias arms / alias strings | 13 arms / 22 strings | 13 alias table rows in §3.3 (one row per arm) |
| §3 `is_holdable` named keysyms (excl. F1..F12 range) | 18 (8 modifiers + space + 8 navigation... counted: Control_L/R, Shift_L/R, Alt_L/R, Super_L/R, space, Up/Down/Left/Right/Home/End/Page_Up/Page_Down) | §3.4 groups + F1..=F12 hex list |
| §3 `strokes()` arms | 22 arms (§3.5 order) | 22 rows in §3.5 |
| §4 RPC methods dispatched (`"ns.method"` literals in `session.rs`) | 15: `capture.screenshot`, `daemon.hello`, `daemon.reset`, `daemon.status`, `daemon.wait`, `desktop.notify`, `input.key`, `input.pointer`, `input.release`, `input.text`, `safety.cancel`, `safety.confirm`, `safety.kill`, `session.start`, `session.stop` | §4.1 table (15 rows incl. unknown-method fallback) |
| §4 error triples (`Error::new(` distinct file/code/label in rpc/session/source/capture/main) | 42 | 42 rows in §4.5 |
| §4 named error codes (`rpc.rs pub const ... : i64`) | 9 (-32001..-32009) | 9 in §4.5 |
| §5 floating `const`s / marker `const`s (regex recount in dump) | floating: all top-level consts listed; marker: CLICK/DRAG/PULSE/RING/PULSED/LINE/GAP/DOTS/COLOR | §5.4 bullets |

Counts were recomputed in this verification step directly from the source files (second route) and matched against row counts in the generated document (first route), per section above. Known parser caveats, disclosed: (a) §2 struct-field lists split types at top-level commas — tuple-typed fields are shown whole; a few multi-line `#[serde(...)]` attributes in ashpd are summarized, not reproduced byte-for-byte; (b) §4.5 labels show the first string literal of each `Error::new` call (variable/`format!` messages show their literal prefix); (c) §1 event `read_arg` order includes the trailing version read on peer-object events (e.g. `seat, version`).

### Untouched-tree confirmation

`git -C /home/leon211/Projects/cua-agent-turbo status --short` (HEAD `b74bb2e`):

```
(clean — no output)
```

`git -C /home/leon211/.t3/projects/bloody-stoop status --short` (verbatim; these modifications pre-date / are outside this task — this dump wrote **nothing** into either repository; the only file written by this task is this document in scratch):

```
M docs/ETAPPE2_PROVIDERS_BLUEPRINT.md
 M package.lock
 M workspace.blood
?? packages/providers/
```

### Temporary scripts

All extraction was done with short inline Python scripts fed on stdin (`python3 - <<'PY' ... PY`); **no script files were created in `/tmp` or anywhere else**, so there is nothing to delete (`ls /tmp/etappe2*` → no matches, checked). No `git commit`/`git push` was run; no `.env`/secret files were read; `/home/leon211/.cargo/registry/...` and `~/.local/share/stoop/` were only read.

