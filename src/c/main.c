// M3 Expressive — a Material 3 style "alarm card" watchface for Pebble Time 2 (emery).
//
// Battery notes
// - Redraws only from the MINUTE_UNIT tick (fires at second 0 of each minute).
// - Digit bitmaps are loaded only when that digit changes (max 4 small loads
//   per minute, usually 1), and recoloured in place: no per-frame work.
// - The phone is only contacted when data is actually stale for the selected
//   info mode, with a retry throttle.
// - The watch language is read once at start-up and re-checked only when the
//   day changes; drawing just indexes a 7-letter string.
// - Phone connection changes arrive as events (no polling); Quiet Time is
//   read once per minute in the tick that redraws anyway.
// - No seconds, no animation timers, no accelerometer, no health event
//   subscription (steps are read once per minute only in "steps" mode).

#include <pebble.h>

// ---------------------------------------------------------------- layout --
// Must match tools/gen_bitmaps.py
#define HOUR_W 44
#define HOUR_H 150
#define MIN_W 32
#define MIN_H 114
#define AMPM_W 67
#define AMPM_H 26

// The card is full-bleed: the Pebble Time 2's own screen corners round it,
// so there is no drawn frame or corner radius that could clash with them.
#define EDGE_PAD 10  // min. gap between the digits and a screen/obstruction edge
#define HOUR_X 16
#define HOUR_GAP 4
#define MIN_X 116
#define MIN_GAP 3
#define DIGIT_Y 18
#define AMPM_Y (DIGIT_Y + HOUR_H - AMPM_H)
#define DAYS_X 16
#define DAYS_TRACK 1
#define DAYS_PILL_GAP 10  // keeps ~11 px of air before the pill, as in English
#define DAYS_Y 177
#define DAYS_H 32
#define UNDERLINE_Y 204
#define PILL_X 122
#define PILL_Y 180
#define PILL_W 64
#define PILL_H 26
// Antonio Bold 18 draws its digits 3px below the text box top plus the
// font's internal leading; this offset puts the 15px-tall digits at
// y+5..y+19 of the 26px pill (5px above, 6px below = optical centre).
#define PILL_TEXT_DY 2

// -------------------------------------------------------------- settings --
#define SETTINGS_KEY 1
#define DATA_KEY 3       // 2 held sun times from the old phone-side calculation
#define OLD_DATA_KEY 2
#define SETTINGS_VERSION 3  // 3 added grey_offline + quiet_icon (appended)

enum { INFO_SUN = 0, INFO_STEPS = 1, INFO_WEATHER = 2 };
enum { THEME_GREEN, THEME_BLUE, THEME_PURPLE, THEME_TEAL, THEME_RED, THEME_ORANGE,
       THEME_CUSTOM, THEME_COUNT };
// Pebble weather plugin condition_code, as sent by pkjs
enum { WX_SUN, WX_PARTLY, WX_CLOUD, WX_RAIN, WX_SNOW, WX_SLEET, WX_UNKNOWN };
enum { REQ_SUN = 2 };

typedef struct {
  uint8_t version;
  uint8_t theme;
  bool dark;
  uint8_t seed;          // GColor8 argb of the custom seed colour
  uint8_t info;
  // --- version 3 ---
  bool grey_offline;     // greyscale while the phone is disconnected
  bool quiet_icon;       // moon in the top left while Quiet Time is on
} Settings;

typedef struct {
  int16_t temp_c;
  uint8_t wx_code;
  bool has_weather;
  time_t weather_time;
  time_t sun[4];
  uint8_t sun_kinds;     // bit i set: sun[i] is a sunset
  time_t sun_time;
} Data;

static Settings s_settings;
static Data s_data;

// Material 3 colour roles, already snapped to the Pebble 64-colour palette.
typedef struct {
  GColor container;     // primaryContainer   -> card
  GColor on_container;  // onPrimaryContainer -> digits, weekdays
  GColor primary;       // primary            -> info pill (ex-toggle track)
  GColor on_primary;    // onPrimary          -> pill content (ex-toggle knob)
} Theme;

// {container, onContainer, primary, onPrimary} for light and dark modes.
static const uint32_t THEMES[THEME_CUSTOM][2][4] = {
  /* Green  */ {{0xAAFFAA, 0x005500, 0x005500, 0xFFFFFF}, {0x005500, 0xAAFFAA, 0xAAFFAA, 0x005500}},
  /* Blue   */ {{0xAAAAFF, 0x000055, 0x0000AA, 0xFFFFFF}, {0x000055, 0xAAAAFF, 0xAAAAFF, 0x000055}},
  /* Purple */ {{0xFFAAFF, 0x550055, 0x5500AA, 0xFFFFFF}, {0x550055, 0xFFAAFF, 0xFFAAFF, 0x550055}},
  /* Teal   */ {{0xAAFFFF, 0x005555, 0x005555, 0xFFFFFF}, {0x005555, 0xAAFFFF, 0xAAFFFF, 0x005555}},
  /* Red    */ {{0xFFAAAA, 0x550000, 0xAA0000, 0xFFFFFF}, {0x550000, 0xFFAAAA, 0xFFAAAA, 0x550000}},
  /* Orange */ {{0xFFAA55, 0x550000, 0x550000, 0xFFAA55}, {0x550000, 0xFFAA55, 0xFFAA55, 0x550000}},
};

