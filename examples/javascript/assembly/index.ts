// Host import
@external("xplm", "debug_string")
declare function xplm_debug_string(ptr: i32, len: i32): void;

const msg = String.UTF8.encode("[js] hello from AssemblyScript tick()\n", false);

export function tick(): void {
  xplm_debug_string(changetype<i32>(msg), msg.byteLength);
}
