@external("xplm", "debug_string")
declare function xplm_debug_string(ptr: i32, len: i32): void;

@external("xplm", "create_window")
declare function xplm_create_window(left: i32, top: i32, right: i32, bottom: i32): i32;

@external("xplm", "destroy_window")
declare function xplm_destroy_window(windowId: i32): void;

@external("xplm", "draw_translucent_dark_box")
declare function xplm_draw_box(left: i32, top: i32, right: i32, bottom: i32): void;

@external("xplm", "draw_string")
declare function xplm_draw_string(x: i32, y: i32, ptr: i32, len: i32): void;

let windowId: i32 = 0;

const tickMsg = String.UTF8.encode("[js] tick() hello from AssemblyScript\n", false);
const loadedMsg = String.UTF8.encode("[js] on_plane_loaded() creating window\n", false);
const unloadedMsg = String.UTF8.encode("[js] on_plane_unloaded() destroying window\n", false);
const helloMsg = String.UTF8.encode("Hello World from wasm window", false);

export function tick(): void {
  xplm_debug_string(changetype<i32>(tickMsg), tickMsg.byteLength);
}

export function on_plane_loaded(): void {
  xplm_debug_string(changetype<i32>(loadedMsg), loadedMsg.byteLength);
  if (windowId == 0) {
    windowId = xplm_create_window(80, 760, 520, 700);
  }
}

export function on_plane_unloaded(): void {
  xplm_debug_string(changetype<i32>(unloadedMsg), unloadedMsg.byteLength);
  if (windowId != 0) {
    xplm_destroy_window(windowId);
    windowId = 0;
  }
}

export function on_plugin_disable(): void {
  if (windowId != 0) {
    xplm_destroy_window(windowId);
    windowId = 0;
  }
}

export function on_plugin_stop(): void {
  if (windowId != 0) {
    xplm_destroy_window(windowId);
    windowId = 0;
  }
}

export function on_window_draw(drawWindowId: i32): void {
  if (drawWindowId != windowId || windowId == 0) return;

  xplm_draw_box(80, 760, 520, 700);
  xplm_draw_string(92, 732, changetype<i32>(helloMsg), helloMsg.byteLength);
}