static Theme s_theme;
static bool s_connected = true;  // phone app reachable over Bluetooth
static bool s_quiet;             // Quiet Time active

// Neutral roles used while disconnected; same contrast rules as the themes
// (light 9.0:1 and 7.5:1, dark 9.0:1).
static const uint32_t GREYS[2][4] = {
  {0xAAAAAA, 0x000000, 0x555555, 0xFFFFFF},
  {0x000000, 0xAAAAAA, 0xAAAAAA, 0x000000},
};

// ------------------------------------------------------------------ state --
static Window *s_window;
static Layer *s_canvas;
static GFont s_font_days, s_font_info;

// Colour roles a grey bitmap can be blended between
enum { ROLE_BLACK, ROLE_CONTAINER, ROLE_ON_CONTAINER, ROLE_PRIMARY };

typedef struct {
  GBitmap *bmp;
  int8_t value;      // digit shown, -1 = none
  uint8_t ink[16];   // ink level (0..3) of each original palette entry
  uint8_t n;         // palette entries
  uint8_t bg, fg;    // roles for ink 0 and ink 3
} Slot;

static Slot s_hour[2], s_min[2], s_ampm;
// Anti-aliased capsule for the info pill
static Slot s_pill;
static char s_info_text[12];
static struct tm s_now;
static time_t s_last_request;
static bool s_js_ready;

static const uint32_t HOUR_RES[10] = {
  RESOURCE_ID_IMG_HOUR_0, RESOURCE_ID_IMG_HOUR_1, RESOURCE_ID_IMG_HOUR_2, RESOURCE_ID_IMG_HOUR_3,
  RESOURCE_ID_IMG_HOUR_4, RESOURCE_ID_IMG_HOUR_5, RESOURCE_ID_IMG_HOUR_6, RESOURCE_ID_IMG_HOUR_7,
  RESOURCE_ID_IMG_HOUR_8, RESOURCE_ID_IMG_HOUR_9};
static const uint32_t MIN_RES[10] = {
  RESOURCE_ID_IMG_MIN_0, RESOURCE_ID_IMG_MIN_1, RESOURCE_ID_IMG_MIN_2, RESOURCE_ID_IMG_MIN_3,
  RESOURCE_ID_IMG_MIN_4, RESOURCE_ID_IMG_MIN_5, RESOURCE_ID_IMG_MIN_6, RESOURCE_ID_IMG_MIN_7,
  RESOURCE_ID_IMG_MIN_8, RESOURCE_ID_IMG_MIN_9};

// ----------------------------------------------------------------- colour --
// Approximate relative luminance x10000 for a 2-bit-per-channel colour.
static int32_t prv_lum(GColor c) {
  static const int32_t lin[4] = {0, 908, 4020, 10000};  // sRGB 00,55,AA,FF linearised
  return (2126 * lin[c.r] + 7152 * lin[c.g] + 722 * lin[c.b]) / 10000;
}

// WCAG contrast ratio x100
static int32_t prv_contrast(GColor a, GColor b) {
  int32_t la = prv_lum(a) + 500, lb = prv_lum(b) + 500;
  return la > lb ? la * 100 / lb : lb * 100 / la;
}

static GColor prv_best_on(GColor bg) {
  return prv_contrast(bg, GColorBlack) >= prv_contrast(bg, GColorWhite) ? GColorBlack : GColorWhite;
}

static GColor prv_map(GColor c, const uint8_t m[4]) {
  return (GColor){ .argb = (uint8_t)(0xC0 | (m[c.r] << 4) | (m[c.g] << 2) | m[c.b]) };
}

