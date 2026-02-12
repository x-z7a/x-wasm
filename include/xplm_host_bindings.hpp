#pragma once

#include <wasmtime.h>

namespace xwasm {

bool register_xplm_host_bindings(wasmtime_linker_t* linker);

} // namespace xwasm
