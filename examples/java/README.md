# Java guest (TeaVM)

## Prereqs

- JDK 17+
- Maven

## Build

```bash
mvn -q package
```

Output: `target/generated/wasm/teavm-wasm/guest.wasm`

## Notes

TeaVM can compile Java bytecode to Wasm and supports JS/Wasm interop-like extern bindings.
You may need to tune TeaVM plugin versions depending on your local JDK.
