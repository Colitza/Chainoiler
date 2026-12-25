package ro.dnepr.bord;

import android.Manifest;
import android.app.Activity;
import android.app.NotificationManager;
import android.content.ComponentName;
import android.content.Intent;
import android.content.SharedPreferences;
import android.graphics.Bitmap;
import android.graphics.Color;
import android.media.projection.MediaProjectionManager;
import android.os.Build;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.provider.Settings;
import android.text.InputType;
import android.view.View;
import android.widget.Button;
import android.widget.EditText;
import android.widget.ImageView;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.SeekBar;
import android.widget.TextView;

/** Indicatiile prin Bluetooth (modul obisnuit) si dublarea ecranului prin WiFi. */
public class MainActivity extends Activity {
    private static final int REQ_CAPTURE = 1, REQ_BLUETOOTH = 2;
    private final Handler ui = new Handler(Looper.getMainLooper());
    private SharedPreferences prefs;
    private EditText password;
    private TextView status, navStatus;
    private final ImageView[] cards = new ImageView[4];
    private Button access;
    private Button toggle;

    @Override
    protected void onCreate(Bundle state) {
        super.onCreate(state);
        prefs = getSharedPreferences("bord", MODE_PRIVATE);
        LinearLayout root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        int pad = (int) (24 * getResources().getDisplayMetrics().density);
        root.setPadding(pad, pad * 3, pad, pad);

        label(root, "Dnepr Bord", 28);
        label(root, "1. Indicații (telefonul în buzunar)", 20);
        access = new Button(this);
        access.setOnClickListener(v -> startActivity(new Intent(Settings.ACTION_NOTIFICATION_LISTENER_SETTINGS)));
        root.addView(access);
        Button pair = new Button(this);
        pair.setText("Asociază bordul");
        pair.setOnClickListener(v -> {
            if (BoardLink.allowed(this)) BoardLink.get(this).pair();
            else requestPermissions(BoardLink.permissions(), REQ_BLUETOOTH);
        });
        root.addView(pair);
        navStatus = label(root, "", 14);
        Button report = new Button(this);
        report.setText("Trimite raport de probă");
        report.setOnClickListener(v -> startActivity(Intent.createChooser(new Intent(Intent.ACTION_SEND)
                .setType("text/plain").putExtra(Intent.EXTRA_TEXT, NavListener.report()), "Raport")));
        root.addView(report);
        label(root, "Ce apare pe bord:", 14);
        LinearLayout screen = new LinearLayout(this);
        screen.setOrientation(LinearLayout.VERTICAL);
        screen.setGravity(android.view.Gravity.CENTER_HORIZONTAL);
        screen.setBackgroundColor(Color.rgb(20, 22, 27));
        for (int i = 0; i < cards.length; i++) {
            cards[i] = new ImageView(this);
            if (i == 0) cards[i].setColorFilter(Color.rgb(40, 230, 70));
            screen.addView(cards[i]);
        }
        root.addView(screen);
        label(root, "2. Harta întreagă (ecranul aprins)", 20);
        label(root, "Parola WiFi a bordului", 16);
        password = new EditText(this);
        password.setInputType(InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_VARIATION_VISIBLE_PASSWORD);
        password.setText(prefs.getString("parola", ""));
        root.addView(password);

        label(root, "Partea din ecran trimisă (sus – jos)", 16);
        SeekBar position = new SeekBar(this);
        position.setMax(100);
        position.setProgress(prefs.getInt("pozitie", 60));
        MirrorService.cropPercent = position.getProgress();
        position.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener() {
            @Override public void onProgressChanged(SeekBar b, int value, boolean user) {
                MirrorService.cropPercent = value;
                prefs.edit().putInt("pozitie", value).apply();
            }
            @Override public void onStartTrackingTouch(SeekBar b) { }
            @Override public void onStopTrackingTouch(SeekBar b) { }
        });
        root.addView(position);

        toggle = new Button(this);
        toggle.setOnClickListener(this::onToggle);
        root.addView(toggle);
        status = label(root, "", 16);
        label(root, "Ține telefonul vertical și cu ecranul aprins. Bordul arată tot ce e pe ecran, "
                + "inclusiv notificările. Pornește navigația înainte de plecare.", 14);
        ScrollView scroll = new ScrollView(this);
        scroll.addView(root);
        setContentView(scroll);
        if (Build.VERSION.SDK_INT >= 33) {
            requestPermissions(new String[] {Manifest.permission.POST_NOTIFICATIONS}, 0);
        }
    }

    private TextView label(LinearLayout root, String text, int sp) {
        TextView t = new TextView(this);
        t.setText(text);
        t.setTextSize(sp);
        t.setPadding(0, sp, 0, sp / 2);
        root.addView(t);
        return t;
    }

    private void onToggle(View v) {
        if (MirrorService.running) {
            stopService(new Intent(this, MirrorService.class));
            return;
        }
        String pass = password.getText().toString().trim();
        if (pass.length() < 8) {
            password.setError("Minimum 8 caractere");
            return;
        }
        prefs.edit().putString("parola", pass).apply();
        startActivityForResult(getSystemService(MediaProjectionManager.class).createScreenCaptureIntent(), REQ_CAPTURE);
    }

    @Override
    protected void onActivityResult(int request, int result, Intent data) {
        super.onActivityResult(request, result, data);
        if (request != REQ_CAPTURE || result != RESULT_OK || data == null) return;
        startForegroundService(new Intent(this, MirrorService.class)
                .putExtra("rezultat", result)
                .putExtra("acord", data)
                .putExtra("parola", prefs.getString("parola", "")));
    }

    @Override
    public void onRequestPermissionsResult(int request, String[] names, int[] results) {
        super.onRequestPermissionsResult(request, names, results);
        if (request == REQ_BLUETOOTH && BoardLink.allowed(this)) BoardLink.get(this).pair();
    }

    private final Runnable refresh = new Runnable() {
        @Override public void run() {
            boolean ok = getSystemService(NotificationManager.class).isNotificationListenerAccessGranted(
                    new ComponentName(MainActivity.this, NavListener.class));
            access.setText(ok ? "Acces la indicații: activ" : "Permite citirea indicațiilor");
            BoardLink link = BoardLink.get(MainActivity.this);
            navStatus.setText(link.status + "\n" + link.lastSeen);
            Bitmap[] now = link.preview;
            for (int i = 0; i < cards.length; i++) cards[i].setImageBitmap(now[i]);
            status.setText(MirrorService.status);
            toggle.setText(MirrorService.running ? "Oprește" : "Trimite ecranul pe bord");
            ui.postDelayed(this, 500);
        }
    };

    @Override protected void onResume() { super.onResume(); ui.post(refresh); }
    @Override protected void onPause() { ui.removeCallbacks(refresh); super.onPause(); }
}
