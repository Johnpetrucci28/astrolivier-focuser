// AstrOlivier Focuser - appli Android
// La page de commande (docs/index.html, embarquee dans l'APK) tourne dans une WebView.
// La WebView d'Android ne gere pas le Bluetooth web : ce fichier fournit le Bluetooth Low Energy
// natif a la page via l'objet JavaScript "AstroBLE" (connect / send / disconnect) et lui renvoie
// les evenements par window.astroBleEvent(type, data).
// (c) 2026 Olivier (AstrOlivier) - licence MIT
package com.astrolivier.focuser;

import android.Manifest;
import android.annotation.SuppressLint;
import android.app.Activity;
import android.bluetooth.BluetoothAdapter;
import android.bluetooth.BluetoothDevice;
import android.bluetooth.BluetoothGatt;
import android.bluetooth.BluetoothGattCallback;
import android.bluetooth.BluetoothGattCharacteristic;
import android.bluetooth.BluetoothGattDescriptor;
import android.bluetooth.BluetoothGattService;
import android.bluetooth.BluetoothManager;
import android.bluetooth.BluetoothProfile;
import android.bluetooth.le.BluetoothLeScanner;
import android.bluetooth.le.ScanCallback;
import android.bluetooth.le.ScanRecord;
import android.bluetooth.le.ScanResult;
import android.bluetooth.le.ScanSettings;
import android.content.Intent;
import android.content.pm.PackageManager;
import android.graphics.Color;
import android.os.Build;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.os.ParcelUuid;
import android.view.WindowManager;
import android.webkit.JavascriptInterface;
import android.webkit.WebSettings;
import android.webkit.WebView;
import android.webkit.WebViewClient;

import org.json.JSONObject;

import java.nio.charset.StandardCharsets;
import java.util.ArrayDeque;
import java.util.ArrayList;
import java.util.List;
import java.util.UUID;

@SuppressLint("MissingPermission")
public class MainActivity extends Activity {
    static final UUID NUS = UUID.fromString("6e400001-b5a3-f393-e0a9-e50e24dcca9e");
    static final UUID RX = UUID.fromString("6e400002-b5a3-f393-e0a9-e50e24dcca9e");
    static final UUID TX = UUID.fromString("6e400003-b5a3-f393-e0a9-e50e24dcca9e");
    static final UUID CCCD = UUID.fromString("00002902-0000-1000-8000-00805f9b34fb");
    static final String NAME = "AstrOlivier";
    static final int REQ_PERM = 1, REQ_BT_ON = 2;
    static final long SCAN_MS = 12000;

    private WebView web;
    private final Handler ui = new Handler(Looper.getMainLooper());
    private BluetoothAdapter adapter;
    private BluetoothLeScanner scanner;
    private BluetoothGatt gatt;
    private BluetoothGattCharacteristic rxChar;
    private boolean scanning = false, pendingConnect = false, ready = false;
    private final ArrayDeque<byte[]> writeQueue = new ArrayDeque<>();
    private boolean writing = false;

    @SuppressLint({"SetJavaScriptEnabled", "AddJavascriptInterface"})
    @Override
    protected void onCreate(Bundle b) {
        super.onCreate(b);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        getWindow().setStatusBarColor(Color.parseColor("#0b1020"));
        getWindow().setNavigationBarColor(Color.parseColor("#0b1020"));
        BluetoothManager bm = (BluetoothManager) getSystemService(BLUETOOTH_SERVICE);
        adapter = bm != null ? bm.getAdapter() : null;

        web = new WebView(this);
        web.setBackgroundColor(Color.parseColor("#0b1020"));
        WebSettings s = web.getSettings();
        s.setJavaScriptEnabled(true);
        s.setDomStorageEnabled(true);
        s.setAllowFileAccess(true);
        web.setWebViewClient(new WebViewClient());
        web.addJavascriptInterface(new Bridge(), "AstroBLE");
        setContentView(web);
        web.loadUrl("file:///android_asset/web/index.html");
    }

    @Override
    protected void onDestroy() {
        stopScan();
        closeGatt();
        super.onDestroy();
    }

    // ---------------- page -> natif ----------------
    class Bridge {
        @JavascriptInterface public void connect() { ui.post(MainActivity.this::startConnect); }
        @JavascriptInterface public void disconnect() { ui.post(() -> { stopScan(); closeGatt(); event("disconnected", ""); }); }
        @JavascriptInterface public void send(String s) { ui.post(() -> enqueue(s.getBytes(StandardCharsets.UTF_8))); }
    }

