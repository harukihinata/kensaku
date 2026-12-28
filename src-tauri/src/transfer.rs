#[cfg(windows)]
unsafe extern "C" {
    fn planner_transfer(
        owner: *mut std::ffi::c_void,
        names: *const u16,
        bytes: usize,
        drag: i32,
    ) -> i32;
}

#[tauri::command]
pub async fn transfer_files(
    window: tauri::WebviewWindow,
    paths: Vec<String>,
    drag: bool,
) -> Result<(), String> {
    #[cfg(not(windows))]
    {
        let _ = (window, paths, drag);
        Err("Windows only".into())
    }
    #[cfg(windows)]
    {
        // Validate outside the UI thread, especially for disconnected shares.
        let names = tauri::async_runtime::spawn_blocking(move || {
            if paths.is_empty() {
                return Err("请选择文件".to_string());
            }
            let mut names = Vec::new();
            for path in paths {
                if path.contains('\0') || !std::path::Path::new(&path).is_absolute() {
                    return Err("无效文件路径".to_string());
                }
                std::fs::metadata(&path)
                    .map_err(|e| format!("文件不存在、共享盘断开或无权访问：{path} ({e})"))?;
                names.extend(path.encode_utf16());
                names.push(0);
            }
            names.push(0);
            Ok(names)
        }).await.map_err(|e| e.to_string())??;
        let (tx, rx) = std::sync::mpsc::channel();
        let owner = window.clone();
        window.run_on_main_thread(move || {
            let ok = owner.hwnd().is_ok_and(|hwnd| unsafe {
                planner_transfer(hwnd.0.cast(), names.as_ptr(), names.len() * 2, drag.into()) != 0
            });
            let _ = tx.send(ok);
        }).map_err(|e| e.to_string())?;
        let ok = tauri::async_runtime::spawn_blocking(move || rx.recv().unwrap_or(false))
            .await.map_err(|e| e.to_string())?;
        match (ok, drag) {
            (true, _) => Ok(()),
            (false, true) => Err("无法启动文件拖拽，请重试".into()),
            _ => Err("无法写入剪贴板，请稍后重试".into()),
        }
    }
}
