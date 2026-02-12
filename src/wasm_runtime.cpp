#include "wasm_runtime.hpp"

#include "xplm_host_bindings.hpp"

#include <XPLMUtilities.h>
#include <wasmtime.h>

#include <cstring>
#include <fstream>
#include <vector>

namespace xwasm {

struct WasmRuntime::Impl {
  wasm_engine_t* engine = nullptr;
  wasmtime_store_t* store = nullptr;
  wasmtime_context_t* ctx = nullptr;
  wasmtime_linker_t* linker = nullptr;
  wasmtime_module_t* module = nullptr;
  wasmtime_instance_t instance{};
  bool instantiated = false;
};

WasmRuntime::WasmRuntime() : p_(new Impl{}) {}

WasmRuntime::~WasmRuntime() {
  if (!p_) return;
  if (p_->module) wasmtime_module_delete(p_->module);
  if (p_->linker) wasmtime_linker_delete(p_->linker);
  if (p_->store) wasmtime_store_delete(p_->store);
  if (p_->engine) wasm_engine_delete(p_->engine);
  delete p_;
}

static void log_wasmtime_error(const char* prefix, wasmtime_error_t* err) {
  if (!err) return;
  wasm_byte_vec_t msg;
  wasmtime_error_message(err, &msg);
  std::string s(msg.data, msg.size);
  wasm_byte_vec_delete(&msg);
  wasmtime_error_delete(err);
  std::string line = std::string(prefix) + s + "\n";
  XPLMDebugString(line.c_str());
}

bool WasmRuntime::init() {
  wasm_config_t* cfg = wasm_config_new();
  p_->engine = wasm_engine_new_with_config(cfg);
  if (!p_->engine) return false;

  p_->store = wasmtime_store_new(p_->engine, nullptr, nullptr);
  if (!p_->store) return false;
  p_->ctx = wasmtime_store_context(p_->store);

  p_->linker = wasmtime_linker_new(p_->engine);
  if (!p_->linker) return false;

  if (!register_xplm_host_bindings(p_->linker)) {
    XPLMDebugString("[x-wasm] failed to register host bindings\n");
    return false;
  }
  return true;
}

bool WasmRuntime::load_module_from_file(const std::string& path) {
  std::ifstream f(path, std::ios::binary);
  if (!f) return false;

  std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
  if (bytes.empty()) return false;

  if (p_->module) {
    wasmtime_module_delete(p_->module);
    p_->module = nullptr;
  }

  wasmtime_error_t* err = wasmtime_module_new(p_->engine, bytes.data(), bytes.size(), &p_->module);
  if (err) {
    log_wasmtime_error("[x-wasm] module compile error: ", err);
    return false;
  }
  return p_->module != nullptr;
}

bool WasmRuntime::instantiate() {
  if (!p_->module) return false;
  wasm_trap_t* trap = nullptr;
  wasmtime_error_t* err = wasmtime_linker_instantiate(p_->linker, p_->ctx, p_->module, &p_->instance, &trap);
  if (trap) {
    wasm_byte_vec_t msg;
    wasm_trap_message(trap, &msg);
    std::string s(msg.data, msg.size);
    wasm_byte_vec_delete(&msg);
    wasm_trap_delete(trap);
    std::string line = "[x-wasm] instantiate trap: " + s + "\n";
    XPLMDebugString(line.c_str());
    return false;
  }
  if (err) {
    log_wasmtime_error("[x-wasm] instantiate error: ", err);
    return false;
  }
  p_->instantiated = true;
  return true;
}

bool WasmRuntime::call_export0(const char* export_name) {
  if (!p_->instantiated || !export_name) return false;

  wasmtime_extern_t ext;
  const size_t n = std::strlen(export_name);
  if (!wasmtime_instance_export_get(p_->ctx, &p_->instance, export_name, n, &ext)) return false;
  if (ext.kind != WASMTIME_EXTERN_FUNC) return false;

  wasm_trap_t* trap = nullptr;
  wasmtime_error_t* err = wasmtime_func_call(p_->ctx, &ext.of.func, nullptr, 0, nullptr, 0, &trap);
  if (trap) {
    wasm_byte_vec_t msg;
    wasm_trap_message(trap, &msg);
    std::string s(msg.data, msg.size);
    wasm_byte_vec_delete(&msg);
    wasm_trap_delete(trap);
    std::string line = "[x-wasm] " + std::string(export_name) + " trap: " + s + "\n";
    XPLMDebugString(line.c_str());
    return false;
  }
  if (err) {
    log_wasmtime_error((std::string("[x-wasm] ") + export_name + " error: ").c_str(), err);
    return false;
  }
  return true;
}

bool WasmRuntime::call_export1_i32(const char* export_name, int value) {
  if (!p_->instantiated || !export_name) return false;

  wasmtime_extern_t ext;
  const size_t n = std::strlen(export_name);
  if (!wasmtime_instance_export_get(p_->ctx, &p_->instance, export_name, n, &ext)) return false;
  if (ext.kind != WASMTIME_EXTERN_FUNC) return false;

  wasmtime_val_t arg{};
  arg.kind = WASMTIME_I32;
  arg.of.i32 = value;

  wasm_trap_t* trap = nullptr;
  wasmtime_error_t* err = wasmtime_func_call(p_->ctx, &ext.of.func, &arg, 1, nullptr, 0, &trap);
  if (trap) {
    wasm_byte_vec_t msg;
    wasm_trap_message(trap, &msg);
    std::string s(msg.data, msg.size);
    wasm_byte_vec_delete(&msg);
    wasm_trap_delete(trap);
    std::string line = "[x-wasm] " + std::string(export_name) + " trap: " + s + "\n";
    XPLMDebugString(line.c_str());
    return false;
  }
  if (err) {
    log_wasmtime_error((std::string("[x-wasm] ") + export_name + " error: ").c_str(), err);
    return false;
  }
  return true;
}

bool WasmRuntime::call_tick() { return call_export0("tick"); }

WasmRuntime& runtime() {
  static WasmRuntime g;
  return g;
}

} // namespace xwasm
