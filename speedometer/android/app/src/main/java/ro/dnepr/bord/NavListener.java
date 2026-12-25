package ro.dnepr.bord;

import android.app.Notification;
import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.drawable.Drawable;
import android.graphics.drawable.Icon;
import android.os.Bundle;
import android.service.notification.NotificationListenerService;
import android.service.notification.StatusBarNotification;
import java.util.Set;

/** Citeste doar notificarile aplicatiilor de navigatie; restul sunt ignorate. */
public class NavListener extends NotificationListenerService {
    private static final Set<String> APPS = Set.of("com.google.android.apps.maps", "com.waze",
            "net.osmand", "net.osmand.plus", "com.wikiloc.wikilocandroid");
    private String activeKey;

    @Override
    public void onListenerConnected() {
        try {
            for (StatusBarNotification n : getActiveNotifications()) onNotificationPosted(n);
        } catch (SecurityException ignored) { }
    }

    @Override
    public void onNotificationPosted(StatusBarNotification sbn) {
        if (!APPS.contains(sbn.getPackageName()) || !sbn.isOngoing()) return;
        Notification n = sbn.getNotification();
        Bundle e = n.extras;
        String title = string(e, Notification.EXTRA_TITLE), text = string(e, Notification.EXTRA_TEXT);
        String big = string(e, Notification.EXTRA_BIG_TEXT), sub = string(e, Notification.EXTRA_SUB_TEXT);
        NavText nav = NavText.parse(title, text.isEmpty() ? big : text, sub);
        BoardLink link = BoardLink.get(this);
        if (nav == null) {
            link.lastSeen = "Fără indicații în notificare: " + title + " | " + text + " | " + sub;
            if (sbn.getKey().equals(activeKey)) { activeKey = null; link.stop(); }
            return;
        }
        activeKey = sbn.getKey();
        link.lastSeen = nav.distance + " | " + nav.street.replace('\n', ' ') + " | " + nav.eta;
        link.show(nav, bitmap(n.getLargeIcon()));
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

    private Bitmap bitmap(Icon icon) {
        if (icon == null) return null;
        Drawable d = icon.loadDrawable(this);
        if (d == null) return null;
        int w = Math.max(1, d.getIntrinsicWidth()), h = Math.max(1, d.getIntrinsicHeight());
        Bitmap b = Bitmap.createBitmap(w, h, Bitmap.Config.ARGB_8888);
        d.setBounds(0, 0, w, h);
        d.draw(new Canvas(b));
        return b;
    }
}
