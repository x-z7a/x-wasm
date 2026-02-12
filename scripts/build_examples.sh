#!/usr/bin/env bash
set -u

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
EXAMPLES="$ROOT/examples"
DIST="$EXAMPLES/dist"

mkdir -p "$DIST"

log() { printf "\033[1;34m[build-examples]\033[0m %s\n" "$*"; }
warn() { printf "\033[1;33m[build-examples]\033[0m %s\n" "$*"; }

copy_out() {
  local src="$1"
  local out="$2"
  if [[ -f "$src" ]]; then
    cp "$src" "$DIST/$out"
    log "wrote examples/dist/$out"
  else
    warn "missing expected output: $src"
  fi
}

build_js() {
  local dir="$EXAMPLES/javascript"
  if ! command -v npm >/dev/null 2>&1; then
    warn "skip javascript: npm not found"
    return 0
  fi
  log "building javascript example (AssemblyScript)"
  (cd "$dir" && npm install --silent && npm run build --silent) || { warn "javascript build failed"; return 0; }
  copy_out "$dir/build/guest.wasm" "javascript-guest.wasm"
}

build_go() {
  local dir="$EXAMPLES/golang"
  if ! command -v tinygo >/dev/null 2>&1; then
    warn "skip golang: tinygo not found"
    return 0
  fi
  log "building golang example (TinyGo)"
  (cd "$dir" && mkdir -p build && tinygo build -target=wasi -opt=2 -o build/guest.wasm main.go) || { warn "golang build failed"; return 0; }
  copy_out "$dir/build/guest.wasm" "golang-guest.wasm"
}

build_java() {
  local dir="$EXAMPLES/java"
  if ! command -v mvn >/dev/null 2>&1; then
    warn "skip java: mvn not found"
    return 0
  fi
  log "building java example (TeaVM)"
  (cd "$dir" && mvn -q package) || { warn "java build failed"; return 0; }
  copy_out "$dir/target/generated/wasm/teavm-wasm/guest.wasm" "java-guest.wasm"
}

build_python_fallback() {
  local dir="$EXAMPLES/python"
  local wat="$dir/guest_fallback.wat"
  if [[ ! -f "$wat" ]]; then
    warn "skip python fallback: guest_fallback.wat not found"
    return 0
  fi

  if command -v wat2wasm >/dev/null 2>&1; then
    log "building python fallback via wat2wasm"
    wat2wasm "$wat" -o "$dir/guest_fallback.wasm" || { warn "python fallback build failed"; return 0; }
    copy_out "$dir/guest_fallback.wasm" "python-fallback-guest.wasm"
    return 0
  fi

  if command -v wasm-tools >/dev/null 2>&1; then
    log "building python fallback via wasm-tools"
    wasm-tools parse "$wat" -o "$dir/guest_fallback.wasm" || { warn "python fallback build failed"; return 0; }
    copy_out "$dir/guest_fallback.wasm" "python-fallback-guest.wasm"
    return 0
  fi

  warn "skip python fallback: install wabt (wat2wasm) or wasm-tools"
}

log "output dir: $DIST"
build_js
build_go
build_java
build_python_fallback
log "done"
