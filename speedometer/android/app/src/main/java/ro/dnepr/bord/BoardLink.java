package ro.dnepr.bord;

import android.Manifest;
import android.annotation.SuppressLint;
import android.bluetooth.BluetoothAdapter;
import android.bluetooth.BluetoothDevice;
import android.bluetooth.BluetoothGatt;
import android.bluetooth.BluetoothGattCallback;
import android.bluetooth.BluetoothGattCharacteristic;
import android.bluetooth.BluetoothGattService;
import android.bluetooth.BluetoothManager;
import android.bluetooth.BluetoothProfile;
import android.bluetooth.BluetoothStatusCodes;
import android.bluetooth.le.BluetoothLeScanner;
import android.bluetooth.le.ScanCallback;
import android.bluetooth.le.ScanFilter;
import android.bluetooth.le.ScanResult;
import android.bluetooth.le.ScanSettings;
import android.content.Context;
import android.content.pm.PackageManager;
import android.graphics.Bitmap;
import android.os.Build;
import android.os.Handler;
import android.os.HandlerThread;
import android.os.ParcelUuid;
import java.util.Arrays;
import java.util.List;
import java.util.UUID;

/** Legatura Bluetooth cu bordul. Toata starea e folosita doar pe firul `h`. */
@SuppressLint("MissingPermission")  // verificata in allowed()
final class BoardLink {
    private static final UUID SERVICE = UUID.fromString("6d743130-0001-4b6e-8f70-646e65707200");
    private static final UUID TURNS = UUID.fromString("6d743130-0002-4b6e-8f70-646e65707200");
    private static final int PING = 0, CLEAR = 255, CARDS = 4;
    private static final long PING_MS = 5000, SCAN_MS = 20000, RETRY_MS = 10000, PAIR_MS = 90000;
    private static BoardLink instance;

    volatile String status = "Bluetooth: în așteptare", lastSeen = "Nicio navigație pornită încă";
    volatile Bitmap[] preview = new Bitmap[CARDS];

    private final Context app;
    private final Handler h;
    private final byte[][] wanted = new byte[CARDS][], sent = new byte[CARDS][];
    private BluetoothGatt gatt;
    private BluetoothGattCharacteristic turns;
    private boolean navigating, clearPending, scanning, writing, pairing;
    private int mtu = 23, sendingId, offset;
    private byte[] sending;

    static synchronized BoardLink get(Context c) {
        if (instance == null) instance = new BoardLink(c.getApplicationContext());
        return instance;
    }

    private BoardLink(Context app) {
        this.app = app;
        HandlerThread t = new HandlerThread("bluetooth");
        t.start();
        h = new Handler(t.getLooper());
    }

    static String[] permissions() {
        return Build.VERSION.SDK_INT >= 31
                ? new String[] {Manifest.permission.BLUETOOTH_SCAN, Manifest.permission.BLUETOOTH_CONNECT}
                : new String[] {Manifest.permission.ACCESS_FINE_LOCATION};
    }

    static boolean allowed(Context c) {
        for (String p : permissions()) if (c.checkSelfPermission(p) != PackageManager.PERMISSION_GRANTED) return false;
        return true;
    }

    void show(NavText nav, Bitmap icon) {
        Bitmap[] b = {
            icon == null ? null : CardImage.icon(icon),
            CardImage.text(nav.distance, 360, 76, 68, 1),
            nav.street.isEmpty() ? null : CardImage.text(nav.street, 440, 100, 40, 2),
            nav.eta.isEmpty() ? null : CardImage.text(nav.eta, 400, 34, 28, 1)};
        byte[][] data = new byte[CARDS][];
        // O imagine 0x0 sterge ce era pe bord.
        for (int i = 0; i < CARDS; i++) data[i] = b[i] == null ? new byte[4] : CardImage.encode(b[i]);
        preview = b;
        h.post(() -> {
            System.arraycopy(data, 0, wanted, 0, CARDS);
            navigating = true;
            clearPending = false;
            if (gatt == null) connect(); else pump();
        });
    }

    void stop() {
        preview = new Bitmap[CARDS];
        h.post(() -> {
            if (!navigating) return;
            navigating = false;
            clearPending = turns != null;
            if (turns != null) pump(); else if (!pairing) close();
        });
    }

    /** Prima conectare, cu aplicatia deschisa, ca telefonul sa poata cere PIN-ul. */
    void pair() {
        h.post(() -> {
            pairing = true;
            h.postDelayed(() -> { pairing = false; if (!navigating) close(); }, PAIR_MS);
            if (gatt == null) connect(); else pump();
        });
    }

    private final Runnable retry = () -> { if ((navigating || pairing) && gatt == null) connect(); };
    private final Runnable ping = new Runnable() {
        @Override public void run() {
            if (turns == null) return;
            pump();
            if (!writing) write(new byte[] {PING, 3});
            h.postDelayed(this, PING_MS);
        }
    };

    private void connect() {
        if (scanning) return;
        if (!allowed(app)) { status = "Lipsește permisiunea Bluetooth"; return; }
        BluetoothAdapter a = app.getSystemService(BluetoothManager.class).getAdapter();
        BluetoothLeScanner s = a == null || !a.isEnabled() ? null : a.getBluetoothLeScanner();
        if (s == null) { status = "Pornește Bluetooth"; later(); return; }
        status = "Caut bordul…";
        scanning = true;
        List<ScanFilter> filter = List.of(new ScanFilter.Builder().setServiceUuid(new ParcelUuid(SERVICE)).build());
        s.startScan(filter, new ScanSettings.Builder().setScanMode(ScanSettings.SCAN_MODE_BALANCED).build(), scan);
        h.postDelayed(scanTimeout, SCAN_MS);
    }

