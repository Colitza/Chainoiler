package ro.dnepr.bord;

import android.app.Notification;
import android.app.NotificationChannel;
import android.app.NotificationManager;
import android.app.PendingIntent;
import android.app.Service;
import android.content.Intent;
import android.content.pm.ServiceInfo;
import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.PixelFormat;
import android.graphics.Rect;
import android.hardware.display.DisplayManager;
import android.hardware.display.VirtualDisplay;
import android.media.Image;
import android.media.ImageReader;
import android.media.projection.MediaProjection;
import android.media.projection.MediaProjectionManager;
import android.net.ConnectivityManager;
import android.net.Network;
import android.net.NetworkCapabilities;
import android.net.NetworkRequest;
import android.net.wifi.WifiNetworkSpecifier;
import android.os.Handler;
import android.os.HandlerThread;
import android.os.IBinder;
import android.util.DisplayMetrics;
import android.view.WindowManager;
import java.io.ByteArrayOutputStream;
import java.io.DataOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.net.InetSocketAddress;
import java.net.Socket;

/** Captureaza ecranul si il trimite pe bord. Protocolul e descris in lib/core/frames.h. */
public class MirrorService extends Service {
    static final int SIZE = 560;  // NAV_SIZE din firmware
    private static final String SSID = "Dnepr-MT10", HOST = "192.168.4.1";
    private static final int PORT = 5010, MIN_FRAME_MS = 66, KEEP_ALIVE_MS = 1000;

    static volatile boolean running;
    static volatile String status = "Oprit";
    static volatile int cropPercent = 60;

    private final Object lock = new Object();
    private final Bitmap frame = Bitmap.createBitmap(SIZE, SIZE, Bitmap.Config.ARGB_8888);
    private boolean fresh, haveFrame;
    private Bitmap padded;
    private MediaProjection projection;
    private VirtualDisplay display;
    private ImageReader reader;
    private HandlerThread captureThread;
    private ConnectivityManager.NetworkCallback callback;
    private volatile Network network;
    private volatile boolean stopped;

    @Override public IBinder onBind(Intent i) { return null; }

    @Override
    public int onStartCommand(Intent intent, int flags, int id) {
        if (intent == null || running) return START_NOT_STICKY;
        running = true;
        status = "Caut bordul…";
        NotificationManager nm = getSystemService(NotificationManager.class);
        nm.createNotificationChannel(new NotificationChannel("bord", "Bord", NotificationManager.IMPORTANCE_LOW));
        PendingIntent open = PendingIntent.getActivity(this, 0, new Intent(this, MainActivity.class), PendingIntent.FLAG_IMMUTABLE);
        startForeground(1, new Notification.Builder(this, "bord")
                .setSmallIcon(R.drawable.icon).setContentTitle("Ecranul e trimis pe bord")
                .setContentIntent(open).setOngoing(true).build(),
                ServiceInfo.FOREGROUND_SERVICE_TYPE_MEDIA_PROJECTION);

        Intent consent = intent.getParcelableExtra("acord");
        projection = getSystemService(MediaProjectionManager.class)
                .getMediaProjection(intent.getIntExtra("rezultat", 0), consent);
        if (projection == null) { stopSelf(); return START_NOT_STICKY; }
        startCapture();
        connectWifi(intent.getStringExtra("parola"));
        new Thread(this::sendLoop, "trimitere").start();
        return START_NOT_STICKY;
    }

    private void startCapture() {
        captureThread = new HandlerThread("captura");
        captureThread.start();
        Handler handler = new Handler(captureThread.getLooper());
        projection.registerCallback(new MediaProjection.Callback() {
            @Override public void onStop() { stopSelf(); }
        }, handler);
        DisplayMetrics m = new DisplayMetrics();
        getSystemService(WindowManager.class).getDefaultDisplay().getRealMetrics(m);
        int w = Math.min(m.widthPixels, m.heightPixels), h = Math.max(m.widthPixels, m.heightPixels);
        int outH = Math.max(SIZE, Math.round((float) SIZE * h / w));
        reader = ImageReader.newInstance(SIZE, outH, PixelFormat.RGBA_8888, 3);
        reader.setOnImageAvailableListener(this::onImage, handler);
        display = projection.createVirtualDisplay("bord", SIZE, outH, m.densityDpi,
                DisplayManager.VIRTUAL_DISPLAY_FLAG_AUTO_MIRROR, reader.getSurface(), null, handler);
    }

