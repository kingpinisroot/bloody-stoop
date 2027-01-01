#include <cairo.h>
#include <errno.h>
#include <math.h>
#include <pango/pangocairo.h>
#include <stdint.h>
#include <stdlib.h>

// The floating orb: stoop's six-lobed cloud with its glass rim, icon and status
// pill (ui/src/orb.rs), in blood red and dripping. One still picture per mood:
// nothing here moves, so it never holds up a screenshot.

enum { OFFLINE, IDLE, LISTENING, THINKING, ACTING, ASKING, PAUSED, SPEAKING, LOCKED, MOODS };

typedef struct { double r, g, b; } Ink;

static const Ink WHITE = {1, 1, 1}, CREAM = {1, 0.93, 0.94}, NIGHT = {0.10, 0.02, 0.035};

static const struct { Ink top, bottom; const char *label; } LOOKS[MOODS] = {
    [OFFLINE] = {{0.55, 0.45, 0.47}, {0.25, 0.16, 0.18}, NULL},
    [IDLE] = {{0.96, 0.24, 0.30}, {0.40, 0.01, 0.05}, NULL},
    [LISTENING] = {{1.00, 0.44, 0.48}, {0.62, 0.03, 0.09}, "Listening"},
    [THINKING] = {{0.86, 0.16, 0.25}, {0.33, 0.01, 0.06}, "Thinking"},
    [ACTING] = {{1.00, 0.33, 0.38}, {0.52, 0.02, 0.07}, "Working"},
    [ASKING] = {{1.00, 0.76, 0.36}, {0.62, 0.30, 0.04}, "Confirm"},
    [PAUSED] = {{0.66, 0.48, 0.51}, {0.33, 0.08, 0.12}, "Paused"},
    [SPEAKING] = {{1.00, 0.44, 0.48}, {0.62, 0.03, 0.09}, "Speaking"},
    [LOCKED] = {{0.74, 0.10, 0.13}, {0.20, 0.00, 0.02}, NULL},
};

static void ink(cairo_t *cr, Ink c, double a) { cairo_set_source_rgba(cr, c.r, c.g, c.b, a); }

static void cloud(cairo_t *cr, double radius, double y) {
    cairo_new_path(cr);
    for (int i = 0; i < 96; i++) {
        double t = 2 * M_PI * i / 96, wave = cos(6 * (t - 0.16));
        double r = radius * (1 + 0.064 * wave - 0.014 * (2 * wave * wave - 1));
        cairo_line_to(cr, cos(t) * r, y + sin(t) * r);
    }
    cairo_close_path(cr);
}

// Runs out of an edge at `y`, thins and ends in a heavy drop.
static void drip(cairo_t *cr, double x, double y, double len, double w) {
    double r = w * 0.78, neck = w * 0.42, end = y + len - r;
    cairo_new_path(cr);
    cairo_move_to(cr, x - w * 1.7, y - 1);
    cairo_curve_to(cr, x - w * 0.8, y, x - neck, y + w * 0.5, x - neck, y + w * 1.5);
    cairo_curve_to(cr, x - neck, end - r * 1.5, x - r, end - r, x - r, end);
    cairo_arc_negative(cr, x, end, r, M_PI, 0);
    cairo_curve_to(cr, x + r, end - r, x + neck, end - r * 1.5, x + neck, y + w * 1.5);
    cairo_curve_to(cr, x + neck, y + w * 0.5, x + w * 0.8, y, x + w * 1.7, y - 1);
    cairo_close_path(cr);
}

static void drop(cairo_t *cr, double x, double y, double r) {
    cairo_new_path(cr);
    cairo_move_to(cr, x, y - r * 2.1);
    cairo_curve_to(cr, x + r * 0.3, y - r * 1.2, x + r, y - r * 0.6, x + r, y);
    cairo_arc(cr, x, y, r, 0, M_PI);
    cairo_curve_to(cr, x - r, y - r * 0.6, x - r * 0.3, y - r * 1.2, x, y - r * 2.1);
    cairo_close_path(cr);
}

static void gleam(cairo_t *cr, double x, double y, double r) {
    cairo_new_path(cr);
    cairo_arc(cr, x - r * 0.3, y, r * 0.28, 0, 2 * M_PI);
    ink(cr, WHITE, 0.55);
    cairo_fill(cr);
}

