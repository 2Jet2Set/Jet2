package org.jet2set.jet2;

import android.content.Intent;
import android.os.Build;
import android.os.Bundle;
import android.os.Environment;
import android.os.Process;
import android.system.Os;
import android.util.Log;
import android.view.WindowManager;
import java.io.File;
import java.io.IOException;
import org.libsdl.app.SDLActivity;

// Shared by the launcher and the game, each with SDL in its own process. The app's folder in shared storage
// (Android/data/org.jet2set.jet2/files) is the release's folder: game, save, mods/music, jsrf.ini, jsrf.log.
public abstract class Jet2Activity extends SDLActivity {
    static final String TAG = "Jet2";

    protected abstract String library();

    // Whether the intent's JSRF_ extras become environment variables
    protected boolean takesExtras() {
        return true;
    }

    @Override
    protected String[] getLibraries() {
        return new String[] { "SDL3", library() };
    }

    @Override
    protected void onCreate(Bundle state) {
        // before SDL loads the libraries, whose constructors open files there
        File home = getExternalFilesDir(null);
        if (home == null) home = getFilesDir();
        try {
            Os.setenv("JET2_HOME", home.getPath(), true);
            // the game can be on a memory card instead (launcher.cpp, IT_PLACE)
            for (File card : getExternalFilesDirs(null))
                if (card != null && Environment.isExternalStorageRemovable(card)) {
                    Os.setenv("JET2_CARD", card.getPath(), true);
                    if (!new File(home, "game/Media").isDirectory() && new File(card, "game/Media").isDirectory())
                        Os.setenv("JSRF_DATA", card.getPath() + "/game", true);
                    break;
                }
            Os.setenv("JET2_APK", getPackageCodePath(), true);   // the game may be inside it (host/posix/kernel.cpp, Packed)
            // JSRF_ extras become environment variables, for tests (am start --es JSRF_START 1,10,0) and the launcher
            Bundle extras = getIntent().getExtras();
            if (extras != null && takesExtras())
                for (String name : extras.keySet())
                    if (name.startsWith("JSRF_")) Os.setenv(name, String.valueOf(extras.get(name)), true);
            new File(home, "mods/music").mkdirs();
        } catch (Exception e) {
            Log.e(TAG, "the app's folder", e);
        }
        getWindow().getAttributes().layoutInDisplayCutoutMode = WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES;
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        super.onCreate(state);
    }

    @Override
    protected void onDestroy() {
        super.onDestroy();
        Process.killProcess(Process.myPid());   // the program's statics don't work for a second run
    }
}
