(module
  (import "xplm" "debug_string" (func $debug_string (param i32 i32)))
  (memory (export "memory") 1)
  (data (i32.const 1024) "[py] fallback wasm guest says hi\\0a")
  (func (export "tick")
    i32.const 1024
    i32.const 32
    call $debug_string))
