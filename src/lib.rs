use anyhow::Result;
use once_cell::sync::Lazy;
use std::os::raw::{c_char, c_int, c_void};
use std::sync::Mutex;
use wasmtime::{Engine, Linker, Module, Store};

struct XWasmRuntime {
    engine: Engine,
}

impl XWasmRuntime {
    fn new() -> Result<Self> {
        let mut config = wasmtime::Config::new();
        config.wasm_component_model(true);
        let engine = Engine::new(&config)?;
        Ok(Self { engine })
    }

    fn run_demo(&self) -> Result<i32> {
        let mut store = Store::new(&self.engine, ());
        let mut linker = Linker::new(&self.engine);

        linker.func_wrap("host", "log", |value: i32| {
            println!("[x-wasm] wasm log: {value}");
        })?;

        let wat = r#"(module
          (import "host" "log" (func $log (param i32)))
          (func (export "tick") (result i32)
            i32.const 42
            call $log
            i32.const 7))"#;

        let module = Module::new(&self.engine, wat)?;
        let instance = linker.instantiate(&mut store, &module)?;
        let tick = instance.get_typed_func::<(), i32>(&mut store, "tick")?;
        Ok(tick.call(&mut store, ())?)
    }
}

static RUNTIME: Lazy<Mutex<Option<XWasmRuntime>>> = Lazy::new(|| Mutex::new(None));
static PLUGIN_NAME: &[u8] = b"x-wasm\0";
static PLUGIN_SIG: &[u8] = b"com.yourname.x-wasm\0";
static PLUGIN_DESC: &[u8] = b"X-Plane plugin with embedded Wasmtime\0";


#[no_mangle]
pub unsafe extern "C" fn XPluginStart(
    out_name: *mut c_char,
    out_sig: *mut c_char,
    out_desc: *mut c_char,
) -> c_int {
    if !out_name.is_null() {
        std::ptr::copy_nonoverlapping(
            PLUGIN_NAME.as_ptr() as *const c_char,
            out_name,
            PLUGIN_NAME.len(),
        );
    }
    if !out_sig.is_null() {
        std::ptr::copy_nonoverlapping(
            PLUGIN_SIG.as_ptr() as *const c_char,
            out_sig,
            PLUGIN_SIG.len(),
        );
    }
    if !out_desc.is_null() {
        std::ptr::copy_nonoverlapping(
            PLUGIN_DESC.as_ptr() as *const c_char,
            out_desc,
            PLUGIN_DESC.len(),
        );
    }

    match XWasmRuntime::new() {
        Ok(rt) => {
            *RUNTIME.lock().expect("runtime mutex") = Some(rt);
            println!("[x-wasm] XPluginStart OK");
            1
        }
        Err(e) => {
            eprintln!("[x-wasm] failed to initialize runtime: {e:#}");
            0
        }
    }
}

#[no_mangle]
pub unsafe extern "C" fn XPluginStop() {
    *RUNTIME.lock().expect("runtime mutex") = None;
    println!("[x-wasm] XPluginStop");
}

#[no_mangle]
pub unsafe extern "C" fn XPluginEnable() -> c_int {
    println!("[x-wasm] XPluginEnable");
    1
}

#[no_mangle]
pub unsafe extern "C" fn XPluginDisable() {
    println!("[x-wasm] XPluginDisable");
}

#[no_mangle]
pub unsafe extern "C" fn XPluginReceiveMessage(_from: c_int, _message: c_int, _param: *mut c_void) {
    if let Some(runtime) = RUNTIME.lock().expect("runtime mutex").as_ref() {
        match runtime.run_demo() {
            Ok(v) => println!("[x-wasm] demo tick => {v}"),
            Err(e) => eprintln!("[x-wasm] demo tick failed: {e:#}"),
        }
    }
}
