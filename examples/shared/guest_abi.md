# Guest ABI details

## Import

```wat
(import "xplm" "debug_string" (func $debug_string (param i32 i32)))
```

`ptr,len` refer to UTF-8 bytes in guest memory.

## Export

```wat
(memory (export "memory") 1)
(func (export "tick"))
```

## Threading expectations

Your guest may run from non-main thread contexts in the future.
Any main-thread-only XPLM call is safely marshaled by host queue.
From guest perspective, imports are synchronous.