    // ---------------- natif -> page ----------------
    private void event(String type, String data) {
        final String js = "window.astroBleEvent&&window.astroBleEvent(" + JSONObject.quote(type) + "," + JSONObject.quote(data) + ")";
        ui.post(() -> web.evaluateJavascript(js, null));
    }

    // ---------------- autorisations ----------------
    private String[] neededPerms() {
        if (Build.VERSION.SDK_INT >= 31)
            return new String[]{Manifest.permission.BLUETOOTH_SCAN, Manifest.permission.BLUETOOTH_CONNECT};
        return new String[]{Manifest.permission.ACCESS_FINE_LOCATION};
    }

    private boolean hasPerms() {
        for (String p : neededPerms())
            if (checkSelfPermission(p) != PackageManager.PERMISSION_GRANTED) return false;
        return true;
    }

    @Override
    public void onRequestPermissionsResult(int code, String[] perms, int[] res) {
        if (code != REQ_PERM) return;
        if (pendingConnect && hasPerms()) startConnect();
        else { pendingConnect = false; event("error", "Autorisation Bluetooth refusée : Réglages > Applis > AstrOlivier Focuser > Autorisations."); }
    }

    @Override
    protected void onActivityResult(int code, int res, Intent data) {
        super.onActivityResult(code, res, data);
        if (code == REQ_BT_ON) {
            if (adapter != null && adapter.isEnabled() && pendingConnect) startConnect();
            else { pendingConnect = false; event("error", "Bluetooth désactivé."); }
        }
    }

    // ---------------- recherche ----------------
    private void startConnect() {
        if (adapter == null) { event("error", "Ce téléphone n'a pas de Bluetooth."); return; }
        pendingConnect = true;
        if (!hasPerms()) { requestPermissions(neededPerms(), REQ_PERM); return; }
        if (!adapter.isEnabled()) { startActivityForResult(new Intent(BluetoothAdapter.ACTION_REQUEST_ENABLE), REQ_BT_ON); return; }
        pendingConnect = false;
        closeGatt();
        scanner = adapter.getBluetoothLeScanner();
        if (scanner == null) { event("error", "Recherche Bluetooth impossible."); return; }
        ScanSettings st = new ScanSettings.Builder().setScanMode(ScanSettings.SCAN_MODE_LOW_LATENCY).build();
        scanning = true;
        event("status", "Recherche de AstrOlivier-Focuser…");
        scanner.startScan(null, st, scanCb);
        ui.postDelayed(scanTimeout, SCAN_MS);
    }

    private final Runnable scanTimeout = () -> {
        if (!scanning) return;
        stopScan();
        event("error", "Focuser introuvable : vérifie qu'il est allumé, à portée, et qu'aucun autre appareil n'y est connecté."
                + (Build.VERSION.SDK_INT < 31 ? " (La localisation du téléphone doit être activée.)" : ""));
    };

    private void stopScan() {
        ui.removeCallbacks(scanTimeout);
        if (scanning && scanner != null) {
            try { scanner.stopScan(scanCb); } catch (Exception ignored) { }
        }
        scanning = false;
    }

    private final ScanCallback scanCb = new ScanCallback() {
        @Override public void onScanResult(int type, ScanResult r) {
            if (!scanning) return;
            ScanRecord rec = r.getScanRecord();
            boolean match = false;
            if (rec != null) {
                String n = rec.getDeviceName();
                if (n != null && n.startsWith(NAME)) match = true;
                List<ParcelUuid> u = rec.getServiceUuids();
                if (u != null && u.contains(new ParcelUuid(NUS))) match = true;
            }
            if (!match) return;
            stopScan();
            connectTo(r.getDevice());
        }
        @Override public void onScanFailed(int err) {
            scanning = false;
            event("error", "Échec de la recherche Bluetooth (" + err + ").");
        }
    };

    // ---------------- connexion GATT ----------------
    private void connectTo(BluetoothDevice d) {
        event("status", "Connexion…");
        ready = false;
        gatt = d.connectGatt(this, false, gattCb, BluetoothDevice.TRANSPORT_LE);
    }

    private void closeGatt() {
        ready = false;
        writeQueue.clear();
        writing = false;
        rxChar = null;
        if (gatt != null) {
            try { gatt.disconnect(); gatt.close(); } catch (Exception ignored) { }
            gatt = null;
        }
    }

