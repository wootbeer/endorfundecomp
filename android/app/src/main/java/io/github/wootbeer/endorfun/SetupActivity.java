package io.github.wootbeer.endorfun;

import android.app.Activity;
import android.app.AlertDialog;
import android.content.ActivityNotFoundException;
import android.content.DialogInterface;
import android.content.Intent;
import android.graphics.Color;
import android.graphics.Typeface;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.os.Environment;
import android.provider.Settings;
import android.text.InputType;
import android.text.TextUtils;
import android.view.Gravity;
import android.view.KeyEvent;
import android.view.View;
import android.widget.Button;
import android.widget.EditText;
import android.widget.LinearLayout;
import android.widget.ProgressBar;
import android.widget.ScrollView;
import android.widget.TextView;
import android.widget.Toast;

import java.io.File;
import java.io.FileInputStream;
import java.io.IOException;
import java.io.InputStream;
import java.security.MessageDigest;
import java.util.ArrayList;
import java.util.List;
import java.util.Locale;

/** First screen: asks for the player's own game files and copies them into the app, then starts
 *  the game. Skipped once the files are there, unless opened with EXTRA_PICK (the launcher
 *  shortcut "Change game files"). */
public class SetupActivity extends Activity {
    /** The Windows 95 program the port reads its tables, menus and dialogs from. */
    static final String EXE = "ENDORF95.EXE";
    static final String EXE_SHA1 = "24262a44ea1ab6dca1808834865c2341eee74fdc";
    /** Files at the top of the CD that the game reads. */
    static final String[] NEEDED = {EXE, "ENDORFUN.BVW", "ENDOISMS.TXT"};
    /** Copied too when found: the help. */
    static final String[] OPTIONAL = {"ENDORF95.HLP", "ENDORF95.CNT", "ENDORF95.FTS"};
    /** The CD's folders, all of whose files are copied; MUSIC holds the player's rips of the
     *  CD's audio tracks (TRACKnn.OGG or .WAV), if any. */
    static final String[] FOLDERS = {"ART", "ELVRL", "RLOOPS", "SFX"};
    static final String MUSIC = "MUSIC";

    static final String EXTRA_PICK = "pick";
    static final int PICK_FILES = 1, PICK_FOLDER = 2;

    Button first;
    TextView progressText;
    ProgressBar progressBar;
    boolean busy;

    File gameDir() { return new File(getFilesDir(), "gamefiles"); }

    static boolean hasFiles(File dir) {
        String[] l = dir.list();
        return l != null && l.length > 0;
    }

    List<String> missing() {
        List<String> m = new ArrayList<>();
        for (String n : NEEDED)
            if (!new File(gameDir(), n).isFile())
                m.add(n);
        for (String d : FOLDERS)
            if (!hasFiles(new File(gameDir(), d)))
                m.add("the " + d + " folder");
        return m;
    }

    /** The path a file is kept under (FOLDER/NAME or NAME, in capitals), or null if the game
     *  doesn't use it. */
    static final Importer.Wanted WANTED = new Importer.Wanted() {
        public String keep(String path) {
            String[] parts = path.replace('\\', '/').toUpperCase(Locale.ROOT).split("/");
            String n = parts[parts.length - 1];
            String parent = parts.length > 1 ? parts[parts.length - 2] : "";
            if (n.isEmpty() || n.equals(".") || n.equals("..") || n.endsWith(".PART"))
                return null;
            for (String d : FOLDERS)
                if (d.equals(parent))
                    return d + "/" + n;
            if (MUSIC.equals(parent) && n.matches("TRACK[0-9][0-9]\\.(OGG|WAV)"))
                return MUSIC + "/" + n;
            for (String w : NEEDED)
                if (w.equals(n))
                    return w;
            for (String w : OPTIONAL)
                if (w.equals(n))
                    return w;
            return null;
        }
    };

    /** The SHA-1 of a file, in hex, or null. */
    static String sha1(File f) {
        try {
            MessageDigest md = MessageDigest.getInstance("SHA-1");
            InputStream in = new FileInputStream(f);
            try {
                byte[] buf = new byte[65536];
                int n;
                while ((n = in.read(buf)) > 0)
                    md.update(buf, 0, n);
            } finally {
                in.close();
            }
            StringBuilder sb = new StringBuilder();
            for (byte b : md.digest())
                sb.append(String.format(Locale.ROOT, "%02x", b & 0xff));
            return sb.toString();
        } catch (IOException | java.security.NoSuchAlgorithmException e) {
            return null;
        }
    }

