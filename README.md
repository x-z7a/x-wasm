# x-wasm (C++)

X-Plane plugin scaffold in **C++** embedding **Wasmtime**.

## Architecture

- X-Plane plugin entry points in `src/plugin.cpp`
- Wasmtime lifecycle in `src/wasm_runtime.cpp`
- Host bindings in `src/xplm_host_bindings.cpp`
- **Main-thread dispatch queue** in `src/main_thread_dispatch.cpp`

## Thread-safety model (important)

Many XPLM APIs are main-thread only.

So host bindings follow this rule:

- If binding calls main-thread-only XPLM API: use `dispatch().call_sync(...)`
- Queue is drained on main thread from flight loop callback each frame

This gives wasm code a synchronous API while preserving X-Plane thread rules.

## "Expose all X-Plane SDK" strategy

Doing it manually is too error-prone. Recommended approach:

1. Build a machine-readable API list from SDK headers (libclang).
2. Tag each function with thread policy (`main-thread-only` vs `thread-safe`).
3. Codegen host shims + wasm import declarations.
4. For main-thread-only calls, generated shim wraps call in `dispatch().call_sync`.
5. Add string/memory marshalling helpers once and reuse in generated code.

This scaffold includes one sample binding (`xplm.debug_string`) and the queue pattern.

## Build

```bash
cmake -S . -B build \
  -DXPLANE_SDK_ROOT=/path/to/XPSDK \
  -DWASMTIME_ROOT=/path/to/wasmtime
cmake --build build -j
```

On macOS output is `build/mac.xpl`.

## Next step I can implement

- add a `tools/gen_xplm_bindings.py` generator (libclang)
- produce first batch: `XPLMDebugString`, datarefs, commands, menus
- add wasm memory helpers (`read_utf8`, `write_utf8`, arrays/struct marshaling)

## Examples

See `examples/` for guest modules in multiple languages:

- `examples/javascript` (AssemblyScript)
- `examples/golang` (TinyGo)
- `examples/java` (TeaVM)
- `examples/python` (experimental + fallback WAT)
