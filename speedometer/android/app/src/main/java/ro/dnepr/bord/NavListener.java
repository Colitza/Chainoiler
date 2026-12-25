package ro.dnepr.bord;

import android.app.Notification;
import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.drawable.Drawable;
import android.os.Bundle;
import android.service.notification.NotificationListenerService;
import android.service.notification.StatusBarNotification;
import java.util.Map;
import java.util.TreeMap;

/** Citeste doar notificarile aplicatiilor de navigatie; restul sunt ignorate. */
public class NavListener extends NotificationListenerService {
    private static final String[] APPS = {"com.google.android.apps.maps", "com.waze", "net.osmand", "com.wikiloc"};
    private static final Map<String, String> REPORT = new TreeMap<>();
    private String activeKey;

    private static boolean isNavigation(String pkg) {
        for (String a : APPS) if (pkg.equals(a) || pkg.startsWith(a + ".")) return true;
        return false;
    }

    /** Continutul apare doar pentru aplicatiile de navigatie. */
    static synchronized String report() {
        if (REPORT.isEmpty()) return "Nicio notificare de la aplicațiile de navigație.";
        return String.join("\n\n", REPORT.values());
    }
    private static synchronized void record(String key, String text) {
        if (REPORT.size() > 20) REPORT.clear();
        REPORT.put(key, text);
    }

    private static String describe(StatusBarNotification sbn, ViewText views) {
        Notification n = sbn.getNotification();
        StringBuilder b = new StringBuilder(sbn.getPackageName()).append(" id=").append(sbn.getId())
                .append(" permanenta=").append(sbn.isOngoing()).append(" categorie=").append(n.category)
                .append(" imagine=").append(n.getLargeIcon() != null);
        for (String k : n.extras.keySet()) {
            CharSequence v = n.extras.getCharSequence(k);
            if (v != null && !k.equals(Notification.EXTRA_TEMPLATE)) b.append("\n  ").append(k).append(": ").append(v);
        }
        if (!views.texts.isEmpty()) b.append("\n  aspect propriu: ").append(views.texts);
        if (!views.error.isEmpty()) b.append("\n  aspect propriu, eroare: ").append(views.error);
        return b.toString();
    }

    @Override
    public void onListenerConnected() {
        try {
            for (StatusBarNotification n : getActiveNotifications()) onNotificationPosted(n);
        } catch (SecurityException ignored) { }
    }

    @Override
    public void onNotificationPosted(StatusBarNotification sbn) {
        if (!isNavigation(sbn.getPackageName())) return;
        Notification n = sbn.getNotification();
        ViewText views = ViewText.read(this, n);
        record(sbn.getKey(), describe(sbn, views));
        if (!sbn.isOngoing() || (n.flags & Notification.FLAG_GROUP_SUMMARY) != 0) return;
        Bundle e = n.extras;
        String title = string(e, Notification.EXTRA_TITLE), text = string(e, Notification.EXTRA_TEXT);
        String big = string(e, Notification.EXTRA_BIG_TEXT), sub = string(e, Notification.EXTRA_SUB_TEXT);
        NavText nav = NavText.parse(title, text.isEmpty() ? big : text, sub);
        Bitmap image = bitmap(n.getLargeIcon() == null ? null : n.getLargeIcon().loadDrawable(this));
        if (nav == null && !big.isEmpty()) nav = NavText.parse(title, big, sub);
        if (nav == null && !views.texts.isEmpty()) {
            nav = NavText.parse(views.texts.get(0), String.join(" ", views.texts.subList(1, views.texts.size())), "");
            if (image == null) image = bitmap(views.image);
        }
        BoardLink link = BoardLink.get(this);
        if (nav == null) {
            link.lastSeen = "Fără indicații în notificare: " + title + " | " + text + " | " + sub;
            if (sbn.getKey().equals(activeKey)) { activeKey = null; link.stop(); }
            return;
        }
        activeKey = sbn.getKey();
        link.lastSeen = nav.distance + " | " + nav.street.replace('\n', ' ') + " | " + nav.eta;
        link.show(nav, image);
    }

    @Override
    public void onNotificationRemoved(StatusBarNotification sbn) {
        if (sbn.getKey().equals(activeKey)) { activeKey = null; BoardLink.get(this).stop(); }
    }

    @Override public void onListenerDisconnected() { BoardLink.get(this).stop(); }

    private static String string(Bundle e, String key) {
        CharSequence c = e.getCharSequence(key);
        return c == null ? "" : c.toString();
    }

    private static Bitmap bitmap(Drawable d) {
        if (d == null) return null;
        int w = Math.max(1, d.getIntrinsicWidth()), h = Math.max(1, d.getIntrinsicHeight());
        Bitmap b = Bitmap.createBitmap(w, h, Bitmap.Config.ARGB_8888);
        d.setBounds(0, 0, w, h);
        d.draw(new Canvas(b));
        return b;
    }
}
