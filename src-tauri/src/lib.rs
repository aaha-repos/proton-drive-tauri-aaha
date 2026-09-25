//! Proton Drive (AAHA) — a minimal Tauri shell around https://drive.proton.me.
//!
//! Security model:
//! - The remote Proton pages get **no** Tauri IPC: no capabilities are granted to
//!   remote origins and `withGlobalTauri` is off, so page JavaScript cannot call
//!   into Rust or the local system.
//! - Only HTTPS `proton.me` (and subdomains) load in-app. Everything else is handed
//!   to the system browser/mail client, and non-web schemes are refused.
//! - Proton Docs/Sheets popups open as related WebKit windows (same session and
//!   opener relationship), which Proton's editor bootstrap relies on.
//! - Downloads go to the XDG Downloads folder with non-clobbering names, and a
//!   local desktop notification reports when each one finishes (nothing leaves
//!   the machine; it is a D-Bus call to the desktop's notification service).
//! - No AAHA analytics, crash reporting, or update pings exist in this code.

pub mod notice;
pub mod policy;

use std::sync::atomic::{AtomicUsize, Ordering};

use policy::Decision;
use tauri::webview::{DownloadEvent, NewWindowFeatures, NewWindowResponse};
use tauri::{AppHandle, Manager, Runtime, Url, WebviewUrl, WebviewWindow, WebviewWindowBuilder};
use tauri_plugin_opener::OpenerExt;

pub const START_URL: &str = "https://drive.proton.me/";
pub const PRODUCT_NAME: &str = "Proton Drive";

static WINDOW_COUNTER: AtomicUsize = AtomicUsize::new(0);

fn open_external<R: Runtime>(app: &AppHandle<R>, url: &Url) {
    if policy::classify(url) != Decision::External {
        return;
    }
    if let Err(error) = app.opener().open_url(url.as_str(), None::<&str>) {
        eprintln!("[external] could not open link: {error}");
    }
}

/// Builds a Proton window with the full policy attached. Popups created by the
/// page recurse through here so every window gets the same guards.
fn build_window<R: Runtime>(
    app: &AppHandle<R>,
    label: &str,
    url: Url,
    features: Option<NewWindowFeatures>,
) -> tauri::Result<WebviewWindow<R>> {
    let nav_app = app.clone();
    let popup_app = app.clone();
    let dl_app = app.clone();

    let mut builder = WebviewWindowBuilder::new(app, label, WebviewUrl::External(url))
        .title(PRODUCT_NAME)
        .inner_size(1360.0, 860.0)
        .min_inner_size(800.0, 560.0)
        .on_navigation(move |url| match policy::classify(url) {
            Decision::Internal => true,
            Decision::External => {
                open_external(&nav_app, url);
                false
            }
            Decision::Deny => false,
        })
        .on_new_window(move |url, features| match policy::classify(&url) {
            Decision::Internal => {
                let n = WINDOW_COUNTER.fetch_add(1, Ordering::Relaxed) + 1;
                // Start blank; WebKit loads the requested URL into the related view.
                let blank = Url::parse("about:blank").expect("static URL");
                match build_window(&popup_app, &format!("popup-{n}"), blank, Some(features)) {
                    Ok(window) => NewWindowResponse::Create { window },
                    Err(error) => {
                        eprintln!("[window] could not open popup: {error}");
                        NewWindowResponse::Deny
                    }
                }
            }
            Decision::External => {
                open_external(&popup_app, &url);
                NewWindowResponse::Deny
            }
            Decision::Deny => NewWindowResponse::Deny,
        })
        .on_document_title_changed(|window, title| {
            let title = if title.trim().is_empty() {
                PRODUCT_NAME.to_string()
            } else {
                title
            };
            let _ = window.set_title(&title);
        })
        .on_download(move |_webview, event| {
            match event {
                // wry already picks ~/Downloads/<name> without overwriting;
                // remember it so completion can be checked per download.
                DownloadEvent::Requested { url, destination } => {
                    notice::remember(url.as_str(), destination);
                }
                DownloadEvent::Finished { url, path, success } => {
                    let (path, success) = notice::resolve(url.as_str(), path, success);
                    if !success {
                        eprintln!("[download] a download did not complete");
                    }
                    notice::download_finished(&dl_app, path.as_deref(), success);
                }
                _ => {}
            }
            true
        });

    if let Some(features) = features {
        builder = builder.window_features(features);
    }

    builder.build()
}

pub fn run() {
    tauri::Builder::default()
        .plugin(tauri_plugin_single_instance::init(|app, _argv, _cwd| {
            if let Some(window) = app.get_webview_window("main") {
                let _ = window.unminimize();
                let _ = window.show();
                let _ = window.set_focus();
            }
        }))
        .plugin(tauri_plugin_opener::init())
        .setup(|app| {
            let start = Url::parse(START_URL).expect("static URL");
            build_window(app.handle(), "main", start, None)?;
            Ok(())
        })
        .run(tauri::generate_context!())
        .expect("error while running Proton Drive (AAHA)");
}
