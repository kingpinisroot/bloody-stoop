# bloody_stoop_providers

Gate 6 is an R&D library. The GUI remains on its offline layer until Gate 8.

> Blood's cryptography and TLS are early pre-alpha and unaudited: `std.crypto`,
> BLAKE3 in `std.hash`, `bls`, `kzg`, `merkle`, `secp256k1`, `tls`, and anything
> built on them, such as `jwt`. Don't use them in production.

## Wiring

Build the root `bloody_stoop.main` into `target/bloody-stoop` before running
provider integration tests from the workspace root. Ship that executable
beside the frontend. Blood 0.0.26 forbids calling another package's program
root, and the session implementation is private. Each task therefore keeps
one NDJSON child with an empty environment. Only core protocol data travels
over the pipes. Credentials and screenshot bytes stay out of the child.

Compose `ModelBackend.Live`, `ModelProvider.Live`, and `EarlyAction.Defer`
with the host services declared in the layers. The live transport installs
`http.tls.Live` with system trust roots and restricts cleartext and private
addresses to exact loopback endpoints. It never follows redirects. Error
messages omit untrusted response bodies and transport details entirely.

1. Call `configure` per task. Read `ModelProvider.describe` outside drawing.
   If a remote recipient needs permission, present the provider and host.
   `ModelBackend.send_approval` records only first-frame consent. Denial
   returns `ConsentRequired` without submitting a frame.
2. Start a task and call `prepare` with shot metadata and prior step results.
   Drop pruned image IDs. Pass the prepared turn, toolbox and image map to
   `ModelBackend.submit`. Supply a task-scoped cancellation token.
3. Execute only the plan approved by the core. Honor blocked, error and
   approval outcomes. The default early layer executes nothing. A future
   desktop layer can report actual early results via `EarlyAction.perform`.
4. On `Refresh`, capture a fresh frame after the built-in wait. On
   `Interrupted`, inspect the plan for a hard block before continuing.
   The core includes completed steps in the next turn and disables eager
   planning for the rest of the run. Cancel with the token and consume each
   linear run exactly once with `close` or `ModelBackend.kill`.

The config and state trees use component-wise no-follow opens, 0700 leaf
directories and 0600 single-link files. A directory flock serializes writers
across atomic renames and is released on process exit. Gemini pace uses a
61-second window and a default of 15 requests. Tests inject clocks,
synthetic settings, stub responses and real loopback sockets only.

The untrusted-peer integration test uses the host's OpenSSL 3 command-line
tool at `/usr/bin/openssl` as a loopback test server only. It creates a
temporary self-signed leaf certificate in a private directory under
`target/`. The provider client uses Blood TLS in this test and in Live.