static void bleed(cairo_t *cr, const double (*runs)[4], int count, Ink dark) {
    for (int i = 0; i < count; i++) {
        double x = runs[i][0], y = runs[i][1], len = runs[i][2], w = runs[i][3];
        cairo_pattern_t *flow = cairo_pattern_create_linear(0, y, 0, y + len);
        cairo_pattern_add_color_stop_rgba(flow, 0, dark.r, dark.g, dark.b, 1);
        cairo_pattern_add_color_stop_rgba(flow, 1, fmin(dark.r * 1.45, 1), dark.g * 1.2, dark.b * 1.2, 1);
        drip(cr, x, y, len, w);
        cairo_set_source(cr, flow);
        cairo_fill_preserve(cr);
        cairo_set_line_width(cr, 0.6);
        ink(cr, NIGHT, 0.35);
        cairo_stroke(cr);
        cairo_pattern_destroy(flow);
        gleam(cr, x, y + len - w * 0.9, w * 0.78);
    }
}

// In a 24 x 24 grid, as with Lucide.
static void icon(cairo_t *cr, int mood, Ink c) {
    cairo_save(cr);
    cairo_scale(cr, 25.0 / 24, 25.0 / 24);
    cairo_translate(cr, -12, -12);
    cairo_set_line_width(cr, 2);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    cairo_set_line_join(cr, CAIRO_LINE_JOIN_ROUND);
    cairo_new_path(cr);
    ink(cr, c, 1);
    switch (mood) {
    case THINKING:
        for (int i = 0; i < 3; i++) {
            cairo_arc(cr, 5 + 7 * i, 12, 2.2, 0, 2 * M_PI);
            cairo_fill(cr);
        }
        break;
    case ASKING:
        cairo_arc(cr, 12, 8, 4, -170 * M_PI / 180, 60 * M_PI / 180);
        cairo_line_to(cr, 12, 13.2);
        cairo_line_to(cr, 12, 15);
        cairo_stroke(cr);
        cairo_arc(cr, 12, 19.5, 1.5, 0, 2 * M_PI);
        cairo_fill(cr);
        break;
    case PAUSED:
        cairo_set_line_width(cr, 4);
        cairo_move_to(cr, 8, 7), cairo_line_to(cr, 8, 17);
        cairo_move_to(cr, 16, 7), cairo_line_to(cr, 16, 17);
        cairo_stroke(cr);
        break;
    case SPEAKING:
        for (int i = 0; i < 5; i++) {
            static const double half[] = {2, 6, 9, 6, 2};
            cairo_move_to(cr, 4 + 4 * i, 12 - half[i]);
            cairo_line_to(cr, 4 + 4 * i, 12 + half[i]);
        }
        cairo_stroke(cr);
        break;
    case LOCKED:
        cairo_rectangle(cr, 5, 11, 14, 9);
        cairo_fill_preserve(cr);
        cairo_stroke(cr);
        cairo_move_to(cr, 7.5, 11), cairo_line_to(cr, 7.5, 7.5);
        cairo_arc(cr, 12, 7.5, 4.5, M_PI, 0);
        cairo_line_to(cr, 16.5, 11);
        cairo_stroke(cr);
        break;
    default:
        cairo_move_to(cr, 5, 3);
        cairo_line_to(cr, 19.5, 11), cairo_line_to(cr, 12.6, 12.9), cairo_line_to(cr, 9.2, 19.5);
        cairo_close_path(cr);
        cairo_fill_preserve(cr);
        cairo_stroke(cr);
    }
    cairo_restore(cr);
}

static void pill_shape(cairo_t *cr, double grow) {
    double w = 59 + grow, r = 18 + grow;
    cairo_new_path(cr);
    cairo_arc(cr, w - r, 52, r, -M_PI / 2, M_PI / 2);
    cairo_arc(cr, r - w, 52, r, M_PI / 2, 3 * M_PI / 2);
    cairo_close_path(cr);
}

// Same places as orb_hit_area_rects in orbhost.blood: the stop is at (41, 52), radius 13.
static void pill(cairo_t *cr, const char *label) {
    static const double runs[][4] = {{-38, 69, 10, 3.2}, {-22, 69, 7, 2.4}, {8, 69, 11, 3.4}};
    for (int i = 1; i < 7; i++) {
        pill_shape(cr, i * 0.8);
        ink(cr, NIGHT, 0.06);
        cairo_fill(cr);
    }
    bleed(cr, runs, 3, (Ink){0.40, 0.02, 0.06});
    pill_shape(cr, 0);
    ink(cr, (Ink){0.17, 0.04, 0.06}, 1);
    cairo_fill_preserve(cr);
    cairo_set_line_width(cr, 1.4);
    ink(cr, (Ink){0.78, 0.10, 0.17}, 1);
    cairo_stroke(cr);

    PangoLayout *layout = pango_cairo_create_layout(cr);
    PangoFontDescription *font = pango_font_description_from_string("Adwaita Sans, Sans Medium");
    pango_font_description_set_absolute_size(font, 14 * PANGO_SCALE);
    pango_layout_set_font_description(layout, font);
    pango_font_description_free(font);
    pango_layout_set_text(layout, label, -1);
    int w, h;
    pango_layout_get_pixel_size(layout, &w, &h);
    cairo_move_to(cr, -14 - w / 2.0, 52 - h / 2.0);
    ink(cr, CREAM, 1);
    pango_cairo_show_layout(cr, layout);
    g_object_unref(layout);

    cairo_new_path(cr);
    cairo_arc(cr, 41, 52, 13, 0, 2 * M_PI);
    ink(cr, (Ink){0.86, 0.10, 0.15}, 1);
    cairo_fill(cr);
    cairo_rectangle(cr, 36.5, 47.5, 9, 9);
    ink(cr, WHITE, 1);
    cairo_fill(cr);
}

