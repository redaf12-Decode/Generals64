package com.generals64.android;

import android.content.Intent;
import android.os.Bundle;
import android.system.ErrnoException;
import android.system.Os;
import android.util.Log;
import android.view.WindowManager;

import org.libsdl.app.SDLActivity;

import java.util.ArrayList;
import java.util.List;

/**
 * Generals64 engine activity (runs in the ":game" process). SDLActivity loads
 * libSDL3.so and libmain.so (the game, built from the repository
 * CMakeLists.txt) and calls SDL_main with getArguments().
 *
 * LauncherActivity passes the selected folders as extras:
 *  - game dir      -> chdir target (G64_GAME_DIR) and first "-path"
 *  - generals dir  -> extra "-path" for the base game (optional; the engine
 *                     also adds <game dir>/ZH_Generals automatically)
 *  - user data dir -> Options.ini, saves, replays, maps (G64_USER_DATA_DIR)
 */
public class Generals64Activity extends SDLActivity {
    private static final String TAG = "Generals64";

    private String mGameDir = "";
    private String mGeneralsDir = "";
    private String mUserDataDir = "";

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        Intent in = getIntent();
        if (in != null) {
            mGameDir = nonNull(in.getStringExtra(GameFolders.EXTRA_GAME_DIR));
            mGeneralsDir = nonNull(in.getStringExtra(GameFolders.EXTRA_GENERALS_DIR));
            mUserDataDir = nonNull(in.getStringExtra(GameFolders.EXTRA_USER_DATA_DIR));
        }
        if (mGameDir.isEmpty()) mGameDir = GameFolders.gameDir(this);
        if (mGeneralsDir.isEmpty()) mGeneralsDir = GameFolders.generalsDir(this);
        if (mUserDataDir.isEmpty()) mUserDataDir = GameFolders.userDataDir(this);

        if (!StorageAccess.hasAccess(this) || !GameFolders.isZeroHourDir(mGameDir)) {
            // Not configured: go back to the launcher instead of starting the engine.
            super.onCreate(savedInstanceState);
            startActivity(new Intent(this, LauncherActivity.class)
                    .addFlags(Intent.FLAG_ACTIVITY_NEW_TASK));
            finish();
            return;
        }
        UserDataSetup.ensure(this, mUserDataDir);

        // Must be set before SDL starts the native main thread.
        setEnv("G64_GAME_DIR", mGameDir);
        setEnv("G64_USER_DATA_DIR", mUserDataDir);
        setEnv("GENERALS_INSTALL_PATH", mGameDir.endsWith("/") ? mGameDir : mGameDir + "/");
        Log.i(TAG, "game=" + mGameDir + " generals=" + mGeneralsDir + " user=" + mUserDataDir);

        super.onCreate(savedInstanceState);
        // Long matches without touching the screen must not dim/lock it.
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
    }

    @Override
    protected void onDestroy() {
        super.onDestroy();
        // The native engine cannot be restarted inside the same process.
        if (isFinishing()) {
            System.exit(0);
        }
    }

    @Override
    protected String[] getLibraries() {
        return new String[] { "c++_shared", "SDL3", "main" };
    }

    @Override
    protected String[] getArguments() {
        List<String> args = new ArrayList<>();
        if (!mGameDir.isEmpty()) {
            args.add("-path");
            args.add(mGameDir);
        }
        if (!mGeneralsDir.isEmpty() && !mGeneralsDir.equals(mGameDir)) {
            args.add("-path");
            args.add(mGeneralsDir);
        }
        return args.toArray(new String[0]);
    }

    private static void setEnv(String key, String value) {
        try {
            Os.setenv(key, value, true);
        } catch (ErrnoException e) {
            Log.w(TAG, "setenv " + key + " failed", e);
        }
    }

    private static String nonNull(String s) {
        return s == null ? "" : s;
    }
}