static void prv_compute_theme(void) {
  if (!s_connected && s_settings.grey_offline) {
    const uint32_t *t = GREYS[s_settings.dark ? 1 : 0];
    s_theme = (Theme){GColorFromHEX(t[0]), GColorFromHEX(t[1]), GColorFromHEX(t[2]), GColorFromHEX(t[3])};
    return;
  }
  if (s_settings.theme < THEME_CUSTOM) {
    const uint32_t *t = THEMES[s_settings.theme][s_settings.dark ? 1 : 0];
    s_theme = (Theme){GColorFromHEX(t[0]), GColorFromHEX(t[1]), GColorFromHEX(t[2]), GColorFromHEX(t[3])};
  } else {
    // Derive tonal roles from one seed: lighter tone, darker tone, seed as mid tone.
    static const uint8_t light[4] = {2, 2, 3, 3};
    static const uint8_t darker[4] = {0, 0, 1, 1};
    GColor seed = (GColor){ .argb = (uint8_t)(s_settings.seed | 0xC0) };
    GColor hi = prv_map(seed, light), lo = prv_map(seed, darker);
    s_theme.container = s_settings.dark ? lo : hi;
    s_theme.on_container = s_settings.dark ? hi : lo;
    s_theme.primary = seed;
    s_theme.on_primary = prv_best_on(seed);
  }
  // Guarantee legibility (>= 4.5:1) whatever the seed was.
  if (prv_contrast(s_theme.container, s_theme.on_container) < 450) {
    s_theme.on_container = prv_best_on(s_theme.container);
  }
  if (prv_contrast(s_theme.primary, s_theme.on_primary) < 450) {
    s_theme.on_primary = prv_best_on(s_theme.primary);
  }
}

// Blend bg->fg by k/3 per 2-bit channel (for the anti-aliased digit edges).
static GColor prv_blend(GColor bg, GColor fg, int k) {
  int r = (bg.r * (3 - k) + fg.r * k + 1) / 3;
  int g = (bg.g * (3 - k) + fg.g * k + 1) / 3;
  int b = (bg.b * (3 - k) + fg.b * k + 1) / 3;
  return (GColor){ .argb = (uint8_t)(0xC0 | (r << 4) | (g << 2) | b) };
}

static GColor prv_role(uint8_t role) {
  switch (role) {
    case ROLE_CONTAINER: return s_theme.container;
    case ROLE_ON_CONTAINER: return s_theme.on_container;
    case ROLE_PRIMARY: return s_theme.primary;
    default: return GColorBlack;
  }
}

static void prv_tint(Slot *s) {
  if (!s->bmp) return;
  GColor *pal = gbitmap_get_palette(s->bmp);
  if (!pal) return;
  GColor bg = prv_role(s->bg), fg = prv_role(s->fg);
  for (int i = 0; i < s->n; i++) {
    pal[i] = prv_blend(bg, fg, s->ink[i]);
  }
}

// ---------------------------------------------------------------- bitmaps --
static void prv_slot_load(Slot *s, uint32_t res, int8_t value) {
  if (s->bmp && s->value == value) return;
  if (s->bmp) gbitmap_destroy(s->bmp);
  s->bmp = gbitmap_create_with_resource(res);
  s->value = value;
  s->n = 0;
  if (!s->bmp) return;
  switch (gbitmap_get_format(s->bmp)) {
    case GBitmapFormat1BitPalette: s->n = 2; break;
    case GBitmapFormat2BitPalette: s->n = 4; break;
    case GBitmapFormat4BitPalette: s->n = 16; break;
    default: s->n = 0; break;
  }
  GColor *pal = gbitmap_get_palette(s->bmp);
  for (int i = 0; i < s->n && pal; i++) {
    // Resources are grey: 0xFF = background (ink 0) ... 0x00 = full ink (3).
    s->ink[i] = 3 - pal[i].r;
  }
  prv_tint(s);
}

static void prv_slot_free(Slot *s) {
  if (s->bmp) gbitmap_destroy(s->bmp);
  s->bmp = NULL;
  s->value = -1;
}

static void prv_tint_all(void) {
  prv_tint(&s_hour[0]); prv_tint(&s_hour[1]);
  prv_tint(&s_min[0]); prv_tint(&s_min[1]);
  prv_tint(&s_ampm);
  prv_tint(&s_pill);
}

static void prv_slot_init(Slot *s, uint8_t bg, uint8_t fg) {
  s->bmp = NULL; s->value = -1; s->bg = bg; s->fg = fg;
}

// ------------------------------------------------------------ persistence --
static void prv_default_settings(void) {
  s_settings = (Settings){
    .version = SETTINGS_VERSION, .theme = THEME_GREEN, .dark = false,
    .seed = GColorIslamicGreenARGB8, .info = INFO_SUN,
    .grey_offline = true, .quiet_icon = true,
  };
}

static void prv_load(void) {
  prv_default_settings();
  if (persist_exists(SETTINGS_KEY)) {
    // Newer fields are appended, so an older record fills the start of the
    // struct and the new fields keep their defaults.
    Settings tmp = s_settings;
    int n = persist_read_data(SETTINGS_KEY, &tmp, sizeof(tmp));
    if (tmp.version == SETTINGS_VERSION && n == (int)sizeof(tmp)) {
      s_settings = tmp;
    } else if (tmp.version == 2 && n >= (int)offsetof(Settings, grey_offline)) {
      tmp.version = SETTINGS_VERSION;
      s_settings = tmp;
    }
  }
  memset(&s_data, 0, sizeof(s_data));
  if (persist_exists(OLD_DATA_KEY)) persist_delete(OLD_DATA_KEY);
  if (persist_exists(DATA_KEY)) persist_read_data(DATA_KEY, &s_data, sizeof(s_data));
}