    /** null if ENDORF95.EXE is the version the port reads; else why not (and it is removed). */
    String checkExe() {
        File exe = new File(gameDir(), EXE);
        if (!exe.isFile())
            return null;
        String h = sha1(exe);
        if (EXE_SHA1.equals(h))
            return null;
        //noinspection ResultOfMethodCallIgnored
        exe.delete();
        return "That " + EXE + " is not the one from the Endorfun CD (Windows 95 version) that "
            + "this port reads (its SHA-1 is " + h + "). Choose the CD's files.";
    }

    /** Gamepad A or Start clicks, B goes back. Some handhelds' firmware doesn't do this itself. */
    @Override
    public boolean dispatchKeyEvent(KeyEvent e) {
        int k = e.getKeyCode();
        boolean press = k == KeyEvent.KEYCODE_BUTTON_A || k == KeyEvent.KEYCODE_BUTTON_START;
        if (!press && k != KeyEvent.KEYCODE_BUTTON_B)
            return super.dispatchKeyEvent(e);
        if (e.getAction() == KeyEvent.ACTION_UP && e.getRepeatCount() == 0) {
            if (k == KeyEvent.KEYCODE_BUTTON_B) {
                onBackPressed();
            } else if (!busy) {
                View v = getCurrentFocus();
                if (v == null && first != null)
                    v = first;
                if (v != null)
                    v.performClick();
            }
        }
        return true;
    }

    @Override
    public void onBackPressed() {
        if (!busy)
            super.onBackPressed();
    }

    @Override
    protected void onCreate(Bundle saved) {
        super.onCreate(saved);
        Intent in = getIntent();
        boolean shared = Intent.ACTION_SEND.equals(in.getAction()) || Intent.ACTION_SEND_MULTIPLE.equals(in.getAction());
        if (missing().isEmpty() && !shared && !in.getBooleanExtra(EXTRA_PICK, false)) {
            startGame();
            return;
        }
        showPicker(null);

        /* files shared to the app (Share > Endorfun) */
        if (shared) {
            List<Uri> uris = new ArrayList<>();
            if (Intent.ACTION_SEND.equals(in.getAction())) {
                Uri u = in.getParcelableExtra(Intent.EXTRA_STREAM);
                if (u == null)
                    u = in.getData();
                if (u != null)
                    uris.add(u);
            } else {
                List<Uri> l = in.getParcelableArrayListExtra(Intent.EXTRA_STREAM);
                if (l != null)
                    uris.addAll(l);
            }
            if (!uris.isEmpty())
                importDocuments(uris);
        }
    }

    int dp(float v) { return (int) (v * getResources().getDisplayMetrics().density); }

    void showPicker(String error) {
        busy = false;
        int pad = dp(24);
        LinearLayout box = new LinearLayout(this);
        box.setOrientation(LinearLayout.VERTICAL);
        box.setPadding(pad, pad, pad, pad);
        box.setGravity(Gravity.CENTER_HORIZONTAL);

        TextView title = new TextView(this);
        title.setText("Endorfun game files");
        title.setTextSize(26);
        title.setTypeface(Typeface.DEFAULT_BOLD);
        title.setGravity(Gravity.CENTER);
        box.addView(title);

        List<String> m = missing();
        TextView info = new TextView(this);
        info.setTextSize(16);
        info.setGravity(Gravity.CENTER);
        info.setPadding(0, pad / 2, 0, pad / 2);
        info.setText("The game files don't come with this app. You need your own copy of Endorfun "
            + "(the 1995 game by Onesong Partners and Time Warner Interactive), the CD's Windows 95 "
            + "version.\n\n"
            + "Choose the CD's folder, a copy of it, or a zip of it. Subfolders and zips are searched "
            + "too. For the CD's music, add its audio tracks ripped to MUSIC/TRACK02.OGG, "
            + "TRACK03.OGG... (or .WAV). This is only needed once."
            + (m.isEmpty() ? "\n\nThe game files are already there. New ones replace them." : ""));
        box.addView(info);

        if (error != null) {
            TextView err = new TextView(this);
            err.setText(error);
            err.setTextSize(16);
            err.setTextColor(Color.rgb(255, 120, 120));
            err.setGravity(Gravity.CENTER);
            err.setPadding(0, 0, 0, pad / 2);
            box.addView(err);
        }

        first = null;
        if (Importer.hasFilePicker(this))
            addButton(box, "Choose the zip or the files", new View.OnClickListener() {
                public void onClick(View v) { openFilePicker(); }
            });
        addButton(box, "Choose a folder", new View.OnClickListener() {
            public void onClick(View v) { openFolderPicker(); }
        });
        /* always offered: some pickers open but only show an error */
        addButton(box, "Type a folder's path", new View.OnClickListener() {
            public void onClick(View v) { showTypedFolderDialog(); }
        });
        if (m.isEmpty())
            addButton(box, "Play", new View.OnClickListener() {
                public void onClick(View v) { startGame(); }
            });

        ScrollView scroll = new ScrollView(this);
        scroll.setFillViewport(true);
        scroll.addView(box);
        setContentView(scroll);
        /* so the d-pad works on handhelds and TVs */
        if (first != null)
            first.requestFocus();
    }

