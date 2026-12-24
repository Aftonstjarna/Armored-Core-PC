use std::ffi::{c_char, c_int, CStr};
use std::panic::catch_unwind;
use std::path::PathBuf;
use std::ptr;

use crate::disc::extract_chd_to_cue_bin;
use crate::extract::{run_extract, ExtractOptions};
use crate::gui::{run_gui_with_config, GuiConfig};

pub const AC_INSTALLER_CANCELLED: c_int = 0;
pub const AC_INSTALLER_LAUNCH: c_int = 1;
pub const AC_INSTALLER_ERROR: c_int = -1;

unsafe fn cstr_to_path(ptr: *const c_char) -> Option<PathBuf> {
    if ptr.is_null() {
        return None;
    }
    let s = CStr::from_ptr(ptr).to_str().ok()?;
    if s.is_empty() {
        return None;
    }
    Some(PathBuf::from(s))
}

unsafe fn write_cstr_buf(buf: *mut c_char, buf_len: usize, text: &str) {
    if buf.is_null() || buf_len == 0 {
        return;
    }
    let bytes = text.as_bytes();
    let copy_len = bytes.len().min(buf_len - 1);
    ptr::copy_nonoverlapping(bytes.as_ptr(), buf as *mut u8, copy_len);
    *buf.add(copy_len) = 0;
}

/// Launch the embedded installer GUI.
/// Returns AC_INSTALLER_LAUNCH (1) if the user clicked "Launch Game",
/// AC_INSTALLER_CANCELLED (0) if closed without launching, or
/// AC_INSTALLER_ERROR (-1) on failure.
#[no_mangle]
pub extern "C" fn ac_installer_run_gui(
    default_out_dir: *const c_char,
    first_run: c_int,
    out_dir_buf: *mut c_char,
    out_dir_buf_len: usize,
) -> c_int {
    let default_out = unsafe { cstr_to_path(default_out_dir) };
    let res = catch_unwind(|| {
        let cfg = GuiConfig {
            default_out_dir: default_out,
            first_run: first_run != 0,
            embedded: true,
        };
        run_gui_with_config(cfg)
    });
    match res {
        Ok(Ok(exit)) => {
            if let Some(ref dir) = exit.extracted_dir {
                unsafe {
                    write_cstr_buf(out_dir_buf, out_dir_buf_len, &dir.to_string_lossy());
                }
            }
            if exit.launch_game {
                AC_INSTALLER_LAUNCH
            } else {
                AC_INSTALLER_CANCELLED
            }
        }
        Ok(Err(err)) => {
            eprintln!("[installer] {err}");
            AC_INSTALLER_ERROR
        }
        Err(_) => {
            eprintln!("[installer] unexpected panic in installer GUI");
            AC_INSTALLER_ERROR
        }
    }
}

/// Run disc asset extraction or verification headlessly (CLI mode).
/// Returns 0 on success, 1 on error.
#[no_mangle]
pub extern "C" fn ac_installer_extract_cli(
    image_path: *const c_char,
    out_dir: *const c_char,
    verify_only: c_int,
) -> c_int {
    let Some(input) = (unsafe { cstr_to_path(image_path) }) else {
        eprintln!("[installer] missing disc image path");
        return 1;
    };
    let out = unsafe { cstr_to_path(out_dir) };
    let verify = verify_only != 0;

    let res = catch_unwind(|| {
        let opts = ExtractOptions {
            input,
            out_dir: if verify { None } else { out },
            forced_game: None,
            verify_only: verify,
            write_manifest: None,
        };
        let mut last_bucket: i32 = -1;
        run_extract(&opts, &mut |ev| {
            let bucket = (ev.fraction * 10.0) as i32;
            if ev.fraction == 0.0 || ev.fraction >= 1.0 || bucket > last_bucket {
                last_bucket = bucket;
                println!("[{:3}%] {}", (ev.fraction * 100.0).round() as i32, ev.message);
            }
        })
    });
    match res {
        Ok(Ok(ok)) => {
            if verify {
                println!(
                    "Verified OK: {} ({}, {} files)",
                    ok.summary.game_title, ok.summary.boot_name, ok.summary.file_count
                );
            } else if let Some(dir) = ok.out_dir {
                println!(
                    "Detected {}: {} ({}), {} files",
                    ok.summary.game,
                    ok.summary.boot_name,
                    ok.summary.boot_sha1,
                    ok.summary.file_count
                );
                if ok.fdat_count > 0 {
                    println!(
                        "Unpacked {} entries from GG/COM/FDAT.T -> {}",
                        ok.fdat_count,
                        dir.join("fdat").display()
                    );
                }
                println!("Wrote disc index: {}", dir.join("disc_index.txt").display());
            }
            0
        }
        Ok(Err(err)) => {
            eprintln!("error: {err}");
            1
        }
        Err(_) => {
            eprintln!("error: unexpected panic during extraction");
            1
        }
    }
}

/// Extract a .chd disc image to .cue/.bin headlessly (like chdman extractcd).
/// Returns 0 on success, 1 on error.
#[no_mangle]
pub extern "C" fn ac_installer_extract_chd_cli(
    chd_path: *const c_char,
    out_path: *const c_char,
) -> c_int {
    let Some(input) = (unsafe { cstr_to_path(chd_path) }) else {
        eprintln!("[installer] missing .chd path");
        return 1;
    };
    let is_chd = input
        .extension()
        .and_then(|s| s.to_str())
        .map(|s| s.eq_ignore_ascii_case("chd"))
        .unwrap_or(false);
    if !is_chd {
        eprintln!("error: --extract-cd requires a .chd input file: {}", input.display());
        return 1;
    }
    let out = unsafe { cstr_to_path(out_path) };

    let res = catch_unwind(|| {
        let mut last_bucket: i32 = -1;
        extract_chd_to_cue_bin(&input, out.as_deref(), &mut |fraction, msg| {
            let bucket = (fraction * 10.0) as i32;
            if fraction == 0.0 || fraction >= 1.0 || bucket > last_bucket {
                last_bucket = bucket;
                println!("[{:3}%] {}", (fraction * 100.0).round() as i32, msg);
            }
        })
    });
    match res {
        Ok(Ok(ok)) => {
            let size_mb = ok.total_bytes as f64 / (1024.0 * 1024.0);
            println!(
                "Extracted {} track(s), {} frames ({:.1} MB):\n  CUE: {}\n  BIN: {}",
                ok.track_count,
                ok.total_frames,
                size_mb,
                ok.cue_path.display(),
                ok.bin_path.display()
            );
            0
        }
        Ok(Err(err)) => {
            eprintln!("error: {err}");
            1
        }
        Err(_) => {
            eprintln!("error: unexpected panic during CHD extraction");
            1
        }
    }
}
