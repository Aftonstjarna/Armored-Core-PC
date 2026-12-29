package io.github.aftonstjarna.ac1;

import android.app.AlertDialog;
import android.app.ProgressDialog;
import android.content.Context;
import android.content.Intent;
import android.database.Cursor;
import android.graphics.Color;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.os.VibrationEffect;
import android.os.Vibrator;
import android.os.VibratorManager;
import android.provider.OpenableColumns;
import android.util.Log;
import android.view.DisplayCutout;
import android.view.View;
import android.view.WindowInsets;
import android.widget.RelativeLayout;

import com.ast.retrotouch.RetroTouchAdapter;
import com.ast.retrotouch.RetroTouchButtonShape;
import com.ast.retrotouch.RetroTouchButtonStyle;
import com.ast.retrotouch.RetroTouchColors;
import com.ast.retrotouch.RetroTouchControl;
import com.ast.retrotouch.RetroTouchDpadStyle;
import com.ast.retrotouch.RetroTouchIcon;
import com.ast.retrotouch.RetroTouchLayout;
import com.ast.retrotouch.RetroTouchLook;
import com.ast.retrotouch.RetroTouchMode;
import com.ast.retrotouch.RetroTouchSkin;
import com.ast.retrotouch.RetroTouchStickListener;
import com.ast.retrotouch.RetroTouchView;

import org.libsdl.app.SDLActivity;

import java.io.File;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.OutputStream;
import java.util.ArrayList;
import java.util.List;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.atomic.AtomicInteger;
import java.util.concurrent.atomic.AtomicReference;

public class AcActivity extends SDLActivity {
    private static final String TAG = "AC1";
    private static final int REQ_PICK_DISC = 0x41C1;
    private static final int REQ_PICK_LOCALE = 0x41C2;

    private final AtomicReference<CountDownLatch> pendingLatch = new AtomicReference<>(null);
    private final AtomicReference<String> pendingResult = new AtomicReference<>("");
    private final AtomicInteger pendingPreset = new AtomicInteger(1); /* 1=Modern, 2=Original */

    private String localeBaseDiscPath = "";
    private String localeRootDir = "";
    private CountDownLatch localeFirstRunLatch = null;
    private int localeFirstRunPreset = 1;
    private String localeFirstRunDiscPath = "";
    private ProgressDialog localeProgressDialog = null;

    private RetroTouchView retroTouch;
    private volatile boolean touchHapticsEnabled = true;

    private native void nativeTouchAction(String actionId, boolean pressed);
    private native void nativeTouchMove(float x, float y);
    private native void nativeTouchStick(String actionId, float x, float y);
    private native void nativeTouchLook(float dx, float dy);
    private native void nativeTouchEditorChanged(boolean editing);
    private native void nativeTouchReset();
    private native String nativeInstallLocale(String filePath, boolean isPatch, String baseDiscPath, String localeRootDir);

    private final class TouchBridge extends RetroTouchAdapter implements RetroTouchStickListener {
        @Override
        public void onAction(String actionId, boolean pressed) {
            if (pressed && touchHapticsEnabled) {
                hapticTick(8);
            }
            try {
                nativeTouchAction(actionId, pressed);
            } catch (UnsatisfiedLinkError ignored) {
            }
        }

        @Override
        public void onMove(float x, float y) {
            try {
                nativeTouchMove(x, y);
            } catch (UnsatisfiedLinkError ignored) {
            }
        }

        @Override
        public void onStick(String actionId, float x, float y) {
            try {
                nativeTouchStick(actionId, x, y);
            } catch (UnsatisfiedLinkError ignored) {
            }
        }

        @Override
        public void onLook(float deltaX, float deltaY) {
            try {
                nativeTouchLook(deltaX, deltaY);
            } catch (UnsatisfiedLinkError ignored) {
            }
        }

