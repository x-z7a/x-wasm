# x-wasm language examples

These examples show how to write **wasm guest modules** that can run inside the x-wasm X-Plane host.

## Guest ABI (current)

Host imports under module `xplm`:

- `xplm.debug_string(ptr: i32, len: i32) -> void`

Guest exports:

- `memory` (linear memory)
- `tick() -> void`

On each `tick`, your guest can call `xplm.debug_string`.

---

## Maturity

- **JavaScript (AssemblyScript):** good starter path
- **Golang (TinyGo):** good starter path
- **Java (TeaVM):** workable, but toolchain setup heavier
- **Python:** currently **experimental** for production X-Plane wasm guest workflows

Python support in wasm is fragmented. We include an experimental route and recommendations.

---

## Build all available examples

From repo root:

```bash
./scripts/build_examples.sh
```

The script auto-detects installed toolchains and builds what it can.
Outputs are copied into:

- `examples/dist/javascript-guest.wasm`
- `examples/dist/golang-guest.wasm`
- `examples/dist/java-guest.wasm`
- `examples/dist/python-fallback-guest.wasm`
