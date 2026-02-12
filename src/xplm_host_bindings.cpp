#include "xplm_host_bindings.hpp"

#include "main_thread_dispatch.hpp"

#include <XPLMUtilities.h>
#include <wasmtime.h>

namespace xwasm {

// Example binding: xplm.debug_string(ptr,len) where bytes live in wasm memory.
// TODO: implement memory access helper and real string extraction from caller memory.
static wasm_trap_t* host_debug_string(void*, wasmtime_caller_t*, const wasmtime_val_t* args,
                                      size_t nargs, wasmtime_val_t*, size_t) {
  if (nargs < 2 || args[0].kind != WASMTIME_I32 || args[1].kind != WASMTIME_I32) {
    return nullptr; // could trap on bad args
  }

  // Placeholder until memory plumbing is added:
  dispatch().call_sync([&] {
    XPLMDebugString("[x-wasm] xplm.debug_string called (wire wasm memory decode next)\n");
  });

  return nullptr;
}

bool register_xplm_host_bindings(wasmtime_linker_t* linker) {
  wasmtime_functype_t* ty = wasmtime_functype_new_2_0(WASMTIME_I32, WASMTIME_I32);
  wasmtime_func_t fn;
  wasmtime_func_new(nullptr, ty, host_debug_string, nullptr, nullptr, &fn);

  bool ok = wasmtime_linker_define_func(linker,
                                        "xplm", 4,
                                        "debug_string", 12,
                                        ty,
                                        host_debug_string,
                                        nullptr,
                                        nullptr) == nullptr;
  wasmtime_functype_delete(ty);
  return ok;
}

} // namespace xwasm
