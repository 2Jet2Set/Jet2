package org.jet2set.jet2;

import android.app.ActivityManager;
import android.app.AlertDialog;
import android.app.PendingIntent;
import android.content.BroadcastReceiver;
import android.content.ClipData;
import android.content.ComponentName;
import android.content.Context;
import android.content.Intent;
import android.content.IntentFilter;
import android.content.pm.PackageInstaller;
import android.database.Cursor;
import android.net.Uri;
import android.os.Bundle;
import android.os.ParcelFileDescriptor;
import android.provider.DocumentsContract;
import android.provider.OpenableColumns;
import android.provider.Settings;
import android.util.Log;
import android.widget.ProgressBar;
import android.widget.Toast;
import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.net.HttpURLConnection;
import java.net.URL;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.concurrent.CompletableFuture;

// The launcher (launch/launcher.cpp, liblauncher.so), which calls the functions below.
public class LauncherActivity extends Jet2Activity {
    @Override
    protected String library() {
        return "launcher";
    }

    // Test settings, only with USB debugging on
    @Override
    protected boolean takesExtras() {
        return Settings.Global.getInt(getContentResolver(), Settings.Global.ADB_ENABLED, 0) != 0;
    }

    // Tests start the game through the launcher (am start -n org.jet2set.jet2/.LauncherActivity --es JSRF_SCRIPT
    // ...). JSRF_ extras are passed on to the game, only with USB debugging on.
    @Override
    protected void onCreate(Bundle state) {
        super.onCreate(state);
        Bundle extras = getIntent().getExtras();
        if (extras == null || !takesExtras()) return;
        Intent intent = new Intent(this, GameActivity.class);
        for (String name : extras.keySet())
            if (name.startsWith("JSRF_")) intent.putExtra(name, String.valueOf(extras.get(name)));
        if (intent.getExtras() != null) startActivity(intent);
    }

    // settings: lines of JSRF_NAME=value, or null
    public void startGame(String settings) {
        Intent intent = new Intent(this, GameActivity.class);
        if (settings != null)
            for (String line : settings.split("\n")) {
                int at = line.indexOf('=');
                intent.putExtra(line.substring(0, at), line.substring(at + 1));
            }
        startActivity(intent);
    }

    public boolean gameRunning() {
        for (ActivityManager.RunningAppProcessInfo each : getSystemService(ActivityManager.class).getRunningAppProcesses())
            if (each.processName.endsWith(":game")) return true;
        return false;
    }

    public int openPicked(String address) {
        try {
            ParcelFileDescriptor file = getContentResolver().openFileDescriptor(Uri.parse(address), "r");
            return file == null ? -1 : file.detachFd();
        } catch (Exception e) {
            Log.e(TAG, "the disc image", e);
            return -1;
        }
    }

    // Copies a picked mod into a folder under its own name
    public boolean copyPicked(String address, String folder) {
        Uri uri = Uri.parse(address);
        String name = null;
        try (Cursor found = getContentResolver().query(uri, new String[] { OpenableColumns.DISPLAY_NAME }, null, null, null)) {
            if (found != null && found.moveToFirst()) name = found.getString(0);
        } catch (Exception e) {
            Log.w(TAG, "the picked file's name", e);
        }
        if (name == null) name = uri.getLastPathSegment();
        if (name == null) return false;
        name = name.substring(name.lastIndexOf('/') + 1).replaceAll("[\\\\:*?\"<>|]", "_");
        try (InputStream in = getContentResolver().openInputStream(uri); OutputStream out = new FileOutputStream(new File(folder, name))) {
            in.transferTo(out);
            return true;
        } catch (Exception e) {
            Log.e(TAG, "the picked file", e);
            return false;
        }
    }

