#pragma once

struct wasmtime_linker_t;

namespace xwasm {

// Register all wasm imports under namespace "xplm".
// Important pattern: main-thread-only SDK calls must go through dispatch().call_sync(...).
bool register_xplm_host_bindings(wasmtime_linker_t* linker);

} // namespace xwasm
