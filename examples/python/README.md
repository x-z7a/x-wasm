# Python guest (experimental)

Python->Wasm guest workflows are currently fragmented for low-level host imports like `xplm.debug_string(ptr,len)`.

We provide two realistic tracks:

1. **Pyodide/MicroPython style runtime** in Wasm (heavier, not ideal for perf-critical plugin callbacks)
2. **Transpile/compile subset** (experimental tools, varying compatibility)

For production X-Plane plugin logic, we currently recommend:

- AssemblyScript, TinyGo, Rust, or C/C++ for deterministic Wasm ABI

That said, this folder includes a conceptual Python example and a WAT equivalent you can run now.
