#include "main_thread_dispatch.hpp"
#include "wasm_runtime.hpp"

#include <XPLMDisplay.h>
#include <XPLMGraphics.h>
#include <XPLMPlugin.h>
#include <XPLMProcessing.h>
#include <XPLMUtilities.h>

#include <CoreFoundation/CoreFoundation.h>
#include <cstring>
#include <string>

namespace {

constexpr const char* kName = "x-wasm";
constexpr const char* kSig = "com.yourname.x-wasm";
constexpr const char* kDesc = "X-Plane plugin embedding Wasmtime (C++)";

XPLMWindowID g_window = nullptr;

float flight_loop_cb(float, float, int, void*) {
  xwasm::dispatch().drain();
  return -1.0f;
}

std::string to_posix_path_from_xplm_system(const char* xplm_path) {
  if (!xplm_path || !*xplm_path) return {};
  CFStringRef hfs = CFStringCreateWithCString(kCFAllocatorDefault, xplm_path, kCFStringEncodingUTF8);
  if (!hfs) return {};
  CFURLRef url = CFURLCreateWithFileSystemPath(kCFAllocatorDefault, hfs, kCFURLHFSPathStyle, true);
  CFRelease(hfs);
  if (!url) return {};
  CFStringRef posix = CFURLCopyFileSystemPath(url, kCFURLPOSIXPathStyle);
  CFRelease(url);
  if (!posix) return {};

  char buf[2048] = {0};
  std::string out;
  if (CFStringGetCString(posix, buf, sizeof(buf), kCFStringEncodingUTF8)) out = buf;
  CFRelease(posix);
  return out;
}

std::string plugin_wasm_path() {
  char sys_path[1024] = {0};
  XPLMGetSystemPath(sys_path);
  std::string p = to_posix_path_from_xplm_system(sys_path);
  if (p.empty()) p = sys_path;
  if (!p.empty() && p.back() != '/') p.push_back('/');
  p += "Resources/plugins/x-wasm/wasm/guest.wasm";
  return p;
}

void draw_window_cb(XPLMWindowID inWindowID, void*) {
  int l, t, r, b;
  XPLMGetWindowGeometry(inWindowID, &l, &t, &r, &b);
  XPLMDrawTranslucentDarkBox(l, t, r, b);
  float white[] = {1.0f, 1.0f, 1.0f};
  XPLMDrawString(white, l + 12, t - 28,
                 const_cast<char*>("x-wasm: Hello World (window on plane load)"),
                 nullptr, xplmFont_Proportional);
}

int mouse_click_cb(XPLMWindowID, int, int, XPLMMouseStatus, void*) { return 1; }
void key_cb(XPLMWindowID, char, XPLMKeyFlags, char, void*, int) {}

void create_hello_window_if_needed() {
  if (g_window) return;
  g_window = XPLMCreateWindow(
      80, 760, 520, 700,
      1,
      draw_window_cb,
      key_cb,
      mouse_click_cb,
      nullptr);

  if (g_window) XPLMDebugString("[x-wasm] hello window created\n");
  else XPLMDebugString("[x-wasm] failed to create hello window\n");
}

void destroy_hello_window() {
  if (!g_window) return;
  XPLMDestroyWindow(g_window);
  g_window = nullptr;
  XPLMDebugString("[x-wasm] hello window destroyed\n");
}

} // namespace

PLUGIN_API int XPluginStart(char* outName, char* outSig, char* outDesc) {
  std::strncpy(outName, kName, 255); outName[255] = '\0';
  std::strncpy(outSig, kSig, 255); outSig[255] = '\0';
  std::strncpy(outDesc, kDesc, 255); outDesc[255] = '\0';

  xwasm::dispatch().set_main_thread();

  XPLMDebugString("[x-wasm] XPluginStart\n");
  if (!xwasm::runtime().init()) {
    XPLMDebugString("[x-wasm] runtime init failed\n");
    return 0;
  }

  const auto wasm_path = plugin_wasm_path();
  XPLMDebugString(("[x-wasm] wasm path: " + wasm_path + "\n").c_str());

  if (!xwasm::runtime().load_module_from_file(wasm_path)) {
    XPLMDebugString(("[x-wasm] failed to load wasm: " + wasm_path + "\n").c_str());
    return 0;
  }
  if (!xwasm::runtime().instantiate()) {
    XPLMDebugString("[x-wasm] wasm instantiate failed\n");
    return 0;
  }

  XPLMRegisterFlightLoopCallback(flight_loop_cb, -1.0f, nullptr);
  XPLMDebugString("[x-wasm] plugin started OK\n");
  return 1;
}

PLUGIN_API void XPluginStop(void) {
  destroy_hello_window();
  XPLMUnregisterFlightLoopCallback(flight_loop_cb, nullptr);
  XPLMDebugString("[x-wasm] XPluginStop\n");
}

PLUGIN_API int XPluginEnable(void) {
  XPLMDebugString("[x-wasm] XPluginEnable\n");
  xwasm::runtime().call_tick();
  return 1;
}

PLUGIN_API void XPluginDisable(void) {
  destroy_hello_window();
  XPLMDebugString("[x-wasm] XPluginDisable\n");
}

PLUGIN_API void XPluginReceiveMessage(XPLMPluginID, int inMessage, void*) {
  if (inMessage == XPLM_MSG_PLANE_LOADED) {
    XPLMDebugString("[x-wasm] XPLM_MSG_PLANE_LOADED\n");
    create_hello_window_if_needed();
    xwasm::runtime().call_export0("on_plane_loaded");
  } else if (inMessage == XPLM_MSG_PLANE_UNLOADED) {
    XPLMDebugString("[x-wasm] XPLM_MSG_PLANE_UNLOADED\n");
    destroy_hello_window();
  } else if (inMessage == XPLM_MSG_AIRPORT_LOADED) {
    xwasm::runtime().call_tick();
  }
}
