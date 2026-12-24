#![cfg_attr(not(debug_assertions), windows_subsystem = "windows")]

use serde_json::{json, Value};
use std::io::{BufRead, BufReader, Write};
use std::process::{Child, ChildStdin, ChildStdout, Command, Stdio};
use std::sync::Mutex;
use tauri::Manager;
#[cfg(windows)]
use std::os::windows::process::CommandExt;

struct Engine {
    child: Child,
    input: ChildStdin,
    output: BufReader<ChildStdout>,
    sequence: u64,
}
impl Engine {
    fn spawn() -> Result<Self, String> {
        let directory = std::env::current_exe().map_err(|e| e.to_string())?;
        let bundled = directory.parent().ok_or("Missing application directory")?.join("resonvella-engine.exe");
        let executable = if bundled.is_file() { bundled } else {
            std::path::Path::new(env!("CARGO_MANIFEST_DIR")).join("binaries/resonvella-engine-x86_64-pc-windows-msvc.exe")
        };
        let mut command = Command::new(executable);
        command.arg("--serve").stdin(Stdio::piped()).stdout(Stdio::piped()).stderr(Stdio::null());
        #[cfg(windows)]
        command.creation_flags(0x08000000); // CREATE_NO_WINDOW
        let mut child = command.spawn().map_err(|e| format!("Could not start the audio engine: {e}"))?;
        let input = child.stdin.take().ok_or("Missing engine input")?;
        let output = BufReader::new(child.stdout.take().ok_or("Missing engine output")?);
        Ok(Self { child, input, output, sequence: 0 })
    }
    fn request(&mut self, method: &str, params: Value) -> Result<Value, String> {
        self.sequence += 1;
        let message = json!({"id": self.sequence, "method": method, "params": params});
        writeln!(self.input, "{message}").map_err(|e| format!("Audio engine connection lost: {e}"))?;
        self.input.flush().map_err(|e| e.to_string())?;
        let mut line = String::new();
        if self.output.read_line(&mut line).map_err(|e| e.to_string())? == 0 { return Err("The audio engine exited. Reopen Resonvella.".into()); }
        let response: Value = serde_json::from_str(&line).map_err(|e| e.to_string())?;
        if response["id"] != self.sequence { return Err("Engine response sequence mismatch".into()); }
        if response["ok"] != true { return Err(response["error"].as_str().unwrap_or("Audio engine request failed").to_owned()); }
        Ok(response["result"].clone())
    }
}
impl Drop for Engine {
    fn drop(&mut self) {
        let _ = writeln!(self.input, "{}", json!({"id": 0, "method": "shutdown"}));
        let _ = self.input.flush();
        // The engine also stops on stdin EOF. Closing the preview explicitly stops audio.
        for _ in 0..40 {
            if matches!(self.child.try_wait(), Ok(Some(_))) { return; }
            std::thread::sleep(std::time::Duration::from_millis(25));
        }
        let _ = self.child.kill();
        let _ = self.child.wait();
    }
}
struct Bridge(Mutex<Option<Engine>>);
#[tauri::command]
async fn engine_request(method: String, params: Option<Value>, state: tauri::State<'_, Bridge>) -> Result<Value, String> {
    const METHODS: [&str; 7] = ["devices", "status", "parameters", "start", "stop", "load_music", "music_transport"];
    if !METHODS.contains(&method.as_str()) { return Err("Unsupported audio command".into()); }
    let mut guard = state.0.lock().map_err(|_| "Engine state unavailable")?;
    if guard.is_none() { *guard = Some(Engine::spawn()?); }
    guard.as_mut().ok_or("Engine unavailable")?.request(&method, params.unwrap_or_else(|| json!({})))
}
fn main() {
    tauri::Builder::default()
        .plugin(tauri_plugin_dialog::init())
        .manage(Bridge(Mutex::new(None)))
        .invoke_handler(tauri::generate_handler![engine_request])
        .setup(|app| {
            let executable = std::env::current_exe()?;
            let directory = executable.parent().ok_or("Missing application directory")?;
            let workspace = directory.ancestors().find(|path| path.join("PRODUCT.md").is_file())
                .unwrap_or(directory);
            let profile = workspace.join("work/webview-profile");
            std::fs::create_dir_all(&profile)?;
            tauri::WebviewWindowBuilder::from_config(app, &app.config().app.windows[0])?
                .data_directory(profile).build()?;
            Ok(())
        })
        .build(tauri::generate_context!())
        .expect("Resonvella desktop initialization failed")
        .run(|app, event| {
            if let tauri::RunEvent::Exit = event {
                if let Ok(mut engine) = app.state::<Bridge>().0.lock() { engine.take(); }
            }
        });
}
