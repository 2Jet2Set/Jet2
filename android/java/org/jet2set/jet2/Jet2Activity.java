package org.jet2set.jet2;

import android.content.ClipData;
import android.content.Intent;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.os.Environment;
import android.os.Process;
import android.provider.DocumentsContract;
import android.system.Os;
import android.util.Log;
import android.view.WindowManager;
import java.io.File;
import java.io.IOException;
import java.util.ArrayList;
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

    // Opens the system's share screen with those of the files that exist (ModsProvider)
    protected boolean share(String type, File... files) {
        ArrayList<Uri> found = new ArrayList<>();
        for (File file : files)
            if (file != null && file.exists()) found.add(DocumentsContract.buildDocumentUri(ModsProvider.AUTHORITY, ModsProvider.idOf(this, file)));
        if (found.isEmpty()) return false;
        Intent send = new Intent(Intent.ACTION_SEND_MULTIPLE).setType(type).putParcelableArrayListExtra(Intent.EXTRA_STREAM, found);
        ClipData clip = ClipData.newRawUri(null, found.get(0));   // the share screen reads the files too
        for (Uri each : found.subList(1, found.size())) clip.addItem(new ClipData.Item(each));
        send.setClipData(clip);
        startActivity(Intent.createChooser(send.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION), null));
        return true;
    }

    @Override
    protected void onDestroy() {
        super.onDestroy();
        Process.killProcess(Process.myPid());   // the program's statics don't work for a second run
    }
}
