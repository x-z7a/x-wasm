cmake_minimum_required(VERSION 3.20)
project(x_wasm_cpp VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(XWASM_BUILD_TEST_WASM "Build sample wasm module" OFF)

# Point this at your local X-Plane SDK root (contains CHeaders)
set(XPLANE_SDK_ROOT "" CACHE PATH "Path to X-Plane SDK root")

# Point this at your local Wasmtime install prefix (contains include/ and lib/)
set(WASMTIME_ROOT "" CACHE PATH "Path to Wasmtime C API install root")

if(NOT EXISTS "${XPLANE_SDK_ROOT}/CHeaders/XPLM/XPLMPlugin.h")
  message(FATAL_ERROR "Set -DXPLANE_SDK_ROOT=... to your X-Plane SDK root")
endif()

find_path(WASMTIME_INCLUDE_DIR wasmtime.h
  HINTS "${WASMTIME_ROOT}/include" "/usr/local/include" "/opt/homebrew/include")

find_library(WASMTIME_LIB wasmtime
  HINTS "${WASMTIME_ROOT}/lib" "/usr/local/lib" "/opt/homebrew/lib")

if(NOT WASMTIME_INCLUDE_DIR OR NOT WASMTIME_LIB)
  message(FATAL_ERROR "Could not find Wasmtime C API. Set -DWASMTIME_ROOT=...")
endif()

add_library(x_wasm MODULE
  src/plugin.cpp
  src/main_thread_dispatch.cpp
  src/wasm_runtime.cpp
  src/xplm_host_bindings.cpp
)

target_include_directories(x_wasm PRIVATE
  include
  "${WASMTIME_INCLUDE_DIR}"
  "${XPLANE_SDK_ROOT}/CHeaders/XPLM"
  "${XPLANE_SDK_ROOT}/CHeaders/Widgets"
)

target_link_libraries(x_wasm PRIVATE "${WASMTIME_LIB}")

if(APPLE)
  # X-Plane expects mac.xpl with bundle-ish loadable module behavior
  set_target_properties(x_wasm PROPERTIES
    PREFIX ""
    SUFFIX ".xpl"
    OUTPUT_NAME "mac"
  )
endif()

# Optional: copy plugin into a real X-Plane plugin folder during build.
set(XPLANE_PLUGIN_OUT "" CACHE PATH "Optional destination plugin folder")
if(XPLANE_PLUGIN_OUT)
  add_custom_command(TARGET x_wasm POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "${XPLANE_PLUGIN_OUT}"
    COMMAND ${CMAKE_COMMAND} -E copy "$<TARGET_FILE:x_wasm>" "${XPLANE_PLUGIN_OUT}/$<TARGET_FILE_NAME:x_wasm>"
  )
endif()
