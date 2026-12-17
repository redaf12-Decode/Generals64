package com.generals64.android;

import android.Manifest;
import android.app.Activity;
import android.content.ActivityNotFoundException;
import android.content.Intent;
import android.content.pm.PackageManager;
import android.net.Uri;
import android.os.Build;
import android.os.Environment;
import android.provider.Settings;

/**
 * Broad storage access so the engine can read the player's game folder with
 * plain POSIX file I/O (BIG archives, maps, videos) wherever it is.
 *  - Android 11+ (API 30): "All files access" (MANAGE_EXTERNAL_STORAGE),
 *    granted by the user in system settings.
 *  - Android 10 (API 29): READ/WRITE_EXTERNAL_STORAGE + requestLegacyExternalStorage.
 */
final class StorageAccess {
    static final int REQUEST_LEGACY = 1001;

    private StorageAccess() {}

    static boolean hasAccess(Activity activity) {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
            return Environment.isExternalStorageManager();
        }
        return activity.checkSelfPermission(Manifest.permission.WRITE_EXTERNAL_STORAGE)
                == PackageManager.PERMISSION_GRANTED;
    }

    /** Opens the system screen (or dialog) that grants access. Re-check in onResume. */
    static void request(Activity activity) {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
            Uri pkg = Uri.parse("package:" + activity.getPackageName());
            if (tryStart(activity, new Intent(Settings.ACTION_MANAGE_APP_ALL_FILES_ACCESS_PERMISSION, pkg))) return;
            if (tryStart(activity, new Intent(Settings.ACTION_MANAGE_ALL_FILES_ACCESS_PERMISSION))) return;
            tryStart(activity, new Intent(Settings.ACTION_APPLICATION_DETAILS_SETTINGS, pkg));
            return;
        }
        activity.requestPermissions(new String[] {
                Manifest.permission.READ_EXTERNAL_STORAGE,
                Manifest.permission.WRITE_EXTERNAL_STORAGE }, REQUEST_LEGACY);
    }

    private static boolean tryStart(Activity activity, Intent intent) {
        try {
            activity.startActivity(intent);
            return true;
        } catch (ActivityNotFoundException | SecurityException e) {
            return false;
        }
    }
}
