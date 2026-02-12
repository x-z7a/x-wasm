#include "xplm_host_bindings.hpp"

#include "main_thread_dispatch.hpp"

#include <XPLMUtilities.h>
#include <wasmtime.h>

#include <algorithm>
#include <cstring>
#include <string>

namespace xwasm {

static wasm_functype_t* make_functype_i32_params(size_t nparams) {
  wasm_valtype_vec_t params;
  wasm_valtype_vec_new_uninitialized(&params, nparams);
  for (size_t i = 0; i < nparams; ++i) {
    params.data[i] = wasm_valtype_new_i32();
  }
  wasm_valtype_vec_t results;
  wasm_valtype_vec_new_empty(&results);
  return wasm_functype_new(&params, &results);
}

static wasm_trap_t* host_debug_string(void*, wasmtime_caller_t* caller, const wasmtime_val_t* args,
                                      size_t nargs, wasmtime_val_t*, size_t) {
  if (nargs != 2 || args[0].kind != WASMTIME_I32 || args[1].kind != WASMTIME_I32) {
    return nullptr;
  }

  wasmtime_extern_t mem_ext;
  if (!wasmtime_caller_export_get(caller, "memory", 6, &mem_ext)) return nullptr;
  if (mem_ext.kind != WASMTIME_EXTERN_MEMORY) return nullptr;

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

static wasm_trap_t* host_env_abort(void*, wasmtime_caller_t*, const wasmtime_val_t* args,
                                   size_t nargs, wasmtime_val_t*, size_t) {
  std::string line = "[x-wasm] env.abort called";

  if (nargs == 4 && args[0].kind == WASMTIME_I32 && args[1].kind == WASMTIME_I32 &&
      args[2].kind == WASMTIME_I32 && args[3].kind == WASMTIME_I32) {
    line += " (msg_ptr=" + std::to_string(args[0].of.i32) +
            ", file_ptr=" + std::to_string(args[1].of.i32) +
            ", line=" + std::to_string(args[2].of.i32) +
            ", col=" + std::to_string(args[3].of.i32) + ")";
  }
  line += "\n";

  dispatch().call_sync([&] { XPLMDebugString(line.c_str()); });
  return nullptr;
}

static bool define_func_checked(wasmtime_linker_t* linker,
                                const char* module, const char* name,
                                wasm_functype_t* ty,
                                wasmtime_func_callback_t cb) {
  wasmtime_error_t* err = wasmtime_linker_define_func(
      linker,
      module, std::strlen(module),
      name, std::strlen(name),
      ty,
      cb,
      nullptr,
      nullptr);

  wasm_functype_delete(ty);

  if (err) {
    wasm_byte_vec_t msg;
    wasmtime_error_message(err, &msg);
    std::string s(msg.data, msg.size);
    wasm_byte_vec_delete(&msg);
    wasmtime_error_delete(err);
    std::string out = "[x-wasm] binding error " + std::string(module) + "::" + name + ": " + s + "\n";
    XPLMDebugString(out.c_str());
    return false;
  }
  return true;
}

bool register_xplm_host_bindings(wasmtime_linker_t* linker) {
  if (!define_func_checked(linker,
                           "xplm", "debug_string",
                           make_functype_i32_params(2),
                           host_debug_string)) {
    return false;
  }

  if (!define_func_checked(linker,
                           "env", "abort",
                           make_functype_i32_params(4),
                           host_env_abort)) {
    return false;
  }

  return true;
}

} // namespace xwasm