static void prv_save_settings(void) { persist_write_data(SETTINGS_KEY, &s_settings, sizeof(s_settings)); }
static void prv_save_data(void) { persist_write_data(DATA_KEY, &s_data, sizeof(s_data)); }

// -------------------------------------------------------------- phone I/O --
static void prv_request(uint8_t what) {
  DictionaryIterator *iter;
  if (app_message_outbox_begin(&iter) != APP_MSG_OK) return;
  dict_write_uint8(iter, MESSAGE_KEY_REQUEST, what);
  if (app_message_outbox_send() == APP_MSG_OK) s_last_request = time(NULL);
}

static int prv_next_sun(time_t now) {
  for (int i = 0; i < 4; i++) {
    if (s_data.sun[i] > now) return i;
  }
  return -1;
}

// Decide whether the selected info mode needs fresh data from the phone.
static void prv_check_data(bool force) {
  if (!s_js_ready) return;
  time_t now = time(NULL);
  if (!force && now - s_last_request < 10 * 60) return;  // retry throttle
  // Weather needs no requests: pkjs subscribes to the Pebble app's weather
  // source while the weather mode is selected, and pushes each change.
  if (s_settings.info == INFO_SUN) {
    // Refresh when we run out of future events, or twice a day to follow travel.
    if (prv_next_sun(now) < 0 || now - s_data.sun_time >= 12 * 60 * 60) {
      prv_request(REQ_SUN);
    }
  }
}

// --------------------------------------------------------------- language --
// Weekday initials (Monday first) and decimal mark per watch language.
// Antonio covers A-Z only in the weekday font, so every set is plain ASCII.
typedef struct { char code[3]; char days[8]; char dec; } Lang;
static const Lang LANGS[] = {
  {"nl", "MDWDVZZ", ','},  // maandag dinsdag woensdag donderdag vrijdag zaterdag zondag
  {"de", "MDMDFSS", ','},  // Montag Dienstag Mittwoch Donnerstag Freitag Samstag Sonntag
  {"fr", "LMMJVSD", ','},  // lundi mardi mercredi jeudi vendredi samedi dimanche
  {"es", "LMXJVSD", ','},  // lunes martes miércoles jueves viernes sábado domingo
  {"it", "LMMGVSD", ','},  // lunedì martedì mercoledì giovedì venerdì sabato domenica
  {"pt", "STQQSSD", ','},  // segunda terça quarta quinta sexta sábado domingo
  {"sv", "MTOTFLS", ','},  // måndag tisdag onsdag torsdag fredag lördag söndag
  {"da", "MTOTFLS", ','},  // mandag tirsdag onsdag torsdag fredag lørdag søndag
  {"nb", "MTOTFLS", ','},  // Norwegian (Bokmål / Nynorsk / generic)
  {"nn", "MTOTFLS", ','},
  {"no", "MTOTFLS", ','},
  {"fi", "MTKTPLS", ','},  // maanantai tiistai keskiviikko torstai perjantai lauantai sunnuntai
};
static const Lang LANG_EN = {"en", "MTWTFSS", '.'};
static const Lang *s_lang = &LANG_EN;
// Weekday row layout, measured once per language (not per frame).
static int8_t s_day_w[7];
static int16_t s_days_x0 = DAYS_X;
static int8_t s_days_track = DAYS_TRACK;
static bool s_days_dirty = true;

static void prv_apply_locale(void) {
  const char *loc = i18n_get_system_locale();  // e.g. "nl_NL"
  const Lang *lang = &LANG_EN;
  for (size_t i = 0; loc && i < ARRAY_LENGTH(LANGS); i++) {
    if (strncmp(loc, LANGS[i].code, 2) == 0) { lang = &LANGS[i]; break; }
  }
  if (lang != s_lang) { s_lang = lang; s_days_dirty = true; }
}

// Fit the row between the left edge and the pill: keep it aligned with the
// hour digits when it fits, otherwise start further left, then close up.
static void prv_layout_days(void) {
  int total = 0;
  for (int i = 0; i < 7; i++) {
    char day[2] = { s_lang->days[i], 0 };
    s_day_w[i] = graphics_text_layout_get_content_size(day, s_font_days,
        GRect(0, 0, 40, DAYS_H), GTextOverflowModeFill, GTextAlignmentLeft).w;
    total += s_day_w[i];
  }
  const int right = PILL_X - DAYS_PILL_GAP;
  s_days_track = DAYS_TRACK;
  s_days_x0 = DAYS_X;
  if (s_days_x0 + total + 6 * s_days_track > right) {
    s_days_x0 = right - total - 6 * s_days_track;
    if (s_days_x0 < EDGE_PAD) {
      s_days_x0 = EDGE_PAD;
      // Eat a little of the gap before closing up the letters.
      if (s_days_x0 + total + 6 * s_days_track > right + 4) s_days_track = 0;
    }
  }
  s_days_dirty = false;
}

