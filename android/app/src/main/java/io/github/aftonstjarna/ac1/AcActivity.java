package io.github.aftonstjarna.ac1;

import android.app.AlertDialog;
import android.app.ProgressDialog;
import android.content.Context;
import android.content.Intent;
import android.database.Cursor;
import android.net.Uri;
import android.os.Build;
import android.os.VibrationEffect;
import android.os.Vibrator;
import android.os.VibratorManager;
import android.provider.OpenableColumns;
import android.util.Log;

import org.libsdl.app.SDLActivity;

import java.io.File;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.OutputStream;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.atomic.AtomicInteger;
import java.util.concurrent.atomic.AtomicReference;

public class AcActivity extends SDLActivity {
    private static final String TAG = "AC1";
    private static final int REQ_PICK_DISC = 0x41C1;

    private final AtomicReference<CountDownLatch> pendingLatch = new AtomicReference<>(null);
    private final AtomicReference<String> pendingResult = new AtomicReference<>("");
    private final AtomicInteger pendingPreset = new AtomicInteger(1); /* 1=Modern, 2=Original */

    @Override
    protected String[] getLibraries() {
        return new String[] { "main" };
    }

    /**
     * Called from native code (host/android_bridge.c) on the SDL thread when no disc or
     * extracted assets are found on first run. Returns "<preset>|<path>" or "" if cancelled.
     */
    public String pickDiscBlocking(final String defaultOutDir) {
        final CountDownLatch latch = new CountDownLatch(1);
        pendingResult.set("");
        pendingPreset.set(1);
        pendingLatch.set(latch);

        runOnUiThread(() -> showFirstRunDialog(latch));

        try {
            latch.await();
        } catch (InterruptedException e) {
            Thread.currentThread().interrupt();
            pendingLatch.set(null);
            return "";
        }
        return pendingResult.get();
    }

    private void showFirstRunDialog(final CountDownLatch latch) {
        final String[] presets = new String[] {
            "Modern (Recommended)",
            "Original"
        };
        final int[] chosen = new int[] { 0 };

        new AlertDialog.Builder(this)
            .setTitle("Armored Core Setup")
            .setSingleChoiceItems(presets, 0, (dialog, which) -> chosen[0] = which)
            .setPositiveButton("Select Disc Image", (dialog, which) -> {
                pendingPreset.set(chosen[0] == 1 ? 2 : 1);
                Intent intent = new Intent(Intent.ACTION_OPEN_DOCUMENT);
                intent.addCategory(Intent.CATEGORY_OPENABLE);
                intent.setType("*/*");
                try {
                    startActivityForResult(intent, REQ_PICK_DISC);
                } catch (Exception ex) {
                    Log.e(TAG, "Failed to launch document picker", ex);
                    finishPick(latch, "");
                }
            })
            .setNegativeButton("Cancel", (dialog, which) -> finishPick(latch, ""))
            .setCancelable(false)
            .show();
    }

    @Override
    protected void onActivityResult(int requestCode, int resultCode, Intent data) {
        if (requestCode != REQ_PICK_DISC) {
            super.onActivityResult(requestCode, resultCode, data);
            return;
        }
        final CountDownLatch latch = pendingLatch.get();
        if (latch == null) {
            return;
        }
        if (resultCode != RESULT_OK || data == null || data.getData() == null) {
            finishPick(latch, "");
            return;
        }
        final Uri uri = data.getData();
        copyPickedUriAsync(uri, latch);
    }

    private void copyPickedUriAsync(final Uri uri, final CountDownLatch latch) {
        final ProgressDialog progress = new ProgressDialog(this);
        progress.setMessage("Importing disc image...");
        progress.setCancelable(false);
        progress.show();

        new Thread(() -> {
            String result = "";
            try {
                File baseDir = getExternalFilesDir(null);
                if (baseDir == null) {
                    baseDir = getFilesDir();
                }
                File discDir = new File(baseDir, "disc");
                if (!discDir.exists() && !discDir.mkdirs()) {
                    throw new IllegalStateException("Cannot create directory: " + discDir);
                }
                String name = sanitizeFileName(queryDisplayName(uri));
                File dst = new File(discDir, name);
                try (InputStream in = getContentResolver().openInputStream(uri);
                     OutputStream out = new FileOutputStream(dst)) {
                    if (in == null) {
                        throw new IllegalStateException("Unable to open selected file stream");
                    }
                    byte[] buf = new byte[256 * 1024];
                    int n;
                    while ((n = in.read(buf)) >= 0) {
                        out.write(buf, 0, n);
                    }
                }
                result = pendingPreset.get() + "|" + dst.getAbsolutePath();
            } catch (Exception ex) {
                Log.e(TAG, "Disc import failed", ex);
            } finally {
                final String finalResult = result;
                runOnUiThread(() -> {
                    try {
                        progress.dismiss();
                    } catch (Exception ignored) {
                    }
                    finishPick(latch, finalResult);
                });
            }
        }, "ac1-disc-import").start();
    }

    private void finishPick(CountDownLatch latch, String value) {
        pendingResult.set(value != null ? value : "");
        pendingLatch.set(null);
        latch.countDown();
    }

    /**
     * Trigger a short tactile click from native touch controls.
     */
    public void hapticTick(final int durationMs) {
        try {
            Vibrator vib = null;
            if (Build.VERSION.SDK_INT >= 31) {
                VibratorManager vm = (VibratorManager) getSystemService(Context.VIBRATOR_MANAGER_SERVICE);
                if (vm != null) {
                    vib = vm.getDefaultVibrator();
                }
            } else {
                vib = (Vibrator) getSystemService(Context.VIBRATOR_SERVICE);
            }
            if (vib == null || !vib.hasVibrator()) {
                return;
            }
            int ms = Math.max(1, Math.min(durationMs, 80));
            if (Build.VERSION.SDK_INT >= 29 && ms <= 12) {
                vib.vibrate(VibrationEffect.createPredefined(VibrationEffect.EFFECT_TICK));
            } else if (Build.VERSION.SDK_INT >= 26) {
                vib.vibrate(VibrationEffect.createOneShot(ms, VibrationEffect.DEFAULT_AMPLITUDE));
            } else {
                vib.vibrate(ms);
            }
        } catch (Exception ex) {
            Log.w(TAG, "hapticTick ignored", ex);
        }
    }

    private String queryDisplayName(Uri uri) {
        String name = "disc.chd";
        Cursor c = null;
        try {
            c = getContentResolver().query(uri, new String[] { OpenableColumns.DISPLAY_NAME }, null, null, null);
            if (c != null && c.moveToFirst()) {
                int idx = c.getColumnIndex(OpenableColumns.DISPLAY_NAME);
                if (idx >= 0) {
                    String s = c.getString(idx);
                    if (s != null && !s.isEmpty()) {
                        name = s;
                    }
                }
            }
        } catch (Exception ignored) {
        } finally {
            if (c != null) {
                c.close();
            }
        }
        return name;
    }

    private static String sanitizeFileName(String name) {
        String cleaned = name.replaceAll("[^A-Za-z0-9._-]", "_");
        return cleaned.isEmpty() ? "disc.chd" : cleaned;
    }
}
