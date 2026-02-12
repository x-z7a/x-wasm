#include "xplm_host_bindings.hpp"

#include "main_thread_dispatch.hpp"
#include "wasm_runtime.hpp"

#include <XPLMDisplay.h>
#include <XPLMGraphics.h>
#include <XPLMUtilities.h>
#include <wasmtime.h>

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <string>
#include <unordered_map>

namespace xwasm {

namespace {

std::mutex g_win_mu;
std::unordered_map<int, XPLMWindowID> g_windows;
int g_next_window_id = 1;
thread_local int g_drawing_window_id = 0;

XPLMWindowID get_window(int id) {
  std::scoped_lock lk(g_win_mu);
  auto it = g_windows.find(id);
  return it == g_windows.end() ? nullptr : it->second;
}

void put_window(int id, XPLMWindowID w) {
  std::scoped_lock lk(g_win_mu);
  g_windows[id] = w;
}

void erase_window(int id) {
  std::scoped_lock lk(g_win_mu);
  g_windows.erase(id);
}

int alloc_window_id() {
  std::scoped_lock lk(g_win_mu);
  return g_next_window_id++;
}

std::string read_guest_utf8(wasmtime_caller_t* caller, uint32_t ptr, uint32_t len) {
  wasmtime_extern_t mem_ext;
  if (!wasmtime_caller_export_get(caller, "memory", 6, &mem_ext)) return {};
  if (mem_ext.kind != WASMTIME_EXTERN_MEMORY) return {};

  auto* ctx = wasmtime_caller_context(caller);
  uint8_t* base = wasmtime_memory_data(ctx, &mem_ext.of.memory);
  size_t size = wasmtime_memory_data_size(ctx, &mem_ext.of.memory);

  if (ptr > size) return {};
  const size_t avail = size - ptr;
  const size_t n = std::min<size_t>(len, avail);
  return std::string(reinterpret_cast<char*>(base + ptr), n);
}

void draw_cb(XPLMWindowID, void* refcon) {
  const int wid = static_cast<int>(reinterpret_cast<intptr_t>(refcon));
  g_drawing_window_id = wid;
  runtime().call_export1_i32("on_window_draw", wid);
  g_drawing_window_id = 0;
}

int mouse_cb(XPLMWindowID, int, int, XPLMMouseStatus, void*) { return 1; }
void key_cb(XPLMWindowID, char, XPLMKeyFlags, char, void*, int) {}

static wasm_functype_t* make_functype(size_t nparams, size_t nresults) {
  wasm_valtype_vec_t params;
  wasm_valtype_vec_new_uninitialized(&params, nparams);
  for (size_t i = 0; i < nparams; ++i) params.data[i] = wasm_valtype_new_i32();

  wasm_valtype_vec_t results;
  wasm_valtype_vec_new_uninitialized(&results, nresults);
  for (size_t i = 0; i < nresults; ++i) results.data[i] = wasm_valtype_new_i32();

  return wasm_functype_new(&params, &results);
}

static wasm_trap_t* host_debug_string(void*, wasmtime_caller_t* caller, const wasmtime_val_t* args,
                                      size_t nargs, wasmtime_val_t*, size_t) {
  if (nargs != 2 || args[0].kind != WASMTIME_I32 || args[1].kind != WASMTIME_I32) return nullptr;
  const auto msg = read_guest_utf8(caller, (uint32_t)args[0].of.i32, (uint32_t)args[1].of.i32);
  dispatch().call_sync([&] { XPLMDebugString(msg.c_str()); });
  return nullptr;
}

static wasm_trap_t* host_env_abort(void*, wasmtime_caller_t*, const wasmtime_val_t* args,
                                   size_t nargs, wasmtime_val_t*, size_t) {
  std::string line = "[x-wasm] env.abort called";
  if (nargs == 4) {
    line += " (line=" + std::to_string(args[2].of.i32) + ", col=" + std::to_string(args[3].of.i32) + ")";
  }
  line += "\n";
  dispatch().call_sync([&] { XPLMDebugString(line.c_str()); });
  return nullptr;
}

// xplm.create_window(left,top,right,bottom) -> i32
static wasm_trap_t* host_create_window(void*, wasmtime_caller_t*, const wasmtime_val_t* args,
                                       size_t nargs, wasmtime_val_t* results, size_t nresults) {
  if (nargs != 4 || nresults != 1) return nullptr;

  const int left = args[0].of.i32;
  const int top = args[1].of.i32;
  const int right = args[2].of.i32;
  const int bottom = args[3].of.i32;

  int out_id = 0;
  dispatch().call_sync([&] {
    const int wid = alloc_window_id();
    XPLMWindowID win = XPLMCreateWindow(left, top, right, bottom, 1, draw_cb, key_cb, mouse_cb,
                                        reinterpret_cast<void*>(static_cast<intptr_t>(wid)));
    if (win) {
      put_window(wid, win);
      out_id = wid;
      XPLMDebugString("[x-wasm] wasm created window\n");
    }
  });

  results[0].kind = WASMTIME_I32;
  results[0].of.i32 = out_id;
  return nullptr;
}

// xplm.destroy_window(windowId)
static wasm_trap_t* host_destroy_window(void*, wasmtime_caller_t*, const wasmtime_val_t* args,
                                        size_t nargs, wasmtime_val_t*, size_t) {
  if (nargs != 1) return nullptr;
  const int wid = args[0].of.i32;
  dispatch().call_sync([&] {
    XPLMWindowID win = get_window(wid);
    if (win) {
      XPLMDestroyWindow(win);
      erase_window(wid);
      XPLMDebugString("[x-wasm] wasm destroyed window\n");
    }
  });
  return nullptr;
}

// xplm.draw_translucent_dark_box(left,top,right,bottom)
static wasm_trap_t* host_draw_box(void*, wasmtime_caller_t*, const wasmtime_val_t* args,
                                  size_t nargs, wasmtime_val_t*, size_t) {
  if (nargs != 4) return nullptr;
  if (g_drawing_window_id == 0) return nullptr;
  XPLMDrawTranslucentDarkBox(args[0].of.i32, args[1].of.i32, args[2].of.i32, args[3].of.i32);
  return nullptr;
}

// xplm.draw_string(x,y,ptr,len)
static wasm_trap_t* host_draw_string(void*, wasmtime_caller_t* caller, const wasmtime_val_t* args,
                                     size_t nargs, wasmtime_val_t*, size_t) {
  if (nargs != 4) return nullptr;
  if (g_drawing_window_id == 0) return nullptr;

  const int x = args[0].of.i32;
  const int y = args[1].of.i32;
  const auto msg = read_guest_utf8(caller, (uint32_t)args[2].of.i32, (uint32_t)args[3].of.i32);

  float white[] = {1.0f, 1.0f, 1.0f};
  XPLMDrawString(white, x, y, const_cast<char*>(msg.c_str()), nullptr, xplmFont_Proportional);
  return nullptr;
}

static bool define_func_checked(wasmtime_linker_t* linker, const char* module, const char* name,
                                wasm_functype_t* ty, wasmtime_func_callback_t cb) {
  wasmtime_error_t* err = wasmtime_linker_define_func(linker,
                                                       module, std::strlen(module),
                                                       name, std::strlen(name),
                                                       ty, cb, nullptr, nullptr);
  wasm_functype_delete(ty);
  if (!err) return true;

  wasm_byte_vec_t msg;
  wasmtime_error_message(err, &msg);
  std::string s(msg.data, msg.size);
  wasm_byte_vec_delete(&msg);
  wasmtime_error_delete(err);
  std::string out = "[x-wasm] binding error " + std::string(module) + "::" + name + ": " + s + "\n";
  XPLMDebugString(out.c_str());
  return false;
}

} // namespace

bool register_xplm_host_bindings(wasmtime_linker_t* linker) {
  return
      define_func_checked(linker, "xplm", "debug_string", make_functype(2, 0), host_debug_string) &&
      define_func_checked(linker, "env", "abort", make_functype(4, 0), host_env_abort) &&
      define_func_checked(linker, "xplm", "create_window", make_functype(4, 1), host_create_window) &&
      define_func_checked(linker, "xplm", "destroy_window", make_functype(1, 0), host_destroy_window) &&
      define_func_checked(linker, "xplm", "draw_translucent_dark_box", make_functype(4, 0), host_draw_box) &&
      define_func_checked(linker, "xplm", "draw_string", make_functype(4, 0), host_draw_string);
}

} // namespace xwasm
