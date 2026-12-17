package com.generals64.android;

import android.app.Activity;
import android.graphics.Point;
import android.graphics.Rect;
import android.os.Build;
import android.util.DisplayMetrics;
import android.util.Log;

import java.io.File;
import java.io.FileOutputStream;
import java.io.OutputStreamWriter;
import java.io.Writer;
import java.nio.charset.StandardCharsets;

/**
 * First-run setup of the user data folder (G64_USER_DATA_DIR):
 *
 *   Options.ini      engine options, written once with touch-friendly
 *                    defaults; the in-game Options menu updates it later
 *   Save/            saved games
 *   Replays/         replays
 *   Maps/            custom / downloaded maps
 *   ScreenShots/     screenshots
 *
 * Existing files are never overwritten.
 */
final class UserDataSetup {
    private static final String TAG = "Generals64";
    static final String OPTIONS_INI = "Options.ini";
    private static final String[] SUBDIRS = { "Save", "Replays", "Maps", "ScreenShots" };

    private UserDataSetup() {}

    /** Creates the folder tree and a default Options.ini when missing. */
    static boolean ensure(Activity activity, String userDir) {
        if (!GameFolders.prepareUserDataDir(userDir)) return false;
        File root = new File(userDir);
        for (String d : SUBDIRS) {
            File sub = new File(root, d);
            if (!sub.isDirectory() && !sub.mkdirs()) {
                Log.w(TAG, "cannot create " + sub);
            }
        }
        File options = new File(root, OPTIONS_INI);
        if (options.exists()) return true;
        try {
            writeDefaultOptions(options, landscapeSize(activity));
            Log.i(TAG, "created " + options);
            return true;
        } catch (Exception e) {
            Log.w(TAG, "cannot write " + options, e);
            return false;
        }
    }

    static boolean hasOptions(String userDir) {
        return new File(userDir, OPTIONS_INI).isFile();
    }

    /** Deletes Options.ini so it is regenerated with defaults next launch. */
    static boolean resetOptions(String userDir) {
        File f = new File(userDir, OPTIONS_INI);
        return !f.exists() || f.delete();
    }

    /** Full-screen size in landscape (the engine reads the real window size too). */
    static Point landscapeSize(Activity activity) {
        int w, h;
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
            Rect b = activity.getWindowManager().getMaximumWindowMetrics().getBounds();
            w = b.width();
            h = b.height();
        } else {
            DisplayMetrics dm = new DisplayMetrics();
            activity.getWindowManager().getDefaultDisplay().getRealMetrics(dm);
            w = dm.widthPixels;
            h = dm.heightPixels;
        }
        if (h > w) { int t = w; w = h; h = t; }
        return new Point(Math.max(w, 800), Math.max(h, 600));
    }

    private static void writeDefaultOptions(File file, Point size) throws Exception {
        // Key = Value, the format UserPreferences::write() produces.
        String[][] values = {
            { "Resolution", size.x + " " + size.y },
            { "Windowed", "no" },
            // Mid-range phone defaults; change them in Options in-game.
            { "StaticGameLOD", "Medium" },
            { "TextureReduction", "0" },
            { "MaxParticleCount", "1500" },
            { "AntiAliasing", "1" },
            { "DynamicLOD", "yes" },
            { "ExtraAnimations", "yes" },
            { "HeatEffects", "no" },
            { "UseShadowVolumes", "no" },
            { "UseShadowDecals", "yes" },
            { "UseCloudMap", "no" },
            { "UseLightMap", "no" },
            { "ShowSoftWaterEdge", "yes" },
            { "ShowTrees", "yes" },
            { "BuildingOcclusion", "yes" },
            { "FPSLimit", "yes" },
            { "Gamma", "50" },
            // Audio (0-100)
            { "MusicVolume", "60" },
            { "SFXVolume", "75" },
            { "SFX3DVolume", "75" },
            { "VoiceVolume", "75" },
            { "MoneyTransactionVolume", "40" },
            // Touch: no mouse capture and no edge scrolling (a finger resting
            // near the screen edge would scroll the camera constantly).
            { "CursorCaptureEnabledInWindowedGame", "no" },
            { "CursorCaptureEnabledInWindowedMenu", "no" },
            { "CursorCaptureEnabledInFullscreenGame", "no" },
            { "CursorCaptureEnabledInFullscreenMenu", "no" },
            { "ScreenEdgeScrollEnabledInWindowedApp", "no" },
            { "ScreenEdgeScrollEnabledInFullscreenApp", "no" },
            { "ScrollFactor", "50" },
            { "DrawScrollAnchor", "no" },
            { "MoveScrollAnchor", "no" },
            { "UseAlternateMouse", "no" },
            { "UseDoubleClickAttackMove", "no" },
            { "Retaliation", "yes" },
            // Gameplay / replays / network
            { "ArchiveReplays", "no" },
            { "SaveCameraInReplays", "yes" },
            { "UseCameraInReplays", "yes" },
            { "LanguageFilter", "false" },
            { "SendDelay", "no" },
        };
        StringBuilder sb = new StringBuilder();
        for (String[] kv : values) sb.append(kv[0]).append(" = ").append(kv[1]).append('\n');
        try (Writer w = new OutputStreamWriter(new FileOutputStream(file), StandardCharsets.US_ASCII)) {
            w.write(sb.toString());
        }
    }
}