    private final BluetoothGattCallback gattCb = new BluetoothGattCallback() {
        @Override public void onConnectionStateChange(BluetoothGatt g, int status, int state) {
            if (state == BluetoothProfile.STATE_CONNECTED) {
                ui.post(() -> { if (!g.requestMtu(185)) g.discoverServices(); });
            } else if (state == BluetoothProfile.STATE_DISCONNECTED) {
                ui.post(() -> {
                    boolean was = ready;
                    if (g == gatt) closeGatt(); else g.close();
                    event(was ? "disconnected" : "error", was ? "" : "Connexion impossible (" + status + "). Réessaie.");
                });
            }
        }

        @Override public void onMtuChanged(BluetoothGatt g, int mtu, int status) {
            ui.post(g::discoverServices);
        }

        @Override public void onServicesDiscovered(BluetoothGatt g, int status) {
            BluetoothGattService s = g.getService(NUS);
            if (s == null) { ui.post(() -> { closeGatt(); event("error", "Ce n'est pas un focuser AstrOlivier."); }); return; }
            BluetoothGattCharacteristic tx = s.getCharacteristic(TX);
            rxChar = s.getCharacteristic(RX);
            g.setCharacteristicNotification(tx, true);
            BluetoothGattDescriptor d = tx.getDescriptor(CCCD);
            if (d != null) writeDescriptor(g, d, BluetoothGattDescriptor.ENABLE_NOTIFICATION_VALUE);
            else onReady(g);
        }

        @Override public void onDescriptorWrite(BluetoothGatt g, BluetoothGattDescriptor d, int status) {
            onReady(g);
        }

        // Android 13+
        @Override public void onCharacteristicChanged(BluetoothGatt g, BluetoothGattCharacteristic c, byte[] value) {
            if (TX.equals(c.getUuid())) event("data", new String(value, StandardCharsets.UTF_8));
        }

        // Android 12 et avant
        @SuppressWarnings("deprecation")
        @Override public void onCharacteristicChanged(BluetoothGatt g, BluetoothGattCharacteristic c) {
            if (Build.VERSION.SDK_INT >= 33) return;
            if (TX.equals(c.getUuid())) event("data", new String(c.getValue(), StandardCharsets.UTF_8));
        }

        @Override public void onCharacteristicWrite(BluetoothGatt g, BluetoothGattCharacteristic c, int status) {
            ui.post(() -> { writing = false; pump(); });
        }
    };

    private void onReady(BluetoothGatt g) {
        ui.post(() -> {
            if (g != gatt) return;
            ready = true;
            BluetoothDevice d = g.getDevice();
            event("connected", "AstrOlivier-Focuser (" + d.getAddress() + ")");
            pump();
        });
    }

    @SuppressWarnings("deprecation")
    private void writeDescriptor(BluetoothGatt g, BluetoothGattDescriptor d, byte[] v) {
        if (Build.VERSION.SDK_INT >= 33) g.writeDescriptor(d, v);
        else { d.setValue(v); g.writeDescriptor(d); }
    }

    // ---------------- envoi (une ecriture a la fois, morceaux de 20 octets) ----------------
    private void enqueue(byte[] data) {
        if (!ready) return;
        for (int i = 0; i < data.length; i += 20) {
            int n = Math.min(20, data.length - i);
            byte[] part = new byte[n];
            System.arraycopy(data, i, part, 0, n);
            writeQueue.add(part);
        }
        pump();
    }

    @SuppressWarnings("deprecation")
    private void pump() {
        if (writing || !ready || rxChar == null || gatt == null || writeQueue.isEmpty()) return;
        byte[] v = writeQueue.poll();
        writing = true;
        boolean ok;
        if (Build.VERSION.SDK_INT >= 33) {
            ok = gatt.writeCharacteristic(rxChar, v, BluetoothGattCharacteristic.WRITE_TYPE_DEFAULT) == BluetoothGatt.GATT_SUCCESS;
        } else {
            rxChar.setWriteType(BluetoothGattCharacteristic.WRITE_TYPE_DEFAULT);
            rxChar.setValue(v);
            ok = gatt.writeCharacteristic(rxChar);
        }
        if (!ok) { writing = false; ui.postDelayed(this::pump, 50); writeQueue.addFirst(v); }
    }
}