        @Override
        public void onEditorStateChanged(boolean editing) {
            try {
                nativeTouchEditorChanged(editing);
            } catch (UnsatisfiedLinkError ignored) {
            }
        }
    }

    @Override
    protected String[] getLibraries() {
        return new String[] { "main" };
    }

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        initRetroTouch();
    }

    private void initRetroTouch() {
        if (mLayout == null || retroTouch != null) {
            return;
        }
        retroTouch = new RetroTouchView(this);

        /* Register PS1 buttons plus optional right stick and pause-menu button. */
        retroTouch.registerAction("l1", "L1");
        retroTouch.registerAction("l2", "L2");
        retroTouch.registerAction("r1", "R1");
        retroTouch.registerAction("r2", "R2");
        retroTouch.registerAction("triangle", "TRI", null, RetroTouchIcon.SYMBOL_TRIANGLE);
        retroTouch.registerAction("circle", "CIR", null, RetroTouchIcon.SYMBOL_CIRCLE);
        retroTouch.registerAction("cross", "X", null, RetroTouchIcon.SYMBOL_CROSS);
        retroTouch.registerAction("square", "SQ", null, RetroTouchIcon.SYMBOL_SQUARE);
        retroTouch.registerAction("select", "SELECT");
        retroTouch.registerAction("start", "START");
        retroTouch.registerAction("menu", "MENU", null, RetroTouchIcon.MENU);
        retroTouch.registerStickAction("rstick", "R", null, null);

        retroTouch.setButtonShape("l1", RetroTouchButtonShape.BUMPER);
        retroTouch.setButtonShape("r1", RetroTouchButtonShape.BUMPER);
        retroTouch.setButtonShape("l2", RetroTouchButtonShape.TRIGGER);
        retroTouch.setButtonShape("r2", RetroTouchButtonShape.TRIGGER);
        retroTouch.setButtonShape("select", RetroTouchButtonShape.CAPSULE);
        retroTouch.setButtonAspect("select", 2.1f);
        retroTouch.setButtonShape("start", RetroTouchButtonShape.CAPSULE);
        retroTouch.setButtonAspect("start", 2.1f);
        retroTouch.setButtonShape("menu", RetroTouchButtonShape.CAPSULE);
        retroTouch.setButtonAspect("menu", 1.8f);

        RetroTouchColors psDark = new RetroTouchColors(
                Color.rgb(25, 25, 28),
                Color.rgb(60, 60, 66),
                Color.rgb(115, 115, 125),
                Color.rgb(215, 215, 222)).withBorderWidth(0.05f);

        RetroTouchSkin ps1Skin = new RetroTouchSkin("ps1", "PS1", RetroTouchButtonStyle.ICONS)
                .setDefaultColors(psDark)
                .setDpadStyle(RetroTouchDpadStyle.FOUR_BUTTONS)
                .setDpadIcons(RetroTouchIcon.ARROW_UP, RetroTouchIcon.ARROW_DOWN,
                        RetroTouchIcon.ARROW_LEFT, RetroTouchIcon.ARROW_RIGHT)
                .setMoveStickLook(new RetroTouchLook().withLabel("L"))
                .setLook("rstick", new RetroTouchLook().withLabel("R"))
                .setLook("triangle", new RetroTouchLook()
                        .withIcon(RetroTouchIcon.SYMBOL_TRIANGLE)
                        .withColors(psDark.withIconColor(Color.rgb(86, 204, 157))))
                .setLook("circle", new RetroTouchLook()
                        .withIcon(RetroTouchIcon.SYMBOL_CIRCLE)
                        .withColors(psDark.withIconColor(Color.rgb(235, 102, 118))))
                .setLook("cross", new RetroTouchLook()
                        .withIcon(RetroTouchIcon.SYMBOL_CROSS)
                        .withColors(psDark.withIconColor(Color.rgb(110, 150, 235))))
                .setLook("square", new RetroTouchLook()
                        .withIcon(RetroTouchIcon.SYMBOL_SQUARE)
                        .withColors(psDark.withIconColor(Color.rgb(220, 130, 210))))
                .setLook("l1", new RetroTouchLook().withLabel("L1").withShape(RetroTouchButtonShape.BUMPER))
                .setLook("r1", new RetroTouchLook().withLabel("R1").withShape(RetroTouchButtonShape.BUMPER))
                .setLook("l2", new RetroTouchLook().withLabel("L2").withShape(RetroTouchButtonShape.TRIGGER))
                .setLook("r2", new RetroTouchLook().withLabel("R2").withShape(RetroTouchButtonShape.TRIGGER))
                .setLook("select", new RetroTouchLook().withLabel("SELECT").withShape(RetroTouchButtonShape.CAPSULE).withAspect(2.1f))
                .setLook("start", new RetroTouchLook().withLabel("START").withShape(RetroTouchButtonShape.CAPSULE).withAspect(2.1f))
                .setLook("menu", new RetroTouchLook().withIcon(RetroTouchIcon.MENU).withShape(RetroTouchButtonShape.CAPSULE).withAspect(1.8f));

        RetroTouchSkin labelsSkin = new RetroTouchSkin("labels", "LABELS", RetroTouchButtonStyle.LABELS)
                .setMoveStickLook(new RetroTouchLook().withLabel("L"))
                .setLook("rstick", new RetroTouchLook().withLabel("R"))
                .setLook("l1", new RetroTouchLook().withLabel("L1").withShape(RetroTouchButtonShape.BUMPER))
                .setLook("r1", new RetroTouchLook().withLabel("R1").withShape(RetroTouchButtonShape.BUMPER))
                .setLook("l2", new RetroTouchLook().withLabel("L2").withShape(RetroTouchButtonShape.TRIGGER))
                .setLook("r2", new RetroTouchLook().withLabel("R2").withShape(RetroTouchButtonShape.TRIGGER))
                .setLook("select", new RetroTouchLook().withLabel("SELECT").withShape(RetroTouchButtonShape.CAPSULE).withAspect(2.1f))
                .setLook("start", new RetroTouchLook().withLabel("START").withShape(RetroTouchButtonShape.CAPSULE).withAspect(2.1f))
                .setLook("menu", new RetroTouchLook().withLabel("MENU").withShape(RetroTouchButtonShape.CAPSULE).withAspect(1.8f));

        retroTouch.registerSkin(ps1Skin);
        retroTouch.registerSkin(labelsSkin);
        retroTouch.setDefaultSkin("ps1");

        List<RetroTouchControl> gameplay = new ArrayList<>();
        gameplay.add(RetroTouchControl.lookZone("look", 0.72f, 0.52f, 0.54f, 0.82f));
        gameplay.add(RetroTouchControl.moveStick("move", 0.14f, 0.74f, 0.24f));
        gameplay.add(RetroTouchControl.dPad("dpad", 0.14f, 0.42f, 0.20f));
        gameplay.add(RetroTouchControl.button("btn_l2", "l2", "L2", 0.08f, 0.14f, 0.12f));
        gameplay.add(RetroTouchControl.button("btn_l1", "l1", "L1", 0.20f, 0.14f, 0.095f));
        gameplay.add(RetroTouchControl.button("btn_r1", "r1", "R1", 0.80f, 0.14f, 0.095f));
        gameplay.add(RetroTouchControl.button("btn_r2", "r2", "R2", 0.92f, 0.14f, 0.12f));
        gameplay.add(RetroTouchControl.button("btn_tri", "triangle", "TRI", 0.85f, 0.50f, 0.135f));
        gameplay.add(RetroTouchControl.button("btn_sq", "square", "SQ", 0.76f, 0.67f, 0.135f));
        gameplay.add(RetroTouchControl.button("btn_cir", "circle", "CIR", 0.94f, 0.67f, 0.135f));
        gameplay.add(RetroTouchControl.button("btn_x", "cross", "X", 0.85f, 0.83f, 0.135f));
        gameplay.add(RetroTouchControl.button("btn_sel", "select", "SELECT", 0.40f, 0.11f, 0.075f,
                null, RetroTouchButtonShape.CAPSULE, 2.1f));
        gameplay.add(RetroTouchControl.button("btn_menu", "menu", "MENU", 0.50f, 0.11f, 0.075f,
                null, RetroTouchButtonShape.CAPSULE, 1.8f));
        gameplay.add(RetroTouchControl.button("btn_sta", "start", "START", 0.60f, 0.11f, 0.075f,
                null, RetroTouchButtonShape.CAPSULE, 2.1f));

        retroTouch.setGameplayLayout(new RetroTouchLayout("ac1_gameplay_v1", gameplay));
        retroTouch.setLookWhileHoldingAction("square", true);
        retroTouch.setLookWhileHoldingAction("cross", true);
        retroTouch.setAutoHideOnController(false);
        retroTouch.setLookSensitivity(1.0f);
        retroTouch.setMode(RetroTouchMode.OFF);
        retroTouch.setListener(new TouchBridge());

        if (Build.VERSION.SDK_INT >= 28) {
            retroTouch.setOnApplyWindowInsetsListener(new View.OnApplyWindowInsetsListener() {
                @Override
                public WindowInsets onApplyWindowInsets(View view, WindowInsets insets) {
                    DisplayCutout cutout = insets.getDisplayCutout();
                    if (cutout == null) {
                        retroTouch.setSafeInsets(0, 0, 0, 0);
                    } else {
                        retroTouch.setSafeInsets(cutout.getSafeInsetLeft(), cutout.getSafeInsetTop(),
                                cutout.getSafeInsetRight(), cutout.getSafeInsetBottom());
                    }
                    return insets;
                }
            });
        }

        RelativeLayout.LayoutParams lp = new RelativeLayout.LayoutParams(
                RelativeLayout.LayoutParams.MATCH_PARENT,
                RelativeLayout.LayoutParams.MATCH_PARENT);
        mLayout.addView(retroTouch, lp);
    }

    @Override
    protected void onPause() {
        if (retroTouch != null) {
            retroTouch.resetInputState();
        }
        try {
            nativeTouchReset();
        } catch (UnsatisfiedLinkError ignored) {
        }
        super.onPause();
    }

    public void setTouchMode(final int mode) {
        runOnUiThread(() -> {
            if (retroTouch == null) {
                return;
            }
            retroTouch.setMode(mode == 1 ? RetroTouchMode.GAMEPLAY : RetroTouchMode.OFF);
        });
    }

    public void setTouchHaptics(final boolean enabled) {
        touchHapticsEnabled = enabled;
    }

    public void resetTouchInput() {
        runOnUiThread(() -> {
            if (retroTouch != null) {
                retroTouch.resetInputState();
            }
        });
    }

    public void resetTouchLayout() {
        runOnUiThread(() -> {
            if (retroTouch != null) {
                retroTouch.resetToDefault();
            }
        });
    }

    public void openTouchEditor() {
        runOnUiThread(() -> {
            if (retroTouch != null) {
                retroTouch.setMode(RetroTouchMode.GAMEPLAY);
                retroTouch.setEditing(true);
            }
        });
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

    public void openLocaleInstaller(final String baseDiscPath, final String localeRootDirArg) {
        runOnUiThread(() -> showLocaleInstallerDialog(baseDiscPath, localeRootDirArg, null, 1, ""));
    }

    public void onLocaleInstallProgress(final float fraction, final String message) {
        runOnUiThread(() -> {
            ProgressDialog pd = localeProgressDialog;
            if (pd != null && pd.isShowing()) {
                int pct = Math.max(0, Math.min(100, Math.round(fraction * 100.0f)));
                pd.setMessage(message + " (" + pct + "%)");
            }
        });
    }

    private File getStorageRootDir() {
        File baseDir = getExternalFilesDir(null);
        if (baseDir == null) {
            baseDir = getFilesDir();
        }
        return baseDir;
    }

    private void showPostImportDialog(final CountDownLatch latch, final int preset, final String discPath) {
        String locRoot = new File(getStorageRootDir(), "assets/ac1/locale").getAbsolutePath();
        new AlertDialog.Builder(this)
            .setTitle("Base Disc Imported")
            .setMessage("Ready to start. You can install a Japanese or PT-BR locale pack now, or later from the Back menu.")
            .setPositiveButton("Start Game", (dialog, which) -> finishPick(latch, preset + "|" + discPath))
            .setNeutralButton("Install Locale Pack", (dialog, which) ->
                showLocaleInstallerDialog(discPath, locRoot, latch, preset, discPath))
            .setCancelable(false)
            .show();
    }

    private void showLocaleInstallerDialog(
            final String baseDiscPath,
            final String localeRootDirArg,
            final CountDownLatch firstRunLatch,
            final int firstRunPreset,
            final String firstRunDiscPath) {
        localeBaseDiscPath = baseDiscPath != null ? baseDiscPath : "";
        localeRootDir = (localeRootDirArg != null && !localeRootDirArg.isEmpty())
            ? localeRootDirArg
            : new File(getStorageRootDir(), "assets/ac1/locale").getAbsolutePath();
        localeFirstRunLatch = firstRunLatch;
        localeFirstRunPreset = firstRunPreset;
        localeFirstRunDiscPath = firstRunDiscPath != null ? firstRunDiscPath : "";

        new AlertDialog.Builder(this)
            .setTitle("Install Locale Pack")
            .setMessage("Select a Japanese or PT-BR Armored Core disc image (.chd, .bin, .iso) or an UNDUB .xdelta patch.")
            .setPositiveButton("Select File", (dialog, which) -> {
                Intent intent = new Intent(Intent.ACTION_OPEN_DOCUMENT);
                intent.addCategory(Intent.CATEGORY_OPENABLE);
                intent.setType("*/*");
                try {
                    startActivityForResult(intent, REQ_PICK_LOCALE);
                } catch (Exception ex) {
                    Log.e(TAG, "Failed to launch locale document picker", ex);
                    resumeAfterLocaleFlow();
                }
            })
            .setNegativeButton("Cancel", (dialog, which) -> resumeAfterLocaleFlow())
            .setCancelable(false)
            .show();
    }

    private void resumeAfterLocaleFlow() {
        CountDownLatch frLatch = localeFirstRunLatch;
        int frPreset = localeFirstRunPreset;
        String frDisc = localeFirstRunDiscPath;
        localeFirstRunLatch = null;
        if (frLatch != null) {
            showPostImportDialog(frLatch, frPreset, frDisc);
        }
    }

    @Override
    protected void onActivityResult(int requestCode, int resultCode, Intent data) {
        if (requestCode == REQ_PICK_LOCALE) {
            if (resultCode != RESULT_OK || data == null || data.getData() == null) {
                resumeAfterLocaleFlow();
                return;
            }
            installLocaleUriAsync(data.getData());
            return;
        }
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

    private void installLocaleUriAsync(final Uri uri) {
        final String displayName = sanitizeFileName(queryDisplayName(uri));
        final String lower = displayName.toLowerCase(java.util.Locale.ROOT);
        if (lower.endsWith(".cue")) {
            new AlertDialog.Builder(this)
                .setTitle("Unsupported Selection")
                .setMessage("Select the .bin, .chd, or .iso file directly instead of .cue.")
                .setPositiveButton("OK", (dialog, which) -> resumeAfterLocaleFlow())
                .setCancelable(false)
                .show();
            return;
        }

        final boolean isPatch = lower.endsWith(".xdelta") || lower.endsWith(".vcdiff");
        final String baseDisc = localeBaseDiscPath;
        final String locRoot = localeRootDir;
        final ProgressDialog progress = new ProgressDialog(this);
        progress.setMessage("Copying locale file...");
        progress.setCancelable(false);
        localeProgressDialog = progress;
        progress.show();

        new Thread(() -> {
            File tmpFile = null;
            String res;
            try {
                File tmpDir = new File(getCacheDir(), "locale_tmp");
                if (!tmpDir.exists() && !tmpDir.mkdirs()) {
                    throw new IllegalStateException("Cannot create temp directory: " + tmpDir);
                }
                tmpFile = new File(tmpDir, displayName);
                try (InputStream in = getContentResolver().openInputStream(uri);
                     OutputStream out = new FileOutputStream(tmpFile)) {
                    if (in == null) {
                        throw new IllegalStateException("Unable to open selected file stream");
                    }
                    byte[] buf = new byte[256 * 1024];
                    int n;
                    while ((n = in.read(buf)) >= 0) {
                        out.write(buf, 0, n);
                    }
                }
                runOnUiThread(() -> {
                    if (progress.isShowing()) {
                        progress.setMessage("Installing locale pack...");
                    }
                });
                res = nativeInstallLocale(tmpFile.getAbsolutePath(), isPatch, baseDisc, locRoot);
            } catch (Exception ex) {
                Log.e(TAG, "Locale install failed", ex);
                res = "ERR|" + (ex.getMessage() != null ? ex.getMessage() : ex.toString());
            } finally {
                if (tmpFile != null && tmpFile.exists()) {
                    //noinspection ResultOfMethodCallIgnored
                    tmpFile.delete();
                }
            }
            final String finalRes = res != null ? res : "ERR|Locale pack install failed.";
            runOnUiThread(() -> {
                localeProgressDialog = null;
                try {
                    progress.dismiss();
                } catch (Exception ignored) {
                }
                boolean ok = finalRes.startsWith("OK|");
                String body = finalRes;
                if (ok) {
                    int sep1 = finalRes.indexOf('|');
                    int sep2 = sep1 >= 0 ? finalRes.indexOf('|', sep1 + 1) : -1;
                    String summary = sep2 >= 0 ? finalRes.substring(sep2 + 1) : finalRes.substring(3);
                    body = summary + "\n\nSwitch language in Options -> Game (UI Lang / Subtitles) or Audio (Voice Lang).";
                } else if (finalRes.startsWith("ERR|")) {
                    body = finalRes.substring(4);
                }
                new AlertDialog.Builder(this)
                    .setTitle(ok ? "Locale Pack Installed" : "Locale Install Failed")
                    .setMessage(body)
                    .setPositiveButton("OK", (dialog, which) -> resumeAfterLocaleFlow())
                    .setCancelable(false)
                    .show();
            });
        }, "ac1-locale-install").start();
    }

    private void copyPickedUriAsync(final Uri uri, final CountDownLatch latch) {
        final ProgressDialog progress = new ProgressDialog(this);
        progress.setMessage("Importing disc image...");
        progress.setCancelable(false);
        progress.show();

        new Thread(() -> {
            String importedPath = "";
            try {
                File baseDir = getStorageRootDir();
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
                importedPath = dst.getAbsolutePath();
            } catch (Exception ex) {
                Log.e(TAG, "Disc import failed", ex);
            } finally {
                final String finalPath = importedPath;
                final int preset = pendingPreset.get();
                runOnUiThread(() -> {
                    try {
                        progress.dismiss();
                    } catch (Exception ignored) {
                    }
                    if (!finalPath.isEmpty()) {
                        showPostImportDialog(latch, preset, finalPath);
                    } else {
                        finishPick(latch, "");
                    }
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
     * Trigger a short tactile click from RetroTouch button presses.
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