    private void later() { h.removeCallbacks(retry); h.postDelayed(retry, RETRY_MS); }

    private void stopScan() {
        if (!scanning) return;
        scanning = false;
        h.removeCallbacks(scanTimeout);
        BluetoothAdapter a = app.getSystemService(BluetoothManager.class).getAdapter();
        BluetoothLeScanner s = a == null ? null : a.getBluetoothLeScanner();
        if (s != null) s.stopScan(scan);
    }

    private final Runnable scanTimeout = () -> { stopScan(); status = "Bordul nu a fost găsit"; later(); };

    private final ScanCallback scan = new ScanCallback() {
        @Override public void onScanResult(int type, ScanResult r) {
            BluetoothDevice d = r.getDevice();
            h.post(() -> {
                if (!scanning) return;
                stopScan();
                status = "Mă conectez…";
                gatt = d.connectGatt(app, false, callback, BluetoothDevice.TRANSPORT_LE, BluetoothDevice.PHY_LE_1M_MASK, h);
            });
        }
        @Override public void onScanFailed(int error) {
            h.post(() -> { scanning = false; h.removeCallbacks(scanTimeout); status = "Căutare eșuată (" + error + ")"; later(); });
        }
    };

    // connectGatt primeste `h`, deci raspunsurile vin pe acelasi fir.
    private final BluetoothGattCallback callback = new BluetoothGattCallback() {
        @Override public void onConnectionStateChange(BluetoothGatt g, int s, int state) {
            if (g != gatt) return;
            if (state == BluetoothProfile.STATE_CONNECTED) {
                if (!g.requestMtu(517)) g.discoverServices();
            } else {
                close();
                status = "Bord deconectat";
                if (navigating || pairing) later();
            }
        }
        @Override public void onMtuChanged(BluetoothGatt g, int value, int s) {
            if (s == BluetoothGatt.GATT_SUCCESS) mtu = value;
            g.discoverServices();
        }
        @Override public void onServicesDiscovered(BluetoothGatt g, int s) {
            BluetoothGattService service = g.getService(SERVICE);
            turns = service == null ? null : service.getCharacteristic(TURNS);
            if (turns == null) { status = "Bordul are alt firmware"; close(); later(); return; }
            Arrays.fill(sent, null);
            if (g.getDevice().getBondState() == BluetoothDevice.BOND_NONE) {
                status = "Scrie PIN-ul de pe bord";
                g.getDevice().createBond();
            }
            waitBond.run();
        }
        @Override public void onCharacteristicWrite(BluetoothGatt g, BluetoothGattCharacteristic c, int s) {
            writing = false;
            if (s != BluetoothGatt.GATT_SUCCESS) {
                sending = null;
                status = "Bordul a refuzat datele (" + s + ")";
                return;  // pingul reincearca
            }
            status = "Conectat la bord";
            if (sending != null && offset >= sending.length) { sent[sendingId - 1] = sending; sending = null; }
            pump();
        }
    };

    private final Runnable waitBond = new Runnable() {
        @Override public void run() {
            if (gatt == null || turns == null) return;
            if (gatt.getDevice().getBondState() != BluetoothDevice.BOND_BONDED) { h.postDelayed(this, 500); return; }
            status = "Conectat la bord";
            h.removeCallbacks(ping);
            ping.run();
        }
    };

    /** Trimite pe rand imaginile schimbate, bucata cu bucata. */
    private void pump() {
        if (writing || turns == null || gatt == null
                || gatt.getDevice().getBondState() != BluetoothDevice.BOND_BONDED) return;
        if (clearPending) {
            clearPending = false;
            sending = null;
            Arrays.fill(sent, null);
            write(new byte[] {(byte) CLEAR, 3});
            return;
        }
        if (!navigating) { if (!pairing) close(); return; }
        if (sending == null) {
            for (int i = 0; i < CARDS && sending == null; i++) {
                if (wanted[i] != null && !Arrays.equals(wanted[i], sent[i])) { sending = wanted[i]; sendingId = i + 1; offset = 0; }
            }
            if (sending == null) return;
        }
        int n = Math.min(Math.min(mtu - 3, 512) - 2, sending.length - offset);
        byte[] p = new byte[n + 2];
        p[0] = (byte) sendingId;
        p[1] = (byte) ((offset == 0 ? 1 : 0) | (offset + n == sending.length ? 2 : 0));
        System.arraycopy(sending, offset, p, 2, n);
        if (write(p)) offset += n;
    }

    @SuppressWarnings("deprecation")
    private boolean write(byte[] p) {
        turns.setWriteType(BluetoothGattCharacteristic.WRITE_TYPE_DEFAULT);
        if (Build.VERSION.SDK_INT >= 33) {
            writing = gatt.writeCharacteristic(turns, p, BluetoothGattCharacteristic.WRITE_TYPE_DEFAULT)
                    == BluetoothStatusCodes.SUCCESS;
        } else {
            turns.setValue(p);
            writing = gatt.writeCharacteristic(turns);
        }
        return writing;
    }

    private void close() {
        stopScan();
        h.removeCallbacks(ping);
        h.removeCallbacks(waitBond);
        if (gatt != null) { gatt.disconnect(); gatt.close(); }
        gatt = null;
        turns = null;
        sending = null;
        writing = false;
        mtu = 23;
        if (!navigating && !pairing) status = "Bluetooth: în așteptare";
    }
}
