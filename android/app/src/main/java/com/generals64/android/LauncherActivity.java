package com.generals64.android;

import android.app.Activity;
import android.app.AlertDialog;
import android.content.ActivityNotFoundException;
import android.content.Intent;
import android.net.Uri;
import android.os.Bundle;
import android.text.InputType;
import android.widget.Button;
import android.widget.EditText;
import android.widget.TextView;
import android.widget.Toast;

/**
 * Launcher: file access permission, game folder selection and validation,
 * user data folder, then starts Generals64Activity with the chosen paths.
 */
public class LauncherActivity extends Activity {
    private static final int PICK_GAME = 2001;
    private static final int PICK_GENERALS = 2002;
    private static final int PICK_USER = 2003;

    private TextView mPermStatus, mGamePath, mGameStatus, mGeneralsPath, mUserPath, mUserStatus;
    private Button mPermButton, mPlayButton;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        setContentView(R.layout.activity_launcher);

        mPermStatus = findViewById(R.id.permission_status);
        mGamePath = findViewById(R.id.game_path);
        mGameStatus = findViewById(R.id.game_status);
        mGeneralsPath = findViewById(R.id.generals_path);
        mUserPath = findViewById(R.id.user_path);
        mUserStatus = findViewById(R.id.user_status);
        mPermButton = findViewById(R.id.btn_permission);
        mPlayButton = findViewById(R.id.btn_play);

