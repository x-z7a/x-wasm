@external("xplm", "debug_string")
declare function xplm_debug_string(ptr: i32, len: i32): void;

const tickMsg = String.UTF8.encode("[js] tick() hello from AssemblyScript\n", false);
const loadedMsg = String.UTF8.encode("[js] on_plane_loaded() fired\n", false);

export function tick(): void {
  xplm_debug_string(changetype<i32>(tickMsg), tickMsg.byteLength);
}

export function on_plane_loaded(): void {
  xplm_debug_string(changetype<i32>(loadedMsg), loadedMsg.byteLength);
}
