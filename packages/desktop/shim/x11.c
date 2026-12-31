#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/cursorfont.h>
#include <X11/extensions/Xrandr.h>
#include <X11/extensions/shape.h>
#include <cairo.h>
#include <pango/pangocairo.h>
#include <errno.h>
#include <poll.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Mechanical X11 helpers for the floating orb and click marker.
// All geometry, timing, and state live in packages/desktop/src/orbhost.blood.

typedef struct {
    Display *dpy;
    int screen;
    Window root;
    Visual *argb_visual;
    Colormap argb_cmap;
    int argb_depth;
} X11Handle;

int32_t bs_x11_ping(void) {
    return X_PROTOCOL;
}

uint64_t bs_x11_connect(void) {
    Display *dpy = XOpenDisplay(NULL);
    if (dpy == NULL) {
        return 0;
    }
    X11Handle *h = (X11Handle *)calloc(1, sizeof(X11Handle));
    if (h == NULL) {
        XCloseDisplay(dpy);
        return 0;
    }
    h->dpy = dpy;
    h->screen = DefaultScreen(dpy);
    h->root = RootWindow(dpy, h->screen);

    XVisualInfo vinfo;
    if (XMatchVisualInfo(dpy, h->screen, 32, TrueColor, &vinfo) != 0) {
        h->argb_visual = vinfo.visual;
        h->argb_depth = 32;
        h->argb_cmap = XCreateColormap(dpy, h->root, vinfo.visual, AllocNone);
    }
    return (uint64_t)(uintptr_t)h;
}

void bs_x11_disconnect(uint64_t handle) {
    if (handle == 0) {
        return;
    }
    X11Handle *h = (X11Handle *)(uintptr_t)handle;
    if (h->argb_cmap != 0) {
        XFreeColormap(h->dpy, h->argb_cmap);
    }
    XCloseDisplay(h->dpy);
    free(h);
}

int32_t bs_x11_monitors(uint64_t handle, uint8_t *out_buf, size_t out_cap, size_t *out_len) {
    if (out_len != NULL) {
        *out_len = 0;
    }
    if (handle == 0 || out_buf == NULL || out_cap < 3) {
        return -EINVAL;
    }
    X11Handle *h = (X11Handle *)(uintptr_t)handle;
    int count = 0;
    XRRMonitorInfo *mons = XRRGetMonitors(h->dpy, h->root, True, &count);
    size_t pos = 0;
    out_buf[pos++] = '[';
    if (mons != NULL) {
        for (int i = 0; i < count; i++) {
            char chunk[160];
            int n = snprintf(
                chunk, sizeof(chunk),
                "%s{\"left\":%d,\"top\":%d,\"width\":%d,\"height\":%d,\"primary\":%s}",
                i > 0 ? "," : "",
                mons[i].x, mons[i].y, mons[i].width, mons[i].height,
                mons[i].primary ? "true" : "false");
            if (n < 0 || pos + (size_t)n + 2 > out_cap) {
                XRRFreeMonitors(mons);
                return -ENOSPC;
            }
            memcpy(out_buf + pos, chunk, (size_t)n);
            pos += (size_t)n;
        }
        XRRFreeMonitors(mons);
    }
    out_buf[pos++] = ']';
    if (out_len != NULL) {
        *out_len = pos;
    }
    return 0;
}

uint64_t bs_x11_make_window(uint64_t handle,
                            int32_t x,
                            int32_t y,
                            uint32_t w,
                            uint32_t h,
                            int32_t override_redirect,
                            uint32_t bg_rgb,
                            int32_t argb,
                            int32_t select_input) {
    if (handle == 0 || w == 0 || h == 0 || w > 16384 || h > 16384) {
        return 0;
    }
    X11Handle *xh = (X11Handle *)(uintptr_t)handle;
    XSetWindowAttributes attrs;
    memset(&attrs, 0, sizeof(attrs));
    unsigned long mask = CWOverrideRedirect | CWBackPixel | CWBorderPixel;
    attrs.override_redirect = override_redirect != 0 ? True : False;
    attrs.background_pixel = bg_rgb;
    attrs.border_pixel = 0;
    if (select_input != 0) {
        mask |= CWEventMask;
        attrs.event_mask = ButtonPressMask | ButtonReleaseMask | PointerMotionMask | ExposureMask;
    }

    Window win;
    if (argb != 0 && xh->argb_visual != NULL) {
        mask |= CWColormap;
        attrs.colormap = xh->argb_cmap;
        win = XCreateWindow(
            xh->dpy, xh->root, x, y, w, h, 0,
            xh->argb_depth, InputOutput, xh->argb_visual, mask, &attrs);
    } else {
        win = XCreateWindow(
            xh->dpy, xh->root, x, y, w, h, 0,
            CopyFromParent, InputOutput, CopyFromParent, mask, &attrs);
    }
    return (uint64_t)win;
}

