#include "wasm_runtime.hpp"

#include "xplm_host_bindings.hpp"

#include <XPLMUtilities.h>
#include <wasmtime.h>

#include <fstream>
#include <vector>

namespace xwasm {

struct WasmRuntime::Impl {
  wasm_engine_t* engine = nullptr;
  wasmtime_store_t* store = nullptr;
  wasmtime_context_t* ctx = nullptr;
  wasmtime_linker_t* linker = nullptr;
  wasm_module_t* module = nullptr;
  wasmtime_instance_t instance{};
  bool instantiated = false;
};

WasmRuntime::WasmRuntime() : p_(new Impl{}) {}

WasmRuntime::~WasmRuntime() {
  if (!p_) return;
  if (p_->module) wasm_module_delete(p_->module);
  if (p_->linker) wasmtime_linker_delete(p_->linker);
  if (p_->store) wasmtime_store_delete(p_->store);
  if (p_->engine) wasm_engine_delete(p_->engine);
}

bool WasmRuntime::init() {
  wasm_config_t* cfg = wasm_config_new();
  wasmtime_config_wasm_threads_set(cfg, true);

  p_->engine = wasm_engine_new_with_config(cfg);
  if (!p_->engine) return false;

  p_->store = wasmtime_store_new(p_->engine, nullptr, nullptr);
  if (!p_->store) return false;

  p_->ctx = wasmtime_store_context(p_->store);
  p_->linker = wasmtime_linker_new(p_->engine);
  if (!p_->linker) return false;

  if (!register_xplm_host_bindings(p_->linker)) {
    XPLMDebugString("[x-wasm] failed to register xplm host bindings\n");
    return false;
  }

  return true;
}

bool WasmRuntime::load_module_from_file(const std::string& path) {
  std::ifstream f(path, std::ios::binary);
  if (!f) return false;

  std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
  if (bytes.empty()) return false;

  wasm_byte_vec_t vec;
  vec.size = bytes.size();
  vec.data = reinterpret_cast<wasm_byte_t*>(bytes.data());

  if (p_->module) {
    wasm_module_delete(p_->module);
    p_->module = nullptr;
  }

  p_->module = wasmtime_module_new(p_->engine, vec.data, vec.size);
  return p_->module != nullptr;
}

bool WasmRuntime::instantiate() {
  if (!p_->module) return false;
  wasm_trap_t* trap = nullptr;
  wasmtime_error_t* err = wasmtime_linker_instantiate(p_->linker, p_->ctx, p_->module, &p_->instance, &trap);
  if (trap) {
    wasm_trap_delete(trap);
    return false;
  }
  if (err) {
    wasmtime_error_delete(err);
    return false;
  }
  p_->instantiated = true;
  return true;
}

bool WasmRuntime::call_tick() {
  if (!p_->instantiated) return false;

  wasmtime_extern_t ext;
  bool ok = wasmtime_instance_export_get(p_->ctx, &p_->instance, "tick", 4, &ext);
  if (!ok || ext.kind != WASMTIME_EXTERN_FUNC) return false;

  wasmtime_val_t results[1];
  wasm_trap_t* trap = nullptr;
  wasmtime_error_t* err = wasmtime_func_call(p_->ctx, &ext.of.func, nullptr, 0, results, 0, &trap);
  if (trap) {
    wasm_trap_delete(trap);
    return false;
  }
  if (err) {
    wasmtime_error_delete(err);
    return false;
  }

  return true;
}

WasmRuntime& runtime() {
  static WasmRuntime g;
  return g;
}

} // namespace xwasm
