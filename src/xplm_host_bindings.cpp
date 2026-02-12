#include "xplm_host_bindings.hpp"

#include "main_thread_dispatch.hpp"

#include <XPLMUtilities.h>
#include <wasmtime.h>

#include <algorithm>
#include <string>

namespace xwasm {

static wasm_trap_t* host_debug_string(void*, wasmtime_caller_t* caller, const wasmtime_val_t* args,
                                      size_t nargs, wasmtime_val_t*, size_t) {
  if (nargs != 2 || args[0].kind != WASMTIME_I32 || args[1].kind != WASMTIME_I32) {
    return nullptr;
  }

  wasmtime_extern_t mem_ext;
  if (!wasmtime_caller_export_get(caller, "memory", 6, &mem_ext)) {
    return nullptr;
  }
  if (mem_ext.kind != WASMTIME_EXTERN_MEMORY) {
    return nullptr;
  }

  auto* ctx = wasmtime_caller_context(caller);
  uint8_t* base = wasmtime_memory_data(ctx, &mem_ext.of.memory);
  size_t size = wasmtime_memory_data_size(ctx, &mem_ext.of.memory);

  const uint32_t ptr = static_cast<uint32_t>(args[0].of.i32);
  const uint32_t len = static_cast<uint32_t>(args[1].of.i32);

  if (ptr > size) return nullptr;
  const size_t avail = size - ptr;
  const size_t n = std::min<size_t>(len, avail);

  std::string msg(reinterpret_cast<char*>(base + ptr), n);
  dispatch().call_sync([&] { XPLMDebugString(msg.c_str()); });
  return nullptr;
}

bool register_xplm_host_bindings(wasmtime_linker_t* linker) {
  wasm_functype_t* ty = wasm_functype_new_2_0(wasm_valtype_new_i32(), wasm_valtype_new_i32());
  wasmtime_error_t* err = wasmtime_linker_define_func(linker,
                                                       "xplm", 4,
                                                       "debug_string", 12,
                                                       ty,
                                                       host_debug_string,
                                                       nullptr,
                                                       nullptr);
  wasm_functype_delete(ty);
  if (err) {
    wasm_byte_vec_t msg;
    wasmtime_error_message(err, &msg);
    std::string s(msg.data, msg.size);
    wasm_byte_vec_delete(&msg);
    wasmtime_error_delete(err);
    std::string line = "[x-wasm] binding error: " + s + "\n";
    XPLMDebugString(line.c_str());
    return false;
  }
  return true;
}

} // namespace xwasm
