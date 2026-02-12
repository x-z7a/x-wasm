#include "main_thread_dispatch.hpp"
#include "wasm_runtime.hpp"

#include <XPLMPlugin.h>
#include <XPLMProcessing.h>
#include <XPLMUtilities.h>

#include <cstring>

namespace {

constexpr const char* kName = "x-wasm";
constexpr const char* kSig = "com.yourname.x-wasm";
constexpr const char* kDesc = "X-Plane plugin embedding Wasmtime (C++)";

float flight_loop_cb(float, float, int, void*) {
  // Main-thread pump for queued SDK work from wasm/background contexts.
  xwasm::dispatch().drain();
  return -1.0f; // next frame
}

} // namespace

PLUGIN_API int XPluginStart(char* outName, char* outSig, char* outDesc) {
  std::strncpy(outName, kName, 255);
  std::strncpy(outSig, kSig, 255);
  std::strncpy(outDesc, kDesc, 255);

  xwasm::dispatch().set_main_thread();

  XPLMDebugString("[x-wasm] XPluginStart\n");
  if (!xwasm::runtime().init()) {
    XPLMDebugString("[x-wasm] runtime init failed\n");
    return 0;
  }

  // You can load a module from plugin folder later via XPLMGetSystemPath + relative path.
  // xwasm::runtime().load_module_from_file("Resources/plugins/x-wasm/wasm/module.wasm");
  // xwasm::runtime().instantiate();

  XPLMRegisterFlightLoopCallback(flight_loop_cb, -1.0f, nullptr);
  return 1;
}

PLUGIN_API void XPluginStop(void) {
  XPLMUnregisterFlightLoopCallback(flight_loop_cb, nullptr);
  XPLMDebugString("[x-wasm] XPluginStop\n");
}

PLUGIN_API int XPluginEnable(void) {
  XPLMDebugString("[x-wasm] XPluginEnable\n");
  return 1;
}

PLUGIN_API void XPluginDisable(void) {
  XPLMDebugString("[x-wasm] XPluginDisable\n");
}

PLUGIN_API void XPluginReceiveMessage(XPLMPluginID, int, void*) {
  // Optional smoke test hook.
  // xwasm::runtime().call_tick();
}
