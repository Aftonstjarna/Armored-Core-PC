use std::ffi::{c_char, c_float, c_int, c_void, CStr, CString};
use std::panic::catch_unwind;
use std::path::PathBuf;
use std::ptr;
use std::sync::Mutex;

use crate::disc::{extract_chd_to_cue_bin, DirectDisc, MODE2_XA_SIZE};
use crate::extract::{run_extract, ExtractOptions};
#[cfg(feature = "gui")]
use crate::gui::{run_gui_with_config, GuiConfig, GuiLaunchMode, SettingsPreset};
use crate::manifest::SectorMode;
use crate::undub::{run_install_undub, UndubOptions};

pub const AC_INSTALLER_CANCELLED: c_int = 0;
pub const AC_INSTALLER_LAUNCH_DIR: c_int = 1;
pub const AC_INSTALLER_LAUNCH_DISC: c_int = 2;
pub const AC_INSTALLER_ERROR: c_int = -1;

pub const AC_INSTALLER_PRESET_KEEP: c_int = 0;
pub const AC_INSTALLER_PRESET_MODERN: c_int = 1;
pub const AC_INSTALLER_PRESET_ORIGINAL: c_int = 2;

#[repr(C)]
#[derive(Debug, Clone, Copy)]
pub struct AcInstallerOptions {
    pub preset: c_int,
    pub portable: c_int,
    pub apply_options: c_int,
    pub game_id: *const c_char,
    pub exe_dir: *const c_char,
    pub data_dir: *const c_char,
}

impl Default for AcInstallerOptions {
    fn default() -> Self {
        Self {
            preset: AC_INSTALLER_PRESET_KEEP,
            portable: 0,
            apply_options: 0,
            game_id: ptr::null(),
            exe_dir: ptr::null(),
            data_dir: ptr::null(),
        }
    }
}

#[cfg(feature = "gui")]
fn preset_from_c(v: c_int) -> SettingsPreset {
    match v {
        AC_INSTALLER_PRESET_MODERN => SettingsPreset::Modern,
        AC_INSTALLER_PRESET_ORIGINAL => SettingsPreset::Original,
        _ => SettingsPreset::Keep,
    }
}

#[cfg(feature = "gui")]
fn preset_to_c(p: SettingsPreset) -> c_int {
    match p {
        SettingsPreset::Keep => AC_INSTALLER_PRESET_KEEP,
        SettingsPreset::Modern => AC_INSTALLER_PRESET_MODERN,
        SettingsPreset::Original => AC_INSTALLER_PRESET_ORIGINAL,
    }
}

