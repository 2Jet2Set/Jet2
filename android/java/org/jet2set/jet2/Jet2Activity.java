package org.jet2set.jet2;

import android.content.Intent;
import android.content.pm.PackageInfo;
import android.os.Build;
import android.os.Bundle;
import android.os.Process;
import android.system.Os;
import android.util.Log;
import android.view.WindowManager;
import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import org.libsdl.app.SDLActivity;

// Shared by the launcher and the game, each with SDL in its own process. The app's folder in shared storage
// (Android/data/org.jet2set.jet2/files) is the release's folder: game, save, mods/music, hd, jsrf.ini, jsrf.log.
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
            Os.setenv("JET2_APK", getPackageCodePath(), true);   // the game may be inside it (host/posix/kernel.cpp, Packed)
            // JSRF_ extras become environment variables, for tests (am start --es JSRF_START 1,10,0) and the launcher
            Bundle extras = getIntent().getExtras();
            if (extras != null && takesExtras())
                for (String name : extras.keySet())
                    if (name.startsWith("JSRF_")) Os.setenv(name, String.valueOf(extras.get(name)), true);
            unpackPictures(home);
        } catch (Exception e) {
            Log.e(TAG, "the app's folder", e);
        }
        getWindow().getAttributes().layoutInDisplayCutoutMode = WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES;
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        super.onCreate(state);
    }

    // Copies hd (redrawn pictures, the launcher's font) out of the app, once per install
    private void unpackPictures(File home) throws Exception {
        PackageInfo info = getPackageManager().getPackageInfo(getPackageName(), 0);
        String stamp = Long.toString(info.lastUpdateTime);
        File hd = new File(home, "hd"), done = new File(getFilesDir(), "hd.stamp");
        if (hd.isDirectory() && done.exists() && stamp.equals(new String(Files.readAllBytes(done.toPath()), StandardCharsets.UTF_8))) return;
        new File(home, "mods/music").mkdirs();
        hd.mkdirs();
        for (String name : getAssets().list("hd")) {
            try (InputStream in = getAssets().open("hd/" + name); OutputStream out = new FileOutputStream(new File(hd, name))) {
                byte[] buffer = new byte[65536];
                for (int n; (n = in.read(buffer)) > 0; ) out.write(buffer, 0, n);
            }
        }
        Files.write(done.toPath(), stamp.getBytes(StandardCharsets.UTF_8));
    }

    @Override
    protected void onDestroy() {
        super.onDestroy();
        Process.killProcess(Process.myPid());   // the program's statics don't work for a second run
    }
}
