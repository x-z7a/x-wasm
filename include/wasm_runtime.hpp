#pragma once

#include <string>

namespace xwasm {

class WasmRuntime {
public:
  WasmRuntime();
  ~WasmRuntime();

  bool init();
  bool load_module_from_file(const std::string& path);
  bool instantiate();

  bool call_tick();
  bool call_export0(const char* export_name);
  bool call_export1_i32(const char* export_name, int value);

private:
  struct Impl;
  Impl* p_;
};

WasmRuntime& runtime();

} // namespace xwasm