void bs_x11_destroy_window(uint64_t handle, uint64_t win) {
    if (handle == 0 || win == 0) {
        return;
    }
    X11Handle *xh = (X11Handle *)(uintptr_t)handle;
    XDestroyWindow(xh->dpy, (Window)win);
}

int32_t bs_x11_shape_rects(uint64_t handle,
                           uint64_t win,
                           int32_t is_input,
                           const int16_t *rects_xywh,
                           size_t elem_count) {
    if (handle == 0 || win == 0) {
        return -EINVAL;
    }
    if ((elem_count % 4U) != 0) {
        return -EINVAL;
    }
    size_t rect_count = elem_count / 4U;
    if (rect_count > 4096) {
        return -EINVAL;
    }
    X11Handle *xh = (X11Handle *)(uintptr_t)handle;
    int kind = is_input != 0 ? ShapeInput : ShapeBounding;
    if (rect_count == 0 || rects_xywh == NULL) {
        XShapeCombineRectangles(xh->dpy, (Window)win, kind, 0, 0, NULL, 0, ShapeSet, Unsorted);
        return 0;
    }
    XRectangle *xrects = (XRectangle *)calloc(rect_count, sizeof(XRectangle));
    if (xrects == NULL) {
        return -ENOMEM;
    }
    for (size_t i = 0; i < rect_count; i++) {
        xrects[i].x = (short)rects_xywh[i * 4 + 0];
        xrects[i].y = (short)rects_xywh[i * 4 + 1];
        int16_t rw = rects_xywh[i * 4 + 2];
        int16_t rh = rects_xywh[i * 4 + 3];
        xrects[i].width = rw > 0 ? (unsigned short)rw : 0;
        xrects[i].height = rh > 0 ? (unsigned short)rh : 0;
    }
    XShapeCombineRectangles(xh->dpy, (Window)win, kind, 0, 0, xrects, (int)rect_count, ShapeSet, Unsorted);
    free(xrects);
    return 0;
}

void bs_x11_configure(uint64_t handle,
                      uint64_t win,
                      int32_t x,
                      int32_t y,
                      uint32_t w,
                      uint32_t h,
                      int32_t raise_above) {
    if (handle == 0 || win == 0 || w == 0 || h == 0) {
        return;
    }
    X11Handle *xh = (X11Handle *)(uintptr_t)handle;
    XWindowChanges ch;
    memset(&ch, 0, sizeof(ch));
    unsigned int mask = CWX | CWY | CWWidth | CWHeight;
    ch.x = x;
    ch.y = y;
    ch.width = (int)w;
    ch.height = (int)h;
    if (raise_above != 0) {
        mask |= CWStackMode;
        ch.stack_mode = Above;
    }
    XConfigureWindow(xh->dpy, (Window)win, mask, &ch);
}

void bs_x11_map(uint64_t handle, uint64_t win) {
    if (handle == 0 || win == 0) {
        return;
    }
    X11Handle *xh = (X11Handle *)(uintptr_t)handle;
    XMapWindow(xh->dpy, (Window)win);
}

void bs_x11_unmap(uint64_t handle, uint64_t win) {
    if (handle == 0 || win == 0) {
        return;
    }
    X11Handle *xh = (X11Handle *)(uintptr_t)handle;
    XUnmapWindow(xh->dpy, (Window)win);
}