        mPermButton.setOnClickListener(v -> StorageAccess.request(this));
        findViewById(R.id.btn_pick_game).setOnClickListener(v -> pickFolder(PICK_GAME));
        findViewById(R.id.btn_type_game).setOnClickListener(v -> typeGamePath());
        findViewById(R.id.btn_pick_generals).setOnClickListener(v -> pickFolder(PICK_GENERALS));
        findViewById(R.id.btn_clear_generals).setOnClickListener(v -> {
            GameFolders.setGeneralsDir(this, "");
            refresh();
        });
        findViewById(R.id.btn_pick_user).setOnClickListener(v -> pickFolder(PICK_USER));
        findViewById(R.id.btn_reset_user).setOnClickListener(v -> {
            GameFolders.setUserDataDir(this, "");
            refresh();
        });
        findViewById(R.id.btn_reset_options).setOnClickListener(v -> new AlertDialog.Builder(this)
                .setMessage(R.string.reset_options_confirm)
                .setPositiveButton(R.string.ok, (d, w) -> {
                    String user = GameFolders.userDataDir(this);
                    toast(UserDataSetup.resetOptions(user) && UserDataSetup.ensure(this, user)
                            ? R.string.options_reset_done : R.string.user_bad);
                    refresh();
                })
                .setNegativeButton(R.string.cancel, null)
                .show());
        mPlayButton.setOnClickListener(v -> play());
    }

    @Override
    protected void onResume() {
        super.onResume();
        refresh(); // permission may have been granted in system settings
    }

    @Override
    public void onRequestPermissionsResult(int requestCode, String[] permissions, int[] results) {
        super.onRequestPermissionsResult(requestCode, permissions, results);
        refresh();
    }

    private void pickFolder(int requestCode) {
        Intent i = new Intent(Intent.ACTION_OPEN_DOCUMENT_TREE);
        i.putExtra("android.content.extra.SHOW_ADVANCED", true);
        try {
            startActivityForResult(i, requestCode);
        } catch (ActivityNotFoundException e) {
            toast(R.string.picker_missing);
        }
    }

    @Override
    protected void onActivityResult(int requestCode, int resultCode, Intent data) {
        super.onActivityResult(requestCode, resultCode, data);
        if (resultCode != RESULT_OK || data == null) return;
        Uri uri = data.getData();
        String path = GameFolders.treeUriToPath(uri);
        if (path == null) {
            toast(R.string.picker_unsupported);
            return;
        }
        switch (requestCode) {
            case PICK_GAME:
                setGameDir(path);
                break;
            case PICK_GENERALS:
                GameFolders.setGeneralsDir(this, path);
                if (!GameFolders.isGeneralsDir(path)) toast(R.string.generals_manual_bad);
                break;
            case PICK_USER:
                GameFolders.setUserDataDir(this, path);
                break;
        }
        refresh();
    }

    private void typeGamePath() {
        EditText edit = new EditText(this);
        edit.setInputType(InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_VARIATION_URI);
        String cur = GameFolders.gameDir(this);
        edit.setText(cur.isEmpty() ? "/storage/emulated/0/" : cur);
        new AlertDialog.Builder(this)
                .setTitle(R.string.type_path_title)
                .setView(edit)
                .setPositiveButton(R.string.ok, (d, w) -> {
                    String p = edit.getText().toString().trim();
                    while (p.length() > 1 && p.endsWith("/")) p = p.substring(0, p.length() - 1);
                    setGameDir(p);
                    refresh();
                })
                .setNegativeButton(R.string.cancel, null)
                .show();
    }

    private void setGameDir(String path) {
        GameFolders.setGameDir(this, path);
        if (!GameFolders.isZeroHourDir(path)) toast(R.string.game_bad);
    }

    private void refresh() {
        boolean perm = StorageAccess.hasAccess(this);
        mPermStatus.setText(perm ? R.string.perm_granted : R.string.perm_missing);
        mPermButton.setEnabled(!perm);

        String game = GameFolders.gameDir(this);
        mGamePath.setText(game.isEmpty() ? getString(R.string.not_set) : game);
        boolean gameOk = perm && GameFolders.isZeroHourDir(game);
        mGameStatus.setText(game.isEmpty() ? "" : getString(gameOk ? R.string.game_ok : R.string.game_bad));

        String manual = GameFolders.generalsDir(this);
        if (!manual.isEmpty()) {
            mGeneralsPath.setText(manual + "\n" + getString(perm && GameFolders.isGeneralsDir(manual)
                    ? R.string.generals_manual_ok : R.string.generals_manual_bad));
        } else if (gameOk) {
            String found = GameFolders.detectGeneralsDir(game);
            if (found == null) mGeneralsPath.setText(R.string.generals_missing);
            else if (found.isEmpty()) mGeneralsPath.setText(R.string.generals_auto_inside);
            else mGeneralsPath.setText(getString(R.string.generals_auto_found, found));
        } else {
            mGeneralsPath.setText(R.string.not_set);
        }

        String user = GameFolders.userDataDir(this);
        mUserPath.setText(user);
        boolean userOk = perm && UserDataSetup.ensure(this, user);
        if (!perm) {
            mUserStatus.setText("");
        } else if (!userOk) {
            mUserStatus.setText(R.string.user_bad);
        } else {
            mUserStatus.setText(getString(R.string.user_ok) + "\n"
                    + getString(UserDataSetup.hasOptions(user) ? R.string.options_ready : R.string.options_missing));
        }

        mPlayButton.setEnabled(gameOk && userOk);
    }

    private void play() {
        if (!StorageAccess.hasAccess(this)) { toast(R.string.need_permission); return; }
        String game = GameFolders.gameDir(this);
        if (!GameFolders.isZeroHourDir(game)) { toast(R.string.need_game); return; }
        String generals = GameFolders.generalsDir(this);
        if (generals.isEmpty()) {
            String found = GameFolders.detectGeneralsDir(game);
            generals = found == null ? "" : found;
        }
        String user = GameFolders.userDataDir(this);
        if (!UserDataSetup.ensure(this, user)) { toast(R.string.user_bad); return; }

        Intent i = new Intent(this, Generals64Activity.class);
        i.putExtra(GameFolders.EXTRA_GAME_DIR, game);
        i.putExtra(GameFolders.EXTRA_GENERALS_DIR, generals);
        i.putExtra(GameFolders.EXTRA_USER_DATA_DIR, user);
        startActivity(i);
    }

    private void toast(int res) {
        Toast.makeText(this, res, Toast.LENGTH_LONG).show();
    }
}