    void addButton(LinearLayout box, String text, View.OnClickListener l) {
        Button b = new Button(this);
        b.setText(text);
        b.setAllCaps(false);
        b.setOnClickListener(l);
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(dp(320), LinearLayout.LayoutParams.WRAP_CONTENT);
        lp.topMargin = dp(4);
        box.addView(b, lp);
        if (first == null)
            first = b;
    }

    void showProgress() {
        busy = true;
        int pad = dp(48);
        LinearLayout box = new LinearLayout(this);
        box.setOrientation(LinearLayout.VERTICAL);
        box.setGravity(Gravity.CENTER);
        box.setPadding(pad, pad, pad, pad);

        progressBar = new ProgressBar(this, null, android.R.attr.progressBarStyleHorizontal);
        progressBar.setMax(1000);
        progressBar.setIndeterminate(true);
        box.addView(progressBar, new LinearLayout.LayoutParams(LinearLayout.LayoutParams.MATCH_PARENT,
            LinearLayout.LayoutParams.WRAP_CONTENT));

        progressText = new TextView(this);
        progressText.setText("Looking for the game files...");
        progressText.setTextSize(16);
        progressText.setGravity(Gravity.CENTER);
        progressText.setPadding(0, dp(16), 0, 0);
        box.addView(progressText);
        setContentView(box);
    }

    void setProgress(final String text, final long done, final long total) {
        runOnUiThread(new Runnable() {
            public void run() {
                if (progressText != null && text != null)
                    progressText.setText(text);
                if (progressBar != null && total > 0) {
                    progressBar.setIndeterminate(false);
                    progressBar.setProgress((int) Math.min(1000, done * 1000 / total));
                }
            }
        });
    }

    void startGame() {
        startActivity(new Intent(this, EndorfunActivity.class));
        finish();
    }

    void openFilePicker() {
        Intent i = new Intent(Intent.ACTION_OPEN_DOCUMENT);
        i.addCategory(Intent.CATEGORY_OPENABLE);
        i.setType("*/*");
        i.putExtra(Intent.EXTRA_ALLOW_MULTIPLE, true);
        try {
            startActivityForResult(i, PICK_FILES);
        } catch (ActivityNotFoundException e) {
            showTypedFolderDialog();
        }
    }

    void openFolderPicker() {
        if (!Importer.hasFolderPicker(this)) {
            showTypedFolderDialog();
            return;
        }
        try {
            startActivityForResult(new Intent(Intent.ACTION_OPEN_DOCUMENT_TREE), PICK_FOLDER);
        } catch (ActivityNotFoundException e) {
            showTypedFolderDialog();
        }
    }

    @Override
    protected void onActivityResult(int request, int result, Intent data) {
        super.onActivityResult(request, result, data);
        if (result != RESULT_OK || data == null)
            return;     /* cancelled */
        if (request == PICK_FOLDER) {
            if (data.getData() != null) {
                final Importer.Source root = Importer.Source.fromTree(data.getData());
                run(new Finder() {
                    public void find(Importer.Job job) { job.addTree(SetupActivity.this, root, WANTED, 0); }
                });
            }
            return;
        }
        List<Uri> uris = new ArrayList<>();
        if (data.getClipData() != null) {
            for (int i = 0; i < data.getClipData().getItemCount(); i++)
                uris.add(data.getClipData().getItemAt(i).getUri());
        } else if (data.getData() != null) {
            uris.add(data.getData());
        }
        importDocuments(uris);
    }

    void importDocuments(final List<Uri> uris) {
        run(new Finder() {
            public void find(Importer.Job job) {
                for (Uri u : uris)
                    job.add(Importer.Source.fromDocument(SetupActivity.this, u), WANTED);
            }
        });
    }

