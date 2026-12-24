mod disc;
mod extract;
mod gui;
mod manifest;

use std::path::PathBuf;
use std::process::ExitCode;

use clap::Parser;

use extract::{run_extract, ExtractOptions};

#[derive(Parser, Debug)]
#[command(
    name = "ac-installer",
    about = "Extract and verify Armored Core USA PlayStation disc images (.chd, .cue, .bin)."
)]
struct Cli {
    /// Path to .chd, .cue, or .bin disc image (MODE2/2352)
    image: Option<PathBuf>,

    /// Output directory (default: assets/<game>)
    #[arg(long, value_name = "DIR")]
    out: Option<PathBuf>,

    /// Assert detected game id (ac1, pp, or moa)
    #[arg(long, value_parser = ["ac1", "pp", "moa"])]
    game: Option<String>,

    /// Hash and verify without extracting files
    #[arg(long)]
    verify_only: bool,

    /// Write hash-only manifest to PATH
    #[arg(long, value_name = "PATH")]
    write_manifest: Option<PathBuf>,

    /// Launch the graphical installer window
    #[arg(long)]
    gui: bool,
}

fn main() -> ExitCode {
    if std::env::args_os().len() == 1 {
        if let Err(err) = gui::run_gui() {
            eprintln!("error: {err}");
            return ExitCode::FAILURE;
        }
        return ExitCode::SUCCESS;
    }

    let cli = Cli::parse();
    if cli.gui {
        if let Err(err) = gui::run_gui() {
            eprintln!("error: {err}");
            return ExitCode::FAILURE;
        }
        return ExitCode::SUCCESS;
    }

    let Some(input) = cli.image else {
        eprintln!("error: missing disc image path (run with no arguments for the GUI, or --help for usage)");
        return ExitCode::FAILURE;
    };

    let opts = ExtractOptions {
        input,
        out_dir: cli.out,
        forced_game: cli.game,
        verify_only: cli.verify_only,
        write_manifest: cli.write_manifest.clone(),
    };

    let mut last_bucket: i32 = -1;
    let res = run_extract(&opts, &mut |ev| {
        let bucket = (ev.fraction * 10.0) as i32;
        if ev.fraction == 0.0 || ev.fraction >= 1.0 || bucket > last_bucket {
            last_bucket = bucket;
            println!("[{:3}%] {}", (ev.fraction * 100.0).round() as i32, ev.message);
        }
    });

    match res {
        Ok(ok) => {
            if let Some(mp) = cli.write_manifest {
                println!(
                    "Wrote manifest: {} ({} entries)",
                    mp.display(),
                    ok.summary.file_count
                );
            } else if cli.verify_only {
                println!(
                    "Verified OK: {} ({}, {} files)",
                    ok.summary.game_title, ok.summary.boot_name, ok.summary.file_count
                );
            } else if let Some(out_dir) = ok.out_dir {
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
                        out_dir.join("fdat").display()
                    );
                }
                println!(
                    "Wrote disc index: {}",
                    out_dir.join("disc_index.txt").display()
                );
            }
            ExitCode::SUCCESS
        }
        Err(err) => {
            eprintln!("error: {err}");
            ExitCode::FAILURE
        }
    }
}
