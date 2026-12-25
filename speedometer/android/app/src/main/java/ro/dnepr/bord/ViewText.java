package ro.dnepr.bord;

import android.app.Notification;
import android.content.Context;
import android.view.View;
import android.view.ViewGroup;
import android.widget.FrameLayout;
import android.widget.ImageView;
import android.widget.RemoteViews;
import android.widget.TextView;
import android.graphics.drawable.Drawable;
import java.util.ArrayList;
import java.util.List;

/** Textele si cea mai mare imagine din notificarile cu aspect propriu (RemoteViews). */
final class ViewText {
    final List<String> texts = new ArrayList<>();
    Drawable image;
    String error = "";

    @SuppressWarnings("deprecation")
    static ViewText read(Context c, Notification n) {
        ViewText out = new ViewText();
        for (RemoteViews v : new RemoteViews[] {n.bigContentView, n.contentView, n.headsUpContentView}) {
            if (v == null || !out.texts.isEmpty()) continue;
            try {
                out.walk(v.apply(c, new FrameLayout(c)));
            } catch (RuntimeException e) {  // aspectul altei aplicatii poate esua oricum
                out.error = e.getClass().getSimpleName();
            }
        }
        return out;
    }

    private void walk(View v) {
        if (v.getVisibility() != View.VISIBLE) return;
        if (v instanceof TextView) {
            String s = ((TextView) v).getText().toString().trim();
            if (!s.isEmpty()) texts.add(s);
        } else if (v instanceof ImageView) {
            Drawable d = ((ImageView) v).getDrawable();
            if (d != null && (image == null || d.getIntrinsicWidth() > image.getIntrinsicWidth())) image = d;
        } else if (v instanceof ViewGroup) {
            ViewGroup g = (ViewGroup) v;
            for (int i = 0; i < g.getChildCount(); i++) walk(g.getChildAt(i));
        }
    }
}