// ----------------------------------------------------------------- update --
static void prv_format_clock(char *buf, size_t n, time_t t) {
  struct tm *lt = localtime(&t);
  if (clock_is_24h_style()) {
    strftime(buf, n, "%H:%M", lt);
  } else {
    int h = lt->tm_hour % 12;
    snprintf(buf, n, "%d:%02d", h ? h : 12, lt->tm_min);
  }
}

static void prv_update_info(void) {
  time_t now = time(NULL);
  switch (s_settings.info) {
    case INFO_SUN: {
      int i = prv_next_sun(now);
      if (i >= 0) prv_format_clock(s_info_text, sizeof(s_info_text), s_data.sun[i]);
      else snprintf(s_info_text, sizeof(s_info_text), "--:--");
      break;
    }
    case INFO_STEPS: {
      time_t start = time_start_of_today();
      HealthServiceAccessibilityMask m =
          health_service_metric_accessible(HealthMetricStepCount, start, now);
      if (m & HealthServiceAccessibilityMaskAvailable) {
        int steps = (int)health_service_sum_today(HealthMetricStepCount);
        if (steps >= 10000) {
          snprintf(s_info_text, sizeof(s_info_text), "%d%c%dk", steps / 1000, s_lang->dec, (steps % 1000) / 100);
        } else {
          snprintf(s_info_text, sizeof(s_info_text), "%d", steps);
        }
      } else {
        snprintf(s_info_text, sizeof(s_info_text), "--");  // health off or not allowed
      }
      break;
    }
    case INFO_WEATHER: {
      if (s_data.has_weather) {
        int t = s_data.temp_c;  // already in the user's units (Pebble app setting)
        snprintf(s_info_text, sizeof(s_info_text), "%d°", t);
      } else {
        snprintf(s_info_text, sizeof(s_info_text), "--°");
      }
      break;
    }
  }
}

static void prv_update_time(struct tm *t) {
  s_now = *t;
  int hour = t->tm_hour;
  bool h24 = clock_is_24h_style();
  if (!h24) {
    hour %= 12;
    if (hour == 0) hour = 12;
  }
  prv_slot_load(&s_hour[0], HOUR_RES[hour / 10], hour / 10);
  prv_slot_load(&s_hour[1], HOUR_RES[hour % 10], hour % 10);
  prv_slot_load(&s_min[0], MIN_RES[t->tm_min / 10], t->tm_min / 10);
  prv_slot_load(&s_min[1], MIN_RES[t->tm_min % 10], t->tm_min % 10);
  if (h24) {
    prv_slot_free(&s_ampm);
  } else {
    bool pm = t->tm_hour >= 12;
    prv_slot_load(&s_ampm, pm ? RESOURCE_ID_IMG_LABEL_PM : RESOURCE_ID_IMG_LABEL_AM, pm);
  }
  prv_update_info();
}

// ------------------------------------------------------------------ drawing --
static void prv_draw_slot(GContext *ctx, Slot *s, GRect r) {
  if (s->bmp) graphics_draw_bitmap_in_rect(ctx, s->bmp, r);
}

static void prv_draw_rays(GContext *ctx, GPoint c, int r0, int r1, int from, int to) {
  for (int a = from; a <= to; a += 45) {
    int32_t ang = DEG_TO_TRIGANGLE(a);
    int sx = sin_lookup(ang), cy = -cos_lookup(ang);
    graphics_draw_line(ctx,
      GPoint(c.x + sx * r0 / TRIG_MAX_RATIO, c.y + cy * r0 / TRIG_MAX_RATIO),
      GPoint(c.x + sx * r1 / TRIG_MAX_RATIO, c.y + cy * r1 / TRIG_MAX_RATIO));
  }
}

static void prv_draw_cloud(GContext *ctx, int x, int y) {
  graphics_fill_circle(ctx, GPoint(x + 5, y + 7), 4);
  graphics_fill_circle(ctx, GPoint(x + 9, y + 5), 5);
  graphics_fill_rect(ctx, GRect(x + 1, y + 7, 14, 4), 2, GCornersAll);
}

