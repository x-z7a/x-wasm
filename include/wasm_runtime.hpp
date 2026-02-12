#pragma once

#include <memory>
#include <string>

struct wasm_engine_t;
struct wasm_store_t;
struct wasm_module_t;
struct wasm_instance_t;
struct wasm_extern_t;

namespace xwasm {

class WasmRuntime {
public:
  WasmRuntime();
  ~WasmRuntime();

  bool init();
  bool load_module_from_file(const std::string& path);
  bool instantiate();
  bool call_tick();

private:
  struct Impl;
  std::unique_ptr<Impl> p_;
};

WasmRuntime& runtime();

} // namespace xwasm
