package com.generals64.android;

import android.content.Context;
import android.content.SharedPreferences;
import android.net.Uri;
import android.os.Environment;
import android.provider.DocumentsContract;

import java.io.File;
import java.util.Locale;

/**
 * Game folder selection, validation and persistence.
 *
 * The engine needs real filesystem paths, so folder-picker tree URIs from the
 * external storage provider are converted to /storage/... paths (readable
 * thanks to StorageAccess).
 */
final class GameFolders {
    static final String EXTRA_GAME_DIR = "com.generals64.android.GAME_DIR";
    static final String EXTRA_GENERALS_DIR = "com.generals64.android.GENERALS_DIR";
    static final String EXTRA_USER_DATA_DIR = "com.generals64.android.USER_DATA_DIR";

    private static final String PREFS = "generals64";
    private static final String KEY_GAME = "game_dir";
    private static final String KEY_GENERALS = "generals_dir";
    private static final String KEY_USER = "user_data_dir";

    /** Zero Hour marker archive. */
    static final String ZH_MARKER = "INIZH.big";
    /** Any of these marks a base Command & Conquer Generals install. */
    static final String[] GENERALS_MARKERS = { "INI.big", "Textures.big", "Terrain.big" };
    /** Common names of the base game folder next to the Zero Hour folder. */
    private static final String[] GENERALS_SIBLINGS = {
            "Command & Conquer Generals", "Command and Conquer Generals",
            "Command & Conquer(tm) Generals", "Command & Conquer™ Generals",
            "C&C Generals", "Generals" };

    private GameFolders() {}

    // ---- persistence -------------------------------------------------------

    private static SharedPreferences prefs(Context c) {
        return c.getSharedPreferences(PREFS, Context.MODE_PRIVATE);
    }

    static String gameDir(Context c) { return prefs(c).getString(KEY_GAME, ""); }
    static String generalsDir(Context c) { return prefs(c).getString(KEY_GENERALS, ""); }

    static String userDataDir(Context c) {
        String s = prefs(c).getString(KEY_USER, "");
        return s.isEmpty() ? defaultUserDataDir() : s;
    }

    static void setGameDir(Context c, String v) { prefs(c).edit().putString(KEY_GAME, v).apply(); }
    static void setGeneralsDir(Context c, String v) { prefs(c).edit().putString(KEY_GENERALS, v).apply(); }
    static void setUserDataDir(Context c, String v) { prefs(c).edit().putString(KEY_USER, v).apply(); }

    static String defaultUserDataDir() {
        File docs = Environment.getExternalStoragePublicDirectory(Environment.DIRECTORY_DOCUMENTS);
        return new File(docs, "Generals64").getAbsolutePath();
    }

    // ---- tree URI -> path --------------------------------------------------

    /** Returns a filesystem path for a picked folder, or null if unsupported. */
    static String treeUriToPath(Uri tree) {
        if (tree == null) return null;
        if (!"com.android.externalstorage.documents".equals(tree.getAuthority())) return null;
        String docId;
        try {
            docId = DocumentsContract.getTreeDocumentId(tree);
        } catch (IllegalArgumentException e) {
            return null;
        }
        if (docId.startsWith("raw:")) return docId.substring(4);
        int colon = docId.indexOf(':');
        String volume = colon >= 0 ? docId.substring(0, colon) : docId;
        String rel = colon >= 0 ? docId.substring(colon + 1) : "";
        String base;
        if ("primary".equalsIgnoreCase(volume)) {
            base = Environment.getExternalStorageDirectory().getAbsolutePath();
        } else if ("home".equalsIgnoreCase(volume)) {
            base = Environment.getExternalStoragePublicDirectory(Environment.DIRECTORY_DOCUMENTS).getAbsolutePath();
        } else {
            base = "/storage/" + volume;
        }
        return rel.isEmpty() ? base : base + "/" + rel;
    }

    // ---- validation --------------------------------------------------------

    /** Case-insensitive lookup of a file directly inside dir. */
    static File findChild(File dir, String name) {
        if (dir == null) return null;
        File exact = new File(dir, name);
        if (exact.exists()) return exact;
        String[] list = dir.list();
        if (list == null) return null;
        String lower = name.toLowerCase(Locale.ROOT);
        for (String s : list) {
            if (s.toLowerCase(Locale.ROOT).equals(lower)) return new File(dir, s);
        }
        return null;
    }

    static boolean isZeroHourDir(String path) {
        if (path == null || path.isEmpty()) return false;
        File f = findChild(new File(path), ZH_MARKER);
        return f != null && f.isFile();
    }

    static boolean isGeneralsDir(String path) {
        if (path == null || path.isEmpty()) return false;
        File dir = new File(path);
        for (String m : GENERALS_MARKERS) {
            File f = findChild(dir, m);
            if (f != null && f.isFile()) return true;
        }
        return false;
    }

    /**
     * Finds the base Generals data for a Zero Hour folder: the ZH_Generals
     * subfolder (which the engine also adds automatically), or a sibling
     * install folder. Returns "" when the base data sits inside the Zero Hour
     * folder itself or in ZH_Generals (nothing extra to pass), the sibling
     * path when found there, or null when it was not found.
     */
    static String detectGeneralsDir(String zhPath) {
        if (zhPath == null || zhPath.isEmpty()) return null;
        File zh = new File(zhPath);
        File sub = findChild(zh, "ZH_Generals");
        if (sub != null && isGeneralsDir(sub.getAbsolutePath())) return "";
        File parent = zh.getParentFile();
        if (parent != null) {
            for (String name : GENERALS_SIBLINGS) {
                File sib = findChild(parent, name);
                if (sib != null && !sib.equals(zh) && isGeneralsDir(sib.getAbsolutePath())) {
                    return sib.getAbsolutePath();
                }
            }
        }
        // Some repacks merge both games into one folder.
        File textures = findChild(zh, "Textures.big");
        if (textures != null && textures.isFile()) return "";
        return null;
    }

    /** Creates the user data folder and checks that it is writable. */
    static boolean prepareUserDataDir(String path) {
        if (path == null || path.isEmpty()) return false;
        File dir = new File(path);
        if (!dir.isDirectory() && !dir.mkdirs()) return false;
        File probe = new File(dir, ".g64_write_test");
        try {
            if (probe.exists()) probe.delete();
            boolean ok = probe.createNewFile();
            probe.delete();
            return ok;
        } catch (Exception e) {
            return false;
        }
    }
}