    // Opens a folder in the system's Files app (ModsProvider)
    public boolean openFolder(String folder) {
        ComponentName files = new Intent(Intent.ACTION_OPEN_DOCUMENT_TREE).resolveActivity(getPackageManager());
        String id = ModsProvider.idOf(this, new File(folder));
        Intent[] ways = {
            new Intent(Intent.ACTION_VIEW).setDataAndType(DocumentsContract.buildDocumentUri(ModsProvider.AUTHORITY, id), DocumentsContract.Document.MIME_TYPE_DIR),
            new Intent(Intent.ACTION_VIEW).setDataAndType(DocumentsContract.buildRootUri(ModsProvider.AUTHORITY, ModsProvider.ROOT), DocumentsContract.Root.MIME_TYPE_ITEM),
        };
        for (Intent way : ways) {
            if (files != null) way.setPackage(files.getPackageName());
            // a Files window that's already open would stay where it was
            way.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION | Intent.FLAG_GRANT_WRITE_URI_PERMISSION | Intent.FLAG_ACTIVITY_NEW_TASK | Intent.FLAG_ACTIVITY_CLEAR_TASK);
            try {
                startActivity(way);
                return true;
            } catch (Exception e) {
                Log.w(TAG, "the Files app", e);
            }
        }
        return false;
    }

    // Shares the last run's log and the last crash's (ModsProvider)
    public boolean shareLog() {
        File home = ModsProvider.home(this), last = new File(home, "jsrf.log"), crash = null;
        File[] crashes = new File(home, "logs").listFiles((folder, name) -> name.contains("-crashed"));
        if (crashes != null)
            for (File each : crashes)
                if (crash == null || each.getName().compareTo(crash.getName()) > 0) crash = each;
        ArrayList<Uri> logs = new ArrayList<>();
        for (File log : new File[] { last, crash })
            if (log != null && log.exists()) logs.add(DocumentsContract.buildDocumentUri(ModsProvider.AUTHORITY, ModsProvider.idOf(this, log)));
        if (logs.isEmpty()) return false;
        Intent send = new Intent(Intent.ACTION_SEND_MULTIPLE).setType("text/plain").putParcelableArrayListExtra(Intent.EXTRA_STREAM, logs);
        ClipData clip = ClipData.newRawUri(null, logs.get(0));   // the share sheet reads the files too
        if (logs.size() > 1) clip.addItem(new ClipData.Item(logs.get(1)));
        send.setClipData(clip);
        startActivity(Intent.createChooser(send.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION), null));
        return true;
    }

    // Returns GitHub's answer about the latest release, or null
    public String fetch(String address) {
        try {
            HttpURLConnection from = open(address, 8000);
            try (InputStream in = from.getInputStream()) {
                return new String(in.readAllBytes(), StandardCharsets.UTF_8);
            }
        } catch (Exception e) {
            return null;
        }
    }

    private HttpURLConnection open(String address, int wait) throws IOException {
        HttpURLConnection from = (HttpURLConnection) new URL(address).openConnection();
        from.setConnectTimeout(wait);
        from.setReadTimeout(wait);
        from.setRequestProperty("User-Agent", "Jet2 launcher");
        if (from.getResponseCode() != 200) throw new IOException(address + ": " + from.getResponseCode());
        return from;
    }

    private static final String INSTALLED = "org.jet2set.jet2.INSTALLED";
    private AlertDialog note;
    private ProgressBar bar;
    private int shown;

    public void showNote(String tag) {
        runOnUiThread(() -> {
            bar = new ProgressBar(this, null, android.R.attr.progressBarStyleHorizontal);
            bar.setMax(1000);
            bar.setPadding(64, 48, 64, 48);
            note = new AlertDialog.Builder(this, android.R.style.Theme_DeviceDefault_Dialog_Alert).setTitle("Updating Jet2 to " + tag + "...")
                .setView(bar).setCancelable(false).show();
        });
    }

    public void hideNote() {
        runOnUiThread(() -> {
            if (note != null) note.dismiss();
            note = null;
            bar = null;
        });
    }

    public void progress(long tenths) {   // of a percent
        if (tenths == shown) return;
        shown = (int) tenths;
        runOnUiThread(() -> { if (bar != null) bar.setProgress((int) tenths); });
    }

    // size is from GitHub
    private void copy(String address, long size, OutputStream out) throws IOException {
        HttpURLConnection from = open(address, 20000);
        long length = from.getContentLengthLong(), done = 0;
        if (length <= 0) length = size;
        try (InputStream in = from.getInputStream()) {
            byte[] buffer = new byte[1 << 16];
            for (int n; (n = in.read(buffer)) > 0; ) {
                out.write(buffer, 0, n);
                done += n;
                if (length > 0) progress(done * 1000 / length);
            }
        }
        if (length > 0 && done != length) throw new IOException("the app came short: " + done + " of " + length);
    }

    public boolean download(String address, String file, long size) {
        try (OutputStream out = new FileOutputStream(file)) {
            copy(address, size, out);
            return true;
        } catch (Exception e) {
            Log.e(TAG, "the update", e);
            return false;
        }
    }

    // Downloads the release's app into the system's installer. Returns true once it has all of it. The system then
    // asks the player (only the first time), and the app ends when it's replaced.
    public boolean update(String address, String tag, long size) {
        showNote(tag);
        boolean handed = install(size, out -> copy(address, size, out));
        if (!handed) hideNote();
        return handed;
    }

    private interface Writer {
        void write(OutputStream out) throws Exception;
    }

    private boolean install(long size, Writer app) {
        PackageInstaller installer = getPackageManager().getPackageInstaller();
        int id = -1;
        try {
            PackageInstaller.SessionParams how = new PackageInstaller.SessionParams(PackageInstaller.SessionParams.MODE_FULL_INSTALL);
            how.setAppPackageName(getPackageName());
            how.setRequireUserAction(PackageInstaller.SessionParams.USER_ACTION_NOT_REQUIRED);
            if (size > 0) how.setSize(size);
            id = installer.createSession(how);
            try (PackageInstaller.Session session = installer.openSession(id)) {
                try (OutputStream out = session.openWrite("jet2.apk", 0, -1)) {
                    app.write(out);
                    session.fsync(out);
                }
                // gets the installer's answers. The first time, it asks the player.
                registerReceiver(new BroadcastReceiver() {
                    @Override
                    public void onReceive(Context context, Intent said) {
                        hideNote();
                        int status = said.getIntExtra(PackageInstaller.EXTRA_STATUS, PackageInstaller.STATUS_FAILURE);
                        if (status == PackageInstaller.STATUS_PENDING_USER_ACTION) {
                            Intent ask = said.getParcelableExtra(Intent.EXTRA_INTENT, Intent.class);
                            if (ask != null) startActivity(ask);
                        } else if (status != PackageInstaller.STATUS_SUCCESS) {
                            Log.e(TAG, "the update: " + said.getStringExtra(PackageInstaller.EXTRA_STATUS_MESSAGE));
                            if (status != PackageInstaller.STATUS_FAILURE_ABORTED)
                                Toast.makeText(context, "The update could not be installed.", Toast.LENGTH_LONG).show();
                        }
                    }
                }, new IntentFilter(INSTALLED), Context.RECEIVER_NOT_EXPORTED);
                PendingIntent result = PendingIntent.getBroadcast(this, id, new Intent(INSTALLED).setPackage(getPackageName()),
                    PendingIntent.FLAG_UPDATE_CURRENT | PendingIntent.FLAG_MUTABLE);
                session.commit(result.getIntentSender());
                return true;
            }
        } catch (Exception e) {
            Log.e(TAG, "the update", e);
            if (id >= 0) {
                try {
                    installer.abandonSession(id);
                } catch (Exception gone) {
                }
            }
            return false;
        }
    }

    // For an app the launcher makes itself (UpdatePacked). What it writes to the pipe is installed if closeInstall
    // says all of it was written.
    private CompletableFuture<Boolean> whole, installed;

    public int openInstall(long size) {
        whole = new CompletableFuture<>();
        installed = new CompletableFuture<>();
        try {
            ParcelFileDescriptor[] pipe = ParcelFileDescriptor.createPipe();
            new Thread(() -> {
                try (InputStream in = new ParcelFileDescriptor.AutoCloseInputStream(pipe[0])) {
                    boolean handed = install(size, out -> {
                        in.transferTo(out);
                        if (!whole.get()) throw new IOException("the app was not written whole");
                    });
                    if (!handed) in.transferTo(OutputStream.nullOutputStream());   // or the writer would wait on a full pipe
                    installed.complete(handed);
                } catch (Exception e) {
                    installed.complete(false);
                }
            }).start();
            return pipe[1].detachFd();
        } catch (IOException e) {
            installed.complete(false);
            return -1;
        }
    }

    public boolean closeInstall(long written) {
        whole.complete(written != 0);
        return installed.join();
    }
}