    /** For devices with no folder picker (Android TV). Most folders need "All files access",
     *  but the app's own external folder doesn't. */
    void showTypedFolderDialog() {
        final File appDir = getExternalFilesDir(null);
        final EditText input = new EditText(this);
        input.setSingleLine(true);
        input.setInputType(InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_VARIATION_URI);
        input.setText(Environment.getExternalStorageDirectory().getPath());
        input.setSelection(input.getText().length());

        String msg = "Type the path of the folder with your Endorfun files or zip.\n\n"
            + "Most folders need \"All files access\" (button below). Or copy the files with adb "
            + "to the app's own folder:\n"
            + (appDir != null ? appDir.getPath() : "(unavailable)");

        AlertDialog.Builder b = new AlertDialog.Builder(this);
        b.setTitle("Folder path");
        b.setMessage(msg);
        b.setView(input);
        b.setPositiveButton("Copy", null);
        b.setNeutralButton("All files access", null);
        b.setNegativeButton("Cancel", null);
        final AlertDialog dialog = b.create();
        dialog.show();
        /* listeners set after show() so the dialog stays open on an error */
        dialog.getButton(DialogInterface.BUTTON_POSITIVE).setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) {
                final File dir = new File(input.getText().toString().trim());
                if (!dir.isDirectory() || dir.listFiles() == null) {
                    Toast.makeText(SetupActivity.this, dir.isDirectory()
                        ? "Can't read that folder: allow \"All files access\" first."
                        : "That folder doesn't exist.", Toast.LENGTH_LONG).show();
                    return;
                }
                dialog.dismiss();
                run(new Finder() {
                    public void find(Importer.Job job) {
                        job.addTree(SetupActivity.this, Importer.Source.fromFile(dir), WANTED, 0);
                    }
                });
            }
        });
        dialog.getButton(DialogInterface.BUTTON_NEUTRAL).setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) { requestAllFilesAccess(); }
        });
        dialog.getButton(DialogInterface.BUTTON_NEGATIVE).setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) { dialog.dismiss(); }
        });
    }

    void requestAllFilesAccess() {
        if (Build.VERSION.SDK_INT >= 30) {
            if (Environment.isExternalStorageManager()) {
                Toast.makeText(this, "All files access is already allowed.", Toast.LENGTH_SHORT).show();
                return;
            }
            try {
                startActivity(new Intent(Settings.ACTION_MANAGE_APP_ALL_FILES_ACCESS_PERMISSION,
                    Uri.parse("package:" + getPackageName())));
                return;
            } catch (RuntimeException e) {
                /* try the general list */
            }
            try {
                startActivity(new Intent(Settings.ACTION_MANAGE_ALL_FILES_ACCESS_PERMISSION));
                return;
            } catch (RuntimeException ignored) {
            }
            Toast.makeText(this, "Can't open the settings. Allow it with: adb shell appops set --uid "
                + getPackageName() + " MANAGE_EXTERNAL_STORAGE allow", Toast.LENGTH_LONG).show();
        } else if (Build.VERSION.SDK_INT >= 23) {
            requestPermissions(new String[] {"android.permission.READ_EXTERNAL_STORAGE"}, 3);
        }
    }

    interface Finder {
        void find(Importer.Job job);
    }

    void run(final Finder finder) {
        showProgress();
        new Thread(new Runnable() {
            public void run() {
                String error;
                try {
                    Importer.Job job = new Importer.Job();
                    finder.find(job);
                    if (job.isEmpty()) {
                        error = "No Endorfun files or zips were found there.";
                    } else {
                        error = Importer.copy(SetupActivity.this, gameDir(), job, WANTED, new Importer.Progress() {
                            public void update(String text, long done, long total) { setProgress(text, done, total); }
                        });
                        if (error == null)
                            error = checkExe();
                    }
                } catch (RuntimeException e) {
                    error = "Couldn't copy the game files: " + e;
                }
                final String result = error;
                runOnUiThread(new Runnable() {
                    public void run() { finished(result); }
                });
            }
        }).start();
    }

    void finished(String error) {
        List<String> m = missing();
        if (error == null && m.isEmpty()) {
            startGame();
            return;
        }
        String text = error != null ? error : "";
        if (!m.isEmpty())
            text += (text.isEmpty() ? "" : "\n\n") + "Still missing: " + TextUtils.join(", ", m)
                + "\n\nChoose them too. Files already copied are kept.";
        showPicker(text);
    }
}