struct AcDiscHandle(Mutex<DirectDisc>);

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
/// Returns AC_INSTALLER_LAUNCH_DIR (1) to boot from an extracted assets dir,
/// AC_INSTALLER_LAUNCH_DISC (2) to read directly from a disc image,
/// AC_INSTALLER_CANCELLED (0) if closed without launching, or
/// AC_INSTALLER_ERROR (-1) on failure.
#[cfg(feature = "gui")]
#[no_mangle]
pub extern "C" fn ac_installer_run_gui(
    default_out_dir: *const c_char,
    first_run: c_int,
    out_path_buf: *mut c_char,
    out_path_buf_len: usize,
    opts: *mut AcInstallerOptions,
) -> c_int {
    let default_out = unsafe { cstr_to_path(default_out_dir) };
    let (initial_preset, initial_portable, game_id, exe_dir, data_dir) = if !opts.is_null() {
        unsafe {
            let gid = if !(*opts).game_id.is_null() {
                CStr::from_ptr((*opts).game_id)
                    .to_str()
                    .ok()
                    .filter(|s| !s.is_empty())
                    .map(|s| s.to_string())
            } else {
                None
            };
            (
                preset_from_c((*opts).preset),
                (*opts).portable != 0,
                gid,
                cstr_to_path((*opts).exe_dir),
                cstr_to_path((*opts).data_dir),
            )
        }
    } else {
        (SettingsPreset::Keep, false, None, None, None)
    };
    let res = catch_unwind(|| {
        let cfg = GuiConfig {
            default_out_dir: default_out,
            first_run: first_run != 0,
            embedded: true,
            initial_preset,
            initial_portable,
            game_id,
            exe_dir,
            data_dir,
        };
        run_gui_with_config(cfg)
    });
    match res {
        Ok(Ok(exit)) => {
            if let Some(ref p) = exit.path {
                unsafe {
                    write_cstr_buf(out_path_buf, out_path_buf_len, &p.to_string_lossy());
                }
            }
            if !opts.is_null() {
                unsafe {
                    (*opts).preset = preset_to_c(exit.preset);
                    (*opts).portable = if exit.portable { 1 } else { 0 };
                    (*opts).apply_options = if exit.apply_options { 1 } else { 0 };
                }
            }
            match exit.mode {
                GuiLaunchMode::ExtractedDir => AC_INSTALLER_LAUNCH_DIR,
                GuiLaunchMode::DirectDisc => AC_INSTALLER_LAUNCH_DISC,
                GuiLaunchMode::None => AC_INSTALLER_CANCELLED,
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

#[cfg(not(feature = "gui"))]
#[no_mangle]
pub extern "C" fn ac_installer_run_gui(
    _default_out_dir: *const c_char,
    _first_run: c_int,
    _out_path_buf: *mut c_char,
    _out_path_buf_len: usize,
    _opts: *mut AcInstallerOptions,
) -> c_int {
    eprintln!("[installer] built without desktop GUI");
    AC_INSTALLER_ERROR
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

fn format_undub_summary(ok: &crate::undub::UndubResult) -> String {
    let size_mb = ok.total_bytes as f64 / (1024.0 * 1024.0);
    if ok.locale_code == "pt-br" {
        format!(
            "Installed PT-BR subtitles, font, menus, briefings, and strings ({size_mb:.1} MB) -> {}",
            ok.out_dir.display()
        )
    } else if ok.menus_installed {
        format!(
            "Installed {} voice XA, {} FMV STR, spliced COM voice FDAT.T, JP subtitles/font, and JP menus ({size_mb:.1} MB) -> {}",
            ok.xa_count,
            ok.str_count,
            ok.out_dir.display()
        )
    } else if ok.jp_subs_installed {
        format!(
            "Installed {} voice XA, {} ending STR, spliced COM voice FDAT.T, and JP subtitles/font ({size_mb:.1} MB) -> {}",
            ok.xa_count,
            ok.str_count,
            ok.out_dir.display()
        )
    } else if ok.fdat_installed {
        format!(
            "Installed {} voice XA, {} ending STR, and COM voice FDAT.T ({size_mb:.1} MB) -> {}",
            ok.xa_count,
            ok.str_count,
            ok.out_dir.display()
        )
    } else {
        format!(
            "Installed {} voice XA and {} ending STR files ({size_mb:.1} MB) -> {}",
            ok.xa_count,
            ok.str_count,
            ok.out_dir.display()
        )
    }
}

pub type AcInstallerProgressFn =
    Option<unsafe extern "C" fn(fraction: c_float, message: *const c_char, user_data: *mut c_void)>;

/// Install a locale pack overlay with progress reporting and output code/message buffers.
/// Returns 0 on success, 1 on error.
#[no_mangle]
pub unsafe extern "C" fn ac_installer_install_locale_ex(
    disc_path: *const c_char,
    patch_path: *const c_char,
    base_disc_path: *const c_char,
    out_dir: *const c_char,
    progress_cb: AcInstallerProgressFn,
    user_data: *mut c_void,
    out_code_buf: *mut c_char,
    out_code_buf_len: usize,
    out_msg_buf: *mut c_char,
    out_msg_buf_len: usize,
) -> c_int {
    write_cstr_buf(out_code_buf, out_code_buf_len, "");
    write_cstr_buf(out_msg_buf, out_msg_buf_len, "");

    let Some(disc) = cstr_to_path(disc_path) else {
        write_cstr_buf(out_msg_buf, out_msg_buf_len, "Missing disc image path.");
        return 1;
    };
    let patch = cstr_to_path(patch_path);
    let base_disc = cstr_to_path(base_disc_path);
    let Some(out) = cstr_to_path(out_dir) else {
        write_cstr_buf(out_msg_buf, out_msg_buf_len, "Missing output directory path.");
        return 1;
    };
    let ud_addr = user_data as usize;

    let res = catch_unwind(|| {
        let opts = UndubOptions {
            disc_path: disc,
            patch_path: patch,
            base_disc_path: base_disc,
            out_dir: out,
        };
        run_install_undub(&opts, &mut |ev| {
            if let Some(cb) = progress_cb {
                if let Ok(cmsg) = CString::new(ev.message.replace('\0', " ")) {
                    cb(ev.fraction, cmsg.as_ptr(), ud_addr as *mut c_void);
                }
            }
        })
    });
    match res {
        Ok(Ok(ok)) => {
            write_cstr_buf(out_code_buf, out_code_buf_len, &ok.locale_code);
            write_cstr_buf(out_msg_buf, out_msg_buf_len, &format_undub_summary(&ok));
            0
        }
        Ok(Err(err)) => {
            write_cstr_buf(out_msg_buf, out_msg_buf_len, &err);
            1
        }
        Err(_) => {
            write_cstr_buf(
                out_msg_buf,
                out_msg_buf_len,
                "Unexpected panic during locale pack install.",
            );
            1
        }
    }
}

/// Install a locale pack overlay (Japan retail disc, PT-BR fan translation disc, USA + .xdelta
/// UNDUB patch, or pre-patched disc image). Returns 0 on success, 1 on error.
#[no_mangle]
pub extern "C" fn ac_installer_install_undub_cli(
    disc_path: *const c_char,
    patch_path: *const c_char,
    base_disc_path: *const c_char,
    out_dir: *const c_char,
) -> c_int {
    let Some(disc) = (unsafe { cstr_to_path(disc_path) }) else {
        eprintln!("[installer] missing disc image path");
        return 1;
    };
    let patch = unsafe { cstr_to_path(patch_path) };
    let base_disc = unsafe { cstr_to_path(base_disc_path) };
    let Some(out) = (unsafe { cstr_to_path(out_dir) }) else {
        eprintln!("[installer] missing output directory path");
        return 1;
    };

    let res = catch_unwind(|| {
        let opts = UndubOptions {
            disc_path: disc,
            patch_path: patch,
            base_disc_path: base_disc,
            out_dir: out,
        };
        let mut last_bucket: i32 = -1;
        run_install_undub(&opts, &mut |ev| {
            let bucket = (ev.fraction * 10.0) as i32;
            if ev.fraction == 0.0 || ev.fraction >= 1.0 || bucket > last_bucket {
                last_bucket = bucket;
                println!("[{:3}%] {}", (ev.fraction * 100.0).round() as i32, ev.message);
            }
        })
    });
    match res {
        Ok(Ok(ok)) => {
            println!("{}", format_undub_summary(&ok));
            0
        }
        Ok(Err(err)) => {
            eprintln!("error: {err}");
            1
        }
        Err(_) => {
            eprintln!("error: unexpected panic during locale pack install");
            1
        }
    }
}

/// Open an Armored Core (USA) disc image (.chd, .cue, or .bin) for direct sector reading.
#[no_mangle]
pub extern "C" fn ac_disc_open(
    image_path: *const c_char,
    err_buf: *mut c_char,
    err_buf_len: usize,
) -> *mut c_void {
    let Some(path) = (unsafe { cstr_to_path(image_path) }) else {
        unsafe {
            write_cstr_buf(err_buf, err_buf_len, "missing disc image path");
        }
        return ptr::null_mut();
    };
    match catch_unwind(|| DirectDisc::open(&path, true)) {
        Ok(Ok(disc)) => Box::into_raw(Box::new(AcDiscHandle(Mutex::new(disc)))) as *mut c_void,
        Ok(Err(err)) => {
            unsafe {
                write_cstr_buf(err_buf, err_buf_len, &err);
            }
            ptr::null_mut()
        }
        Err(_) => {
            unsafe {
                write_cstr_buf(err_buf, err_buf_len, "unexpected panic opening disc image");
            }
            ptr::null_mut()
        }
    }
}

#[no_mangle]
pub extern "C" fn ac_disc_close(handle: *mut c_void) {
    if !handle.is_null() {
        let _ = catch_unwind(|| unsafe {
            drop(Box::from_raw(handle as *mut AcDiscHandle));
        });
    }
}

#[no_mangle]
pub extern "C" fn ac_disc_file_count(handle: *const c_void) -> c_int {
    if handle.is_null() {
        return -1;
    }
    match catch_unwind(|| unsafe {
        let h = &*(handle as *const AcDiscHandle);
        let guard = h.0.lock().ok()?;
        Some(guard.files().len() as c_int)
    }) {
        Ok(Some(n)) => n,
        _ => -1,
    }
}

#[no_mangle]
pub extern "C" fn ac_disc_get_file(
    handle: *const c_void,
    index: c_int,
    lba_out: *mut c_int,
    sectors_out: *mut c_int,
    size_out: *mut c_int,
    is_xa_out: *mut c_int,
    path_buf: *mut c_char,
    path_buf_len: usize,
) -> c_int {
    if handle.is_null() || index < 0 {
        return -1;
    }
    match catch_unwind(|| unsafe {
        let h = &*(handle as *const AcDiscHandle);
        let guard = h.0.lock().ok()?;
        let f = guard.files().get(index as usize)?;
        if !lba_out.is_null() {
            *lba_out = f.lba as c_int;
        }
        if !sectors_out.is_null() {
            *sectors_out = f.sectors as c_int;
        }
        if !size_out.is_null() {
            *size_out = f.size as c_int;
        }
        if !is_xa_out.is_null() {
            *is_xa_out = if f.mode == SectorMode::Xa { 1 } else { 0 };
        }
        write_cstr_buf(path_buf, path_buf_len, &f.path);
        Some(0)
    }) {
        Ok(Some(rc)) => rc,
        _ => -1,
    }
}

#[no_mangle]
pub extern "C" fn ac_disc_read_sector(
    handle: *mut c_void,
    lba: c_int,
    is_xa: c_int,
    body_2336: *mut u8,
) -> c_int {
    if handle.is_null() || body_2336.is_null() || lba < 0 {
        return -1;
    }
    match catch_unwind(|| unsafe {
        let h = &*(handle as *mut AcDiscHandle);
        let mut guard = h.0.lock().ok()?;
        let slice = std::slice::from_raw_parts_mut(body_2336, MODE2_XA_SIZE);
        let buf: &mut [u8; MODE2_XA_SIZE] = slice.try_into().ok()?;
        guard.read_sector_body(lba as u32, is_xa != 0, buf).ok()?;
        Some(0)
    }) {
        Ok(Some(rc)) => rc,
        _ => -1,
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn installer_constants_and_options_default() {
        let opts = AcInstallerOptions::default();
        assert_eq!(opts.preset, AC_INSTALLER_PRESET_KEEP);
        assert_eq!(opts.portable, 0);
        assert_eq!(opts.apply_options, 0);
        assert_eq!(AC_INSTALLER_CANCELLED, 0);
        assert_eq!(AC_INSTALLER_LAUNCH_DIR, 1);
        assert_eq!(AC_INSTALLER_LAUNCH_DISC, 2);
        assert_eq!(AC_INSTALLER_ERROR, -1);
    }

    #[cfg(feature = "gui")]
    #[test]
    fn preset_c_roundtrip_and_fallback() {
        assert_eq!(preset_from_c(AC_INSTALLER_PRESET_KEEP), SettingsPreset::Keep);
        assert_eq!(preset_from_c(AC_INSTALLER_PRESET_MODERN), SettingsPreset::Modern);
        assert_eq!(preset_from_c(AC_INSTALLER_PRESET_ORIGINAL), SettingsPreset::Original);
        assert_eq!(preset_from_c(-1), SettingsPreset::Keep);
        assert_eq!(preset_from_c(99), SettingsPreset::Keep);

        assert_eq!(preset_to_c(SettingsPreset::Keep), AC_INSTALLER_PRESET_KEEP);
        assert_eq!(preset_to_c(SettingsPreset::Modern), AC_INSTALLER_PRESET_MODERN);
        assert_eq!(preset_to_c(SettingsPreset::Original), AC_INSTALLER_PRESET_ORIGINAL);
    }
}
