package ro.dnepr.bord;

import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Rect;
import android.graphics.Typeface;
import android.text.Layout;
import android.text.StaticLayout;
import android.text.TextPaint;
import android.text.TextUtils;
import java.io.ByteArrayOutputStream;

/** Imaginile mici de pe bord. Dimensiunile si codarea sunt cele din lib/core/cards.h. */
final class CardImage {
    static final int ICON = 1, DISTANCE = 2, STREET = 3, ETA = 4;

    static Bitmap text(String s, int w, int h, int size, int lines) {
        Bitmap b = Bitmap.createBitmap(w, h, Bitmap.Config.ARGB_8888);
        TextPaint p = new TextPaint(TextPaint.ANTI_ALIAS_FLAG);
        p.setColor(Color.WHITE);
        p.setTypeface(Typeface.create(Typeface.DEFAULT, Typeface.BOLD));
        p.setTextSize(size);
        while (lines == 1 && p.measureText(s) > w && p.getTextSize() > 12) p.setTextSize(p.getTextSize() - 2);
        StaticLayout l = StaticLayout.Builder.obtain(s, 0, s.length(), p, w)
                .setAlignment(Layout.Alignment.ALIGN_CENTER).setMaxLines(lines)
                .setEllipsize(TextUtils.TruncateAt.END).setIncludePad(false).build();
        Canvas c = new Canvas(b);
        c.translate(0, Math.max(0, (h - l.getHeight()) / 2f));
        l.draw(c);
        return b;
    }

    /** Sageata din notificare: pastram forma, bordul ii da culoarea. */
    static Bitmap icon(Bitmap src) {
        Bitmap b = Bitmap.createBitmap(160, 160, Bitmap.Config.ARGB_8888);
        Canvas c = new Canvas(b);
        float k = Math.min(160f / src.getWidth(), 160f / src.getHeight());
        int w = Math.round(src.getWidth() * k), h = Math.round(src.getHeight() * k);
        c.drawBitmap(src, null, new Rect((160 - w) / 2, (160 - h) / 2, (160 + w) / 2, (160 + h) / 2),
                new android.graphics.Paint(android.graphics.Paint.FILTER_BITMAP_FLAG));
        int[] px = new int[160 * 160];
        b.getPixels(px, 0, 160, 0, 0, 160, 160);
        // Fundal opac: forma e data de diferenta fata de culoarea coltului, nu de transparenta.
        int corner = px[0];
        boolean opaque = Color.alpha(corner) > 200;
        for (int i = 0; i < px.length; i++) {
            int a = Color.alpha(px[i]);
            if (opaque) {
                int d = Math.abs(Color.red(px[i]) - Color.red(corner)) + Math.abs(Color.green(px[i]) - Color.green(corner))
                        + Math.abs(Color.blue(px[i]) - Color.blue(corner));
                a = Math.min(255, d);
            }
            px[i] = Color.argb(a, 255, 255, 255);
        }
        b.setPixels(px, 0, 160, 0, 0, 160, 160);
        return b;
    }

    static byte[] encode(Bitmap b) {
        int w = b.getWidth(), h = b.getHeight();
        int[] px = new int[w * h];
        b.getPixels(px, 0, w, 0, 0, w, h);
        byte[] levels = new byte[px.length];
        for (int i = 0; i < px.length; i++) levels[i] = (byte) (((px[i] >>> 24) * 3 + 127) / 255);
        return encode(levels, w, h);
    }

    static byte[] encode(byte[] levels, int w, int h) {
        ByteArrayOutputStream out = new ByteArrayOutputStream();
        out.write(w >> 8); out.write(w); out.write(h >> 8); out.write(h);
        for (int i = 0; i < levels.length; ) {
            int run = 1;
            while (run < 64 && i + run < levels.length && levels[i + run] == levels[i]) run++;
            out.write(levels[i] << 6 | (run - 1));
            i += run;
        }
        return out.toByteArray();
    }
}
