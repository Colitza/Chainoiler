package ro.dnepr.bord;

import java.util.regex.Matcher;
import java.util.regex.Pattern;

/** Desparte textul unei notificari de navigatie in distanta, indicatie si sosire. */
final class NavText {
    private static final Pattern DISTANCE = Pattern.compile(
            "(?<![\\p{L}\\d.,:])(\\d{1,4}(?:[.,]\\d{1,2})?)[\\s\\u00a0\\u202f]*(km|m|mi|ft|yd|км|м)(?![\\p{L}\\d/])",
            Pattern.CASE_INSENSITIVE | Pattern.UNICODE_CASE);
    private static final Pattern CLOCK = Pattern.compile("(?<!\\d)([01]?\\d|2[0-3]):[0-5]\\d(?!\\d)");
    private static final String TRIM = "^[\\s\\u00a0\\u202f•·,;:|–—-]+|[\\s\\u00a0\\u202f•·,;:|–—-]+$";

    final String distance, street, eta;

    private NavText(String distance, String street, String eta) {
        this.distance = distance;
        this.street = street;
        this.eta = eta;
    }

    /** Intoarce null daca nu gaseste nicio distanta pana la viraj (nu e o indicatie). */
    static NavText parse(String title, String text, String sub) {
        title = clean(title);
        text = clean(text);
        sub = clean(sub);
        // Sosirea se recunoaste dupa ora; de obicei e in subText, uneori in text.
        String eta = "";
        if (CLOCK.matcher(sub).find()) eta = sub;
        else if (CLOCK.matcher(text).find()) { eta = text; text = ""; }
        String distance = "";
        Matcher m = DISTANCE.matcher(title);
        if (m.find()) {
            distance = m.group(1) + " " + m.group(2);
            title = clean(title.substring(0, m.start()) + " " + title.substring(m.end()));
        } else if ((m = DISTANCE.matcher(text)).find()) {
            distance = m.group(1) + " " + m.group(2);
            text = clean(text.substring(0, m.start()) + " " + text.substring(m.end()));
        }
        if (distance.isEmpty()) return null;
        String street = title.isEmpty() ? text : (text.isEmpty() ? title : title + "\n" + text);
        return new NavText(distance, street, eta);
    }

    private static String clean(String s) {
        return s == null ? "" : s.replaceAll("[\\t\\n\\r ]+", " ").replaceAll(TRIM, "");
    }
}
