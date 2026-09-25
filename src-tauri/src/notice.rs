//! Local "download finished" notifications via the freedesktop notification
//! service (KDE Plasma, GNOME, etc.). Clicking "Show in folder" reveals the
//! file in the system file manager. Nothing is sent over the network.

use std::collections::HashMap;
use std::path::{Path, PathBuf};
use std::sync::{Mutex, OnceLock};
use std::thread;

use notify_rust::{Hint, Notification, Timeout};
use tauri::{AppHandle, Runtime};
use tauri_plugin_opener::OpenerExt;

const ICON: &str = "proton-drive-aaha";
const DESKTOP_ENTRY: &str = "proton-drive-aaha";
const SHOW_ACTION: &str = "show";

fn pending() -> &'static Mutex<HashMap<String, PathBuf>> {
    static PENDING: OnceLock<Mutex<HashMap<String, PathBuf>>> = OnceLock::new();
    PENDING.get_or_init(|| Mutex::new(HashMap::new()))
}

/// Records where a requested download will be written.
pub fn remember(url: &str, destination: &Path) {
    if let Ok(mut map) = pending().lock() {
        map.insert(url.to_owned(), destination.to_path_buf());
    }
}

/// Decides the real outcome of a finished download.
///
/// wry's WebKitGTK backend shares one "failed" flag across every download, so
/// after a single failure it reports all later downloads as failed with no
/// path. The file we asked WebKit to write is the ground truth instead.
pub fn resolve(url: &str, path: Option<PathBuf>, success: bool) -> (Option<PathBuf>, bool) {
    let recorded = pending().lock().ok().and_then(|mut map| map.remove(url));
    let candidate = path.or(recorded);
    let exists = candidate.as_deref().is_some_and(|p| p.is_file());
    (candidate, success || exists)
}

/// Title and body text for a finished download. Kept separate for testing.
pub fn message(path: Option<&Path>, success: bool) -> (String, String) {
    let name = path
        .and_then(|p| p.file_name())
        .map(|n| n.to_string_lossy().into_owned());
    match (success, name) {
        (true, Some(name)) => ("Download complete".into(), format!("{name} saved to Downloads")),
        (true, None) => ("Download complete".into(), "Saved to Downloads".into()),
        (false, Some(name)) => ("Download failed".into(), format!("{name} could not be saved")),
        (false, None) => ("Download failed".into(), "The file could not be saved".into()),
    }
}

pub fn download_finished<R: Runtime>(app: &AppHandle<R>, path: Option<&Path>, success: bool) {
    let (summary, body) = message(path, success);
    let reveal = if success { path.map(Path::to_path_buf) } else { None };
    let app = app.clone();
    // The notification call and waiting for a click must not block the UI thread.
    thread::spawn(move || {
        let mut n = Notification::new();
        n.appname("Proton Drive")
            .summary(&summary)
            .body(&body)
            .icon(ICON)
            .hint(Hint::DesktopEntry(DESKTOP_ENTRY.into()))
            .timeout(Timeout::Default);
        if reveal.is_some() {
            n.action(SHOW_ACTION, "Show in folder");
        }
        match n.show() {
            Ok(handle) => {
                if let Some(file) = reveal {
                    handle.wait_for_action(|action| {
                        if action == SHOW_ACTION {
                            if let Err(error) = app.opener().reveal_item_in_dir(&file) {
                                eprintln!("[download] could not open folder: {error}");
                            }
                        }
                    });
                }
            }
            Err(error) => eprintln!("[download] notification unavailable: {error}"),
        }
    });
}

#[cfg(test)]
mod tests {
    use super::message;
    use std::path::Path;

    #[test]
    fn names_the_saved_file() {
        let (t, b) = message(Some(Path::new("/home/u/Downloads/report (1).pdf")), true);
        assert_eq!(t, "Download complete");
        assert_eq!(b, "report (1).pdf saved to Downloads");
    }

    #[test]
    fn reports_failures() {
        let (t, _) = message(Some(Path::new("/tmp/x.bin")), false);
        assert_eq!(t, "Download failed");
        let (t, b) = message(None, false);
        assert_eq!(t, "Download failed");
        assert_eq!(b, "The file could not be saved");
    }

    #[test]
    fn trusts_the_written_file_over_a_stale_failure_flag() {
        let dir = std::env::temp_dir().join(format!("aaha-dl-{}", std::process::id()));
        std::fs::create_dir_all(&dir).unwrap();
        let file = dir.join("saved.txt");
        std::fs::write(&file, b"ok").unwrap();
        super::remember("blob:https://drive.proton.me/1", &file);
        let (path, ok) = super::resolve("blob:https://drive.proton.me/1", None, false);
        assert!(ok);
        assert_eq!(path.as_deref(), Some(file.as_path()));
        let missing = dir.join("missing.txt");
        super::remember("blob:https://drive.proton.me/2", &missing);
        assert!(!super::resolve("blob:https://drive.proton.me/2", None, false).1);
        std::fs::remove_dir_all(&dir).unwrap();
    }

    #[test]
    fn handles_missing_path() {
        assert_eq!(message(None, true).1, "Saved to Downloads");
    }
}