// 16x16 icon at (x, y) in the pill's onPrimary colour
static void prv_draw_icon(GContext *ctx, int x, int y) {
  GColor fg = s_theme.on_primary, bg = s_theme.primary;
  graphics_context_set_fill_color(ctx, fg);
  graphics_context_set_stroke_color(ctx, fg);
  graphics_context_set_stroke_width(ctx, 1);
  switch (s_settings.info) {
    case INFO_SUN: {
      int i = prv_next_sun(time(NULL));
      bool set = i >= 0 && (s_data.sun_kinds & (1 << i));
      GPoint c = GPoint(x + 7, y + 11);
      graphics_fill_circle(ctx, c, 4);
      graphics_context_set_fill_color(ctx, bg);
      graphics_fill_rect(ctx, GRect(x, y + 12, 16, 5), 0, GCornerNone);
      graphics_context_set_fill_color(ctx, fg);
      graphics_fill_rect(ctx, GRect(x, y + 12, 15, 2), 0, GCornerNone);  // horizon
      prv_draw_rays(ctx, c, 6, 8, -90, 90);
      // small up/down arrow in the top-right corner
      int ax = x + 13, ay = y + 2;
      if (set) {
        graphics_draw_line(ctx, GPoint(ax, ay), GPoint(ax, ay + 5));
        graphics_draw_line(ctx, GPoint(ax - 2, ay + 3), GPoint(ax, ay + 5));
        graphics_draw_line(ctx, GPoint(ax + 2, ay + 3), GPoint(ax, ay + 5));
      } else {
        graphics_draw_line(ctx, GPoint(ax, ay), GPoint(ax, ay + 5));
        graphics_draw_line(ctx, GPoint(ax - 2, ay + 2), GPoint(ax, ay));
        graphics_draw_line(ctx, GPoint(ax + 2, ay + 2), GPoint(ax, ay));
      }
      break;
    }
    case INFO_STEPS:
      // two footprints
      graphics_fill_rect(ctx, GRect(x + 2, y + 2, 5, 8), 2, GCornersAll);
      graphics_fill_rect(ctx, GRect(x + 3, y + 11, 4, 3), 1, GCornersAll);
      graphics_fill_rect(ctx, GRect(x + 9, y + 0, 5, 8), 2, GCornersAll);
      graphics_fill_rect(ctx, GRect(x + 9, y + 9, 4, 3), 1, GCornersAll);
      break;
    case INFO_WEATHER: {
      uint8_t code = s_data.has_weather ? s_data.wx_code : WX_UNKNOWN;
      if (code == WX_SUN) {
        GPoint c = GPoint(x + 8, y + 8);
        graphics_fill_circle(ctx, c, 4);
        prv_draw_rays(ctx, c, 6, 8, 0, 315);
      } else if (code == WX_PARTLY) {
        GPoint c = GPoint(x + 10, y + 5);
        graphics_fill_circle(ctx, c, 3);
        prv_draw_rays(ctx, c, 5, 6, -45, 135);
        graphics_context_set_fill_color(ctx, bg);  // cut-out ring between sun and cloud
        graphics_fill_circle(ctx, GPoint(x + 5, y + 9), 5);
        graphics_fill_rect(ctx, GRect(x, y + 9, 14, 6), 3, GCornersAll);
        graphics_context_set_fill_color(ctx, fg);
        prv_draw_cloud(ctx, x - 1, y + 3);
      } else {
        prv_draw_cloud(ctx, x, y + (code == WX_CLOUD || code == WX_UNKNOWN ? 2 : 0));
        if (code == WX_RAIN || code == WX_SLEET) {
          for (int k = 0; k < 3; k += (code == WX_SLEET ? 2 : 1)) {
            graphics_draw_line(ctx, GPoint(x + 4 + k * 4, y + 12), GPoint(x + 3 + k * 4, y + 15));
          }
        }
        if (code == WX_SNOW || code == WX_SLEET) {
          for (int k = (code == WX_SLEET ? 1 : 0); k < 3; k += (code == WX_SLEET ? 2 : 1)) {
            graphics_fill_rect(ctx, GRect(x + 3 + k * 4, y + 13 + (k & 1), 2, 2), 0, GCornerNone);
          }
        }
      }
      break;
    }
  }
}

// Quiet Time: a small crescent moon in the top left, above the hours.
#define QUIET_X (EDGE_PAD + 5)  // left edge on the 10 px screen margin
#define QUIET_Y 9
static void prv_draw_quiet(GContext *ctx, int dy) {
  GPoint c = GPoint(QUIET_X, QUIET_Y + dy);
  graphics_context_set_fill_color(ctx, s_theme.on_container);
  graphics_fill_circle(ctx, c, 5);
  graphics_context_set_fill_color(ctx, s_theme.container);
  graphics_fill_circle(ctx, GPoint(c.x + 3, c.y - 2), 4);
}