void bs_x11_sync(uint64_t handle) {
    if (handle == 0) {
        return;
    }
    X11Handle *xh = (X11Handle *)(uintptr_t)handle;
    XSync(xh->dpy, False);
}

void bs_x11_flush(uint64_t handle) {
    if (handle == 0) {
        return;
    }
    X11Handle *xh = (X11Handle *)(uintptr_t)handle;
    XFlush(xh->dpy);
}

void bs_x11_set_cursor_hand(uint64_t handle, uint64_t win) {
    if (handle == 0 || win == 0) {
        return;
    }
    X11Handle *xh = (X11Handle *)(uintptr_t)handle;
    Cursor cur = XCreateFontCursor(xh->dpy, XC_hand2);
    if (cur != 0) {
        XDefineCursor(xh->dpy, (Window)win, cur);
        XFreeCursor(xh->dpy, cur);
    }
}

int32_t bs_x11_put_rgba(uint64_t handle,
                        uint64_t win,
                        uint32_t w,
                        uint32_t h,
                        const uint8_t *rgba,
                        size_t len) {
    if (handle == 0 || win == 0 || rgba == NULL || w == 0 || h == 0 || w > 4096 || h > 4096) {
        return -EINVAL;
    }
    uint64_t need = (uint64_t)w * (uint64_t)h * 4ULL;
    if (need > len) {
        return -EINVAL;
    }
    X11Handle *xh = (X11Handle *)(uintptr_t)handle;
    uint8_t *bgra = (uint8_t *)malloc((size_t)need);
    if (bgra == NULL) {
        return -ENOMEM;
    }
    for (uint64_t i = 0; i < need; i += 4) {
        uint8_t r = rgba[i + 0];
        uint8_t g = rgba[i + 1];
        uint8_t b = rgba[i + 2];
        uint8_t a = rgba[i + 3];
        // Premultiply for 32-bit ARGB X11 compositor blending.
        bgra[i + 0] = (uint8_t)(((uint32_t)b * a + 127U) / 255U);
        bgra[i + 1] = (uint8_t)(((uint32_t)g * a + 127U) / 255U);
        bgra[i + 2] = (uint8_t)(((uint32_t)r * a + 127U) / 255U);
        bgra[i + 3] = a;
    }

    Visual *vis = xh->argb_visual != NULL ? xh->argb_visual : DefaultVisual(xh->dpy, xh->screen);
    int depth = xh->argb_visual != NULL ? xh->argb_depth : DefaultDepth(xh->dpy, xh->screen);
    XImage *img = XCreateImage(xh->dpy, vis, (unsigned int)depth, ZPixmap, 0,
                               (char *)bgra, w, h, 32, (int)(w * 4U));
    if (img == NULL) {
        free(bgra);
        return -EIO;
    }
    GC gc = XCreateGC(xh->dpy, (Window)win, 0, NULL);
    XPutImage(xh->dpy, (Window)win, gc, img, 0, 0, 0, 0, w, h);
    XFreeGC(xh->dpy, gc);
    XDestroyImage(img);
    return 0;
}

