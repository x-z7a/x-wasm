package main

import "unsafe"

//go:wasmimport xplm debug_string
func debugString(ptr uint32, len uint32)

var msg = []byte("[go] hello from TinyGo tick()\n")

//export tick
func tick() {
	debugString(uint32(uintptr(unsafe.Pointer(&msg[0]))), uint32(len(msg)))
}

func main() {}