static void prv_canvas_update(Layer *layer, GContext *ctx) {
  GRect b = layer_get_bounds(layer);
  // Timeline Quick View covers the bottom of the screen: lift the digits
  // above it and drop the bottom row.
  GRect ub = layer_get_unobstructed_bounds(layer);
  bool compact = ub.size.h < b.size.h;
  int dy = 0;
  if (compact) {
    int bottom = ub.origin.y + ub.size.h - EDGE_PAD;
    dy = bottom - (DIGIT_Y + HOUR_H);
    if (dy > 0) dy = 0;
    if (DIGIT_Y + dy < EDGE_PAD) dy = EDGE_PAD - DIGIT_Y;
  }
  graphics_context_set_antialiased(ctx, true);
  graphics_context_set_compositing_mode(ctx, GCompOpAssign);

  // Full-bleed card: the whole screen is the primaryContainer surface.
  graphics_context_set_fill_color(ctx, s_theme.container);
  graphics_fill_rect(ctx, b, 0, GCornerNone);

  // Quiet Time icon; skipped when Quick View has pushed the digits up to it
  if (s_quiet && s_settings.quiet_icon && dy == 0) prv_draw_quiet(ctx, 0);

  // Digits
  prv_draw_slot(ctx, &s_hour[0], GRect(HOUR_X, DIGIT_Y + dy, HOUR_W, HOUR_H));
  prv_draw_slot(ctx, &s_hour[1], GRect(HOUR_X + HOUR_W + HOUR_GAP, DIGIT_Y + dy, HOUR_W, HOUR_H));
  prv_draw_slot(ctx, &s_min[0], GRect(MIN_X, DIGIT_Y + dy, MIN_W, MIN_H));
  prv_draw_slot(ctx, &s_min[1], GRect(MIN_X + MIN_W + MIN_GAP, DIGIT_Y + dy, MIN_W, MIN_H));
  prv_draw_slot(ctx, &s_ampm, GRect(MIN_X, AMPM_Y + dy, AMPM_W, AMPM_H));

  if (compact) return;

  // Weekdays, Monday first; today underlined
  int today = (s_now.tm_wday + 6) % 7;
  graphics_context_set_text_color(ctx, s_theme.on_container);
  graphics_context_set_fill_color(ctx, s_theme.on_container);
  // Proportional spacing like a set word ("MTWTFSS"), 1px tracking.
  if (s_days_dirty) prv_layout_days();
  int x = s_days_x0;
  for (int i = 0; i < 7; i++) {
    char day[2] = { s_lang->days[i], 0 };
    GSize sz = GSize(s_day_w[i], DAYS_H);
    graphics_draw_text(ctx, day, s_font_days, GRect(x, DAYS_Y, sz.w + 2, DAYS_H),
                       GTextOverflowModeFill, GTextAlignmentLeft, NULL);
    if (i == today) {
      graphics_fill_rect(ctx, GRect(x, UNDERLINE_Y, sz.w, 2), 0, GCornerNone);
    }
    x += sz.w + s_days_track;
  }

  // Info pill (replaces the alarm toggle): primary track, onPrimary content
  // Pre-rendered capsule (exact semicircular ends, anti-aliased)
  prv_draw_slot(ctx, &s_pill, GRect(PILL_X, PILL_Y, PILL_W, PILL_H));
  GSize ts = graphics_text_layout_get_content_size(s_info_text, s_font_info,
      GRect(0, 0, PILL_W, PILL_H), GTextOverflowModeFill, GTextAlignmentLeft);
  int content_w = 16 + 3 + ts.w;
  int cx = PILL_X + (PILL_W - content_w) / 2;
  prv_draw_icon(ctx, cx, PILL_Y + 5);
  graphics_context_set_text_color(ctx, s_theme.on_primary);
  graphics_draw_text(ctx, s_info_text, s_font_info, GRect(cx + 19, PILL_Y + PILL_TEXT_DY, ts.w + 2, PILL_H),
                     GTextOverflowModeFill, GTextAlignmentLeft, NULL);
}

// ---------------------------------------------------------------- events --
static void prv_tick(struct tm *t, TimeUnits changed) {
  // Cheap once-a-day check in case the watch language was changed.
  if (changed & DAY_UNIT) prv_apply_locale();
  s_quiet = quiet_time_is_active();
  prv_update_time(t);
  layer_mark_dirty(s_canvas);
  prv_check_data(false);
}

static void prv_apply(void) {
  prv_compute_theme();
  prv_tint_all();
  prv_update_info();
  layer_mark_dirty(s_canvas);
}