void bs_x11_label(uint64_t handle, uint64_t win, int32_t x, int32_t y,
                  int32_t w, int32_t h, int32_t caption, const uint8_t *text, size_t len) {
    if (handle == 0 || win == 0 || w < 32 || h < 20 || text == NULL || len == 0 || len > INT32_MAX) {
        return;
    }
    X11Handle *xh = (X11Handle *)(uintptr_t)handle;
    // Render text to an ARGB buffer, preserving alpha under compositing.
    // The Blood host owns placement and hit-testing.
    cairo_surface_t *surface = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, w, h);
    cairo_t *cr = cairo_create(surface);
    if (cairo_status(cr) == CAIRO_STATUS_SUCCESS) {
        cairo_set_source_rgb(cr, 0.14, 0.06, 0.08);
        cairo_paint(cr);
        PangoLayout *layout = pango_cairo_create_layout(cr);
        PangoFontDescription *font = pango_font_description_from_string("Sans");
        pango_font_description_set_absolute_size(font, (caption ? 13 : 14) * PANGO_SCALE);
        pango_layout_set_font_description(layout, font);
        pango_font_description_free(font);
        pango_layout_set_text(layout, (const char *)text, (int)len);
        pango_layout_set_width(layout, (w - 28) * PANGO_SCALE);
        pango_layout_set_height(layout, caption ? -2 : -3);
        pango_layout_set_wrap(layout, PANGO_WRAP_WORD_CHAR);
        pango_layout_set_ellipsize(layout, PANGO_ELLIPSIZE_END);
        int height;
        pango_layout_get_pixel_size(layout, NULL, &height);
        cairo_move_to(cr, 14, (h - height) / 2.0);
        cairo_set_source_rgb(cr, 1, 0.90, 0.92);
        pango_cairo_show_layout(cr, layout);
        g_object_unref(layout);
        cairo_surface_flush(surface);

        Visual *visual = xh->argb_visual != NULL ? xh->argb_visual : DefaultVisual(xh->dpy, xh->screen);
        int depth = xh->argb_visual != NULL ? xh->argb_depth : DefaultDepth(xh->dpy, xh->screen);
        XImage *image = XCreateImage(xh->dpy, visual, (unsigned int)depth, ZPixmap, 0,
            (char *)cairo_image_surface_get_data(surface), (unsigned int)w, (unsigned int)h,
            32, cairo_image_surface_get_stride(surface));
        if (image != NULL) {
            GC gc = XCreateGC(xh->dpy, (Window)win, 0, NULL);
            XPutImage(xh->dpy, (Window)win, gc, image, 0, 0, x, y, (unsigned int)w, (unsigned int)h);
            XFreeGC(xh->dpy, gc);
            image->data = NULL;
            XDestroyImage(image);
        }
    }
    cairo_destroy(cr);
    cairo_surface_destroy(surface);
}

int32_t bs_x11_next_event(uint64_t handle,
                          int32_t timeout_ms,
                          int32_t *kind_out,
                          uint64_t *win_out,
                          int32_t *detail_out,
                          int32_t *root_x_out,
                          int32_t *root_y_out,
                          int32_t *ev_x_out,
                          int32_t *ev_y_out) {
    if (handle == 0) {
        return -EINVAL;
    }
    X11Handle *xh = (X11Handle *)(uintptr_t)handle;
    if (XPending(xh->dpy) == 0) {
        struct pollfd pfd;
        pfd.fd = ConnectionNumber(xh->dpy);
        pfd.events = POLLIN;
        pfd.revents = 0;
        int rc = poll(&pfd, 1, timeout_ms);
        if (rc <= 0) {
            return rc;
        }
    }
    if (XPending(xh->dpy) == 0) {
        return 0;
    }
    XEvent ev;
    XNextEvent(xh->dpy, &ev);
    if (ev.type == ButtonPress) {
        *kind_out = 1;
        *win_out = (uint64_t)ev.xbutton.window;
        *detail_out = (int32_t)ev.xbutton.button;
        *root_x_out = ev.xbutton.x_root;
        *root_y_out = ev.xbutton.y_root;
        *ev_x_out = ev.xbutton.x;
        *ev_y_out = ev.xbutton.y;
        return 1;
    }
    if (ev.type == ButtonRelease) {
        *kind_out = 2;
        *win_out = (uint64_t)ev.xbutton.window;
        *detail_out = (int32_t)ev.xbutton.button;
        *root_x_out = ev.xbutton.x_root;
        *root_y_out = ev.xbutton.y_root;
        *ev_x_out = ev.xbutton.x;
        *ev_y_out = ev.xbutton.y;
        return 1;
    }
    if (ev.type == MotionNotify) {
        *kind_out = 3;
        *win_out = (uint64_t)ev.xmotion.window;
        *detail_out = 0;
        *root_x_out = ev.xmotion.x_root;
        *root_y_out = ev.xmotion.y_root;
        *ev_x_out = ev.xmotion.x;
        *ev_y_out = ev.xmotion.y;
        return 1;
    }
    if (ev.type == Expose) {
        *kind_out = 4;
        *win_out = (uint64_t)ev.xexpose.window;
        *detail_out = 0;
        *root_x_out = 0;
        *root_y_out = 0;
        *ev_x_out = 0;
        *ev_y_out = 0;
        return 1;
    }
    return 0;
}
