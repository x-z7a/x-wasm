# x-wasm

Starter X-Plane plugin project that embeds [Wasmtime](https://wasmtime.dev/) via Rust.

## What this does

- Builds an X-Plane plugin shared library (`cdylib`)
- Exposes required X-Plane entry points (`XPluginStart`, `XPluginStop`, etc.)
- Initializes a Wasmtime engine when the plugin starts
- Runs a tiny in-memory wasm demo on `XPluginReceiveMessage`

## Build

```bash
cargo build --release
```

Output library will be in:

- macOS: `target/release/libx_wasm.dylib`

Rename/copy for X-Plane as needed (typically `mac.xpl` in your plugin folder).

## Next steps

1. Wire in XPLM SDK calls (logging, flight loop callback, datarefs/commands).
2. Load `.wasm` modules from disk instead of inline WAT.
3. Define a stable host ABI for your wasm modules.
4. Add platform-specific packaging for macOS/Linux/Windows plugin artifacts.