// Straight RGBA, `size` x `size`, the orb in the middle.
int32_t bs_orb_render(uint32_t size, int32_t mood, double level, uint8_t *out, size_t len) {
    if (out == NULL || size < 64 || size > 512 || mood < 0 || mood >= MOODS || len < (size_t)size * size * 4) {
        return -EINVAL;
    }
    cairo_surface_t *surface = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, (int)size, (int)size);
    cairo_t *cr = cairo_create(surface);
    cairo_translate(cr, size / 2.0, size / 2.0);
    Ink top = LOOKS[mood].top, bottom = LOOKS[mood].bottom;
    double radius = 32 + 3 * fmin(fmax(level, 0), 1);

    for (int i = 0; i < 10; i++) {
        cloud(cr, radius + i, 3);
        ink(cr, NIGHT, 0.045);
        cairo_fill(cr);
    }
    if (mood != OFFLINE && LOOKS[mood].label == NULL) {
        static const double runs[][4] = {{-19, 25, 20, 3.6}, {-7, 31, 33, 4.4}, {6, 31, 12, 2.8}, {17, 26, 25, 3.8}};
        bleed(cr, runs, 4, bottom);
        drop(cr, -7, 74, 2.8);
        ink(cr, (Ink){fmin(bottom.r * 1.45, 1), bottom.g, bottom.b}, 1);
        cairo_fill(cr);
    }

    cloud(cr, radius, 0);
    cairo_pattern_t *body = cairo_pattern_create_linear(-7, -30, 7, 30);
    cairo_pattern_add_color_stop_rgb(body, 0, top.r, top.g, top.b);
    cairo_pattern_add_color_stop_rgb(body, 1, bottom.r, bottom.g, bottom.b);
    cairo_set_source(cr, body);
    cairo_fill_preserve(cr);
    cairo_pattern_destroy(body);
    cairo_save(cr);
    cairo_clip(cr);
    for (int i = 0; i < 10; i++) {
        cloud(cr, radius - i * 0.53, 0);
        cairo_set_line_width(cr, 2 + i);
        ink(cr, WHITE, 0.07 - i * 0.006);
        cairo_stroke(cr);
    }
    cairo_pattern_t *shine = cairo_pattern_create_radial(-11, -16, 1, -11, -16, 20);
    cairo_pattern_add_color_stop_rgba(shine, 0, 1, 1, 1, 0.42);
    cairo_pattern_add_color_stop_rgba(shine, 1, 1, 1, 1, 0);
    cairo_set_source(cr, shine);
    cairo_paint(cr);
    cairo_pattern_destroy(shine);
    cairo_restore(cr);
    cloud(cr, radius, 0);
    cairo_set_line_width(cr, 1.5);
    ink(cr, CREAM, 0.85);
    cairo_stroke(cr);
    icon(cr, mood, mood == ASKING ? NIGHT : WHITE);
    if (LOOKS[mood].label != NULL) pill(cr, LOOKS[mood].label);

    int32_t status = cairo_status(cr) == CAIRO_STATUS_SUCCESS ? 0 : -EIO;
    cairo_surface_flush(surface);
    const uint8_t *data = cairo_image_surface_get_data(surface);
    int stride = cairo_image_surface_get_stride(surface);
    for (uint32_t y = 0; status == 0 && y < size; y++) {
        const uint32_t *row = (const uint32_t *)(const void *)(data + (size_t)y * (size_t)stride);
        for (uint32_t x = 0; x < size; x++) {
            uint32_t p = row[x], a = p >> 24;
            uint8_t *to = out + ((size_t)y * size + x) * 4;
            for (int c = 0; c < 3; c++) {
                uint32_t v = (p >> (16 - 8 * c)) & 255;
                to[c] = a == 0 ? 0 : (uint8_t)((v * 255 + a / 2) / a);
            }
            to[3] = (uint8_t)a;
        }
    }
    cairo_destroy(cr);
    cairo_surface_destroy(surface);
    return status;
}