    private void onImage(ImageReader r) {
        try (Image image = r.acquireLatestImage()) {
            if (image == null) return;
            Image.Plane plane = image.getPlanes()[0];
            int stride = plane.getRowStride() / plane.getPixelStride(), h = image.getHeight();
            if (padded == null || padded.getWidth() != stride || padded.getHeight() != h) {
                padded = Bitmap.createBitmap(stride, h, Bitmap.Config.ARGB_8888);
            }
            padded.copyPixelsFromBuffer(plane.getBuffer());
            int top = (h - SIZE) * cropPercent / 100;
            synchronized (lock) {
                new Canvas(frame).drawBitmap(padded, new Rect(0, top, SIZE, top + SIZE), new Rect(0, 0, SIZE, SIZE), null);
                fresh = haveFrame = true;
                lock.notifyAll();
            }
        }
    }

    /** Leaga doar aceasta aplicatie de WiFi-ul bordului; hartile raman pe datele mobile. */
    private void connectWifi(String password) {
        NetworkRequest request = new NetworkRequest.Builder()
                .addTransportType(NetworkCapabilities.TRANSPORT_WIFI)
                .removeCapability(NetworkCapabilities.NET_CAPABILITY_INTERNET)
                .setNetworkSpecifier(new WifiNetworkSpecifier.Builder().setSsid(SSID).setWpa2Passphrase(password).build())
                .build();
        callback = new ConnectivityManager.NetworkCallback() {
            @Override public void onAvailable(Network n) { network = n; }
            @Override public void onLost(Network n) { network = null; status = "Bord deconectat"; }
            @Override public void onUnavailable() { status = "Bordul nu a fost găsit"; stopSelf(); }
        };
        getSystemService(ConnectivityManager.class).requestNetwork(request, callback);
    }

    private void sendLoop() {
        while (!stopped) {
            Network n = network;
            if (n != null) {
                try (Socket socket = n.getSocketFactory().createSocket()) {
                    socket.connect(new InetSocketAddress(HOST, PORT), 3000);
                    socket.setSoTimeout(4000);
                    socket.setTcpNoDelay(true);
                    stream(socket);
                } catch (IOException e) {
                    if (!stopped) status = "Reconectare…";
                }
            }
            sleep(500);
        }
    }

    private void stream(Socket socket) throws IOException {
        DataOutputStream out = new DataOutputStream(socket.getOutputStream());
        InputStream in = socket.getInputStream();
        ByteArrayOutputStream jpeg = new ByteArrayOutputStream(64 * 1024);
        while (!stopped) {
            long start = System.currentTimeMillis();
            jpeg.reset();
            synchronized (lock) {
                try {
                    if (!fresh) lock.wait(KEEP_ALIVE_MS);
                } catch (InterruptedException e) {
                    return;
                }
                if (haveFrame) frame.compress(Bitmap.CompressFormat.JPEG, 65, jpeg);
                fresh = false;
            }
            if (jpeg.size() == 0) continue;
            byte[] packet = new byte[8 + jpeg.size()];
            byte[] body = jpeg.toByteArray();
            packet[0] = 'M'; packet[1] = 'T'; packet[2] = 'N'; packet[3] = '1';
            for (int i = 0; i < 4; i++) packet[4 + i] = (byte) (body.length >>> (24 - 8 * i));
            System.arraycopy(body, 0, packet, 8, body.length);
            out.write(packet);
            out.flush();
            int ack = in.read();
            if (ack < 0) throw new IOException("bordul a inchis conexiunea");
            status = ack == 1 ? "Conectat la bord" : "Bordul nu poate citi imaginea";
            sleep(MIN_FRAME_MS - (System.currentTimeMillis() - start));
        }
    }

    private static void sleep(long ms) {
        if (ms <= 0) return;
        try { Thread.sleep(ms); } catch (InterruptedException ignored) { }
    }

    @Override
    public void onDestroy() {
        stopped = true;
        synchronized (lock) { lock.notifyAll(); }
        if (callback != null) getSystemService(ConnectivityManager.class).unregisterNetworkCallback(callback);
        if (display != null) display.release();
        if (projection != null) projection.stop();
        if (captureThread != null) {
            // Inchide cititorul pe firul lui, dupa ultima imagine.
            new Handler(captureThread.getLooper()).post(() -> { if (reader != null) reader.close(); });
            captureThread.quitSafely();
        }
        if (!"Bordul nu a fost găsit".equals(status)) status = "Oprit";
        running = false;
        super.onDestroy();
    }
}
