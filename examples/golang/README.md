# Golang guest (TinyGo)

## Prereqs

- TinyGo (recommended for Wasm guest modules)

## Build

```bash
tinygo build -target=wasi -opt=2 -o build/guest.wasm main.go
```

## Notes

We export `tick` and import `xplm.debug_string`.