static void prv_inbox(DictionaryIterator *it, void *ctx) {
  bool settings = false, data = false;
  Tuple *t;

  if ((t = dict_find(it, MESSAGE_KEY_THEME))) {
    s_settings.theme = t->value->int32 < THEME_COUNT ? t->value->int32 : THEME_GREEN; settings = true;
  }
  if ((t = dict_find(it, MESSAGE_KEY_DARK))) { s_settings.dark = t->value->int32 != 0; settings = true; }
  if ((t = dict_find(it, MESSAGE_KEY_SEED))) {
    s_settings.seed = GColorFromHEX(t->value->int32).argb; settings = true;
  }
  if ((t = dict_find(it, MESSAGE_KEY_INFO))) { s_settings.info = t->value->int32 % 3; settings = true; }
  if ((t = dict_find(it, MESSAGE_KEY_GREY_OFFLINE))) { s_settings.grey_offline = t->value->int32 != 0; settings = true; }
  if ((t = dict_find(it, MESSAGE_KEY_QUIET_ICON))) { s_settings.quiet_icon = t->value->int32 != 0; settings = true; }

  if ((t = dict_find(it, MESSAGE_KEY_TEMP))) {
    s_data.temp_c = t->value->int32;
    Tuple *c = dict_find(it, MESSAGE_KEY_WX_CODE);
    s_data.wx_code = c && c->value->int32 <= WX_UNKNOWN ? c->value->int32 : WX_UNKNOWN;
    s_data.has_weather = true;
    s_data.weather_time = time(NULL);
    data = true;
  }
  if ((t = dict_find(it, MESSAGE_KEY_SUN_KINDS))) {
    const uint32_t keys[4] = {MESSAGE_KEY_SUN0, MESSAGE_KEY_SUN1, MESSAGE_KEY_SUN2, MESSAGE_KEY_SUN3};
    s_data.sun_kinds = t->value->int32;
    for (int i = 0; i < 4; i++) {
      Tuple *s = dict_find(it, keys[i]);
      s_data.sun[i] = s ? (time_t)s->value->int32 : 0;
    }
    s_data.sun_time = time(NULL);
    data = true;
  }

  bool ready = dict_find(it, MESSAGE_KEY_JS_READY) != NULL;
  if (ready) s_js_ready = true;

  if (settings) prv_save_settings();
  if (data) prv_save_data();
  if (settings || data) prv_apply();
  if (settings || ready) prv_check_data(true);
}

// Event from the system when the phone connects or disconnects.
static void prv_connection(bool connected) {
  if (connected == s_connected) return;
  s_connected = connected;
  if (s_settings.grey_offline) prv_apply();
}

// ---------------------------------------------------------------- window --
static void prv_unobstructed_change(AnimationProgress progress, void *ctx) {
  layer_mark_dirty(s_canvas);  // only while Quick View slides in/out
}

static void prv_window_load(Window *w) {
  Layer *root = window_get_root_layer(w);
  s_canvas = layer_create(layer_get_bounds(root));
  layer_set_update_proc(s_canvas, prv_canvas_update);
  layer_add_child(root, s_canvas);

  s_font_days = fonts_load_custom_font(resource_get_handle(RESOURCE_ID_FONT_ANTONIO_BOLD_26));
  s_font_info = fonts_load_custom_font(resource_get_handle(RESOURCE_ID_FONT_ANTONIO_BOLD_18));

  for (int i = 0; i < 2; i++) {
    prv_slot_init(&s_hour[i], ROLE_CONTAINER, ROLE_ON_CONTAINER);
    prv_slot_init(&s_min[i], ROLE_CONTAINER, ROLE_ON_CONTAINER);
  }
  prv_slot_init(&s_ampm, ROLE_CONTAINER, ROLE_ON_CONTAINER);
  prv_slot_init(&s_pill, ROLE_CONTAINER, ROLE_PRIMARY);

  prv_compute_theme();
  // The pill is loaded once and only re-tinted on theme changes.
  prv_slot_load(&s_pill, RESOURCE_ID_IMG_PILL, 0);
  s_quiet = quiet_time_is_active();
  time_t now = time(NULL);
  prv_update_time(localtime(&now));
}

static void prv_window_unload(Window *w) {
  for (int i = 0; i < 2; i++) { prv_slot_free(&s_hour[i]); prv_slot_free(&s_min[i]); }
  prv_slot_free(&s_ampm);
  prv_slot_free(&s_pill);
  fonts_unload_custom_font(s_font_days);
  fonts_unload_custom_font(s_font_info);
  layer_destroy(s_canvas);
}

static void prv_init(void) {
  prv_apply_locale();
  prv_load();
  s_connected = connection_service_peek_pebble_app_connection();
  s_window = window_create();
  window_set_window_handlers(s_window, (WindowHandlers){
    .load = prv_window_load, .unload = prv_window_unload,
  });
  window_stack_push(s_window, false);

  tick_timer_service_subscribe(MINUTE_UNIT, prv_tick);
  unobstructed_area_service_subscribe((UnobstructedAreaHandlers){ .change = prv_unobstructed_change }, NULL);
  connection_service_subscribe((ConnectionHandlers){ .pebble_app_connection_handler = prv_connection });

  app_message_register_inbox_received(prv_inbox);
  app_message_open(256, 32);
}

static void prv_deinit(void) {
  tick_timer_service_unsubscribe();
  unobstructed_area_service_unsubscribe();
  connection_service_unsubscribe();
  app_message_deregister_callbacks();
  window_destroy(s_window);
}

int main(void) {
  prv_init();
  app_event_loop();
  prv_deinit();
}
