#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <xkbcommon/xkbcommon.h>

// Pure xkbcommon wrapper — zero alias/hex/stroke policy in C.
// Policy lives in packages/desktop/src/keys.blood.

typedef struct {
    struct xkb_context *ctx;
    struct xkb_keymap *map;
    xkb_mod_mask_t shift_mask;
} XkbHandle;

uint32_t bs_xkb_ping(void) {
    return (uint32_t)xkb_keysym_from_name("Return", XKB_KEYSYM_CASE_INSENSITIVE);
}

static uint64_t wrap_keymap(struct xkb_context *ctx, struct xkb_keymap *map) {
    if (map == NULL) {
        xkb_context_unref(ctx);
        return 0;
    }
    XkbHandle *h = (XkbHandle *)calloc(1, sizeof(XkbHandle));
    if (h == NULL) {
        xkb_keymap_unref(map);
        xkb_context_unref(ctx);
        return 0;
    }
    h->ctx = ctx;
    h->map = map;
    xkb_mod_index_t shift_idx = xkb_keymap_mod_get_index(map, XKB_MOD_NAME_SHIFT);
    if (shift_idx != XKB_MOD_INVALID && shift_idx < 32) {
        h->shift_mask = ((xkb_mod_mask_t)1U) << shift_idx;
    }
    return (uint64_t)(uintptr_t)h;
}

uint64_t bs_xkb_parse_string(const uint8_t *text, size_t len) {
    if (text == NULL || len == 0 || len > (1024U * 1024U)) {
        return 0;
    }
    // Strip trailing NUL bytes if keymap FD included NUL terminator.
    size_t actual = len;
    while (actual > 0 && text[actual - 1] == 0) {
        actual -= 1;
    }
    if (actual == 0) {
        return 0;
    }
    struct xkb_context *ctx = xkb_context_new(XKB_CONTEXT_NO_FLAGS);
    if (ctx == NULL) {
        return 0;
    }
    struct xkb_keymap *map = xkb_keymap_new_from_buffer(
        ctx,
        (const char *)text,
        actual,
        XKB_KEYMAP_FORMAT_TEXT_V1,
        XKB_KEYMAP_COMPILE_NO_FLAGS);
    return wrap_keymap(ctx, map);
}

uint64_t bs_xkb_new_from_layout(const uint8_t *layout, size_t len) {
    if (layout == NULL || len == 0 || len > 63) {
        return 0;
    }
    char buf[64];
    for (size_t i = 0; i < len; i++) {
        if (layout[i] == 0) {
            return 0;
        }
        buf[i] = (char)layout[i];
    }
    buf[len] = 0;

    struct xkb_context *ctx = xkb_context_new(XKB_CONTEXT_NO_FLAGS);
    if (ctx == NULL) {
        return 0;
    }
    struct xkb_rule_names names;
    memset(&names, 0, sizeof(names));
    names.layout = buf;
    struct xkb_keymap *map = xkb_keymap_new_from_names(ctx, &names, XKB_KEYMAP_COMPILE_NO_FLAGS);
    return wrap_keymap(ctx, map);
}

void bs_xkb_free(uint64_t handle) {
    if (handle == 0) {
        return;
    }
    XkbHandle *h = (XkbHandle *)(uintptr_t)handle;
    xkb_keymap_unref(h->map);
    xkb_context_unref(h->ctx);
    free(h);
}

uint32_t bs_xkb_num_layouts(uint64_t handle) {
    if (handle == 0) {
        return 0;
    }
    XkbHandle *h = (XkbHandle *)(uintptr_t)handle;
    return (uint32_t)xkb_keymap_num_layouts(h->map);
}

uint32_t bs_xkb_min_keycode(uint64_t handle) {
    if (handle == 0) {
        return 0;
    }
    XkbHandle *h = (XkbHandle *)(uintptr_t)handle;
    return (uint32_t)xkb_keymap_min_keycode(h->map);
}

uint32_t bs_xkb_max_keycode(uint64_t handle) {
    if (handle == 0) {
        return 0;
    }
    XkbHandle *h = (XkbHandle *)(uintptr_t)handle;
    return (uint32_t)xkb_keymap_max_keycode(h->map);
}

uint32_t bs_xkb_num_levels(uint64_t handle, uint32_t keycode, uint32_t layout) {
    if (handle == 0) {
        return 0;
    }
    XkbHandle *h = (XkbHandle *)(uintptr_t)handle;
    return (uint32_t)xkb_keymap_num_levels_for_key(h->map, (xkb_keycode_t)keycode, (xkb_layout_index_t)layout);
}

uint32_t bs_xkb_sym_at(uint64_t handle, uint32_t keycode, uint32_t layout, uint32_t level) {
    if (handle == 0) {
        return 0;
    }
    XkbHandle *h = (XkbHandle *)(uintptr_t)handle;
    const xkb_keysym_t *syms = NULL;
    int n = xkb_keymap_key_get_syms_by_level(
        h->map, (xkb_keycode_t)keycode, (xkb_layout_index_t)layout, (xkb_level_index_t)level, &syms);
    if (n != 1 || syms == NULL) {
        return 0;
    }
    return (uint32_t)syms[0];
}

// Returns:
//   0  -> reachable without shift (level 0 or unshifted mask)
//   1  -> reachable with shift_mask only
//  -1  -> not reachable via plain or shift-only
int32_t bs_xkb_level_shift_kind(uint64_t handle, uint32_t keycode, uint32_t layout, uint32_t level) {
    if (handle == 0) {
        return -1;
    }
    XkbHandle *h = (XkbHandle *)(uintptr_t)handle;
    xkb_mod_mask_t masks[16];
    size_t n = xkb_keymap_key_get_mods_for_level(
        h->map, (xkb_keycode_t)keycode, (xkb_layout_index_t)layout, (xkb_level_index_t)level, masks, 16);
    if (level == 0) {
        for (size_t i = 0; i < n; i++) {
            if (masks[i] == 0) {
                return 0;
            }
        }
        return n == 0 ? 0 : -1;
    }
    if (level == 1 && h->shift_mask != 0) {
        for (size_t i = 0; i < n; i++) {
            if (masks[i] == h->shift_mask) {
                return 1;
            }
        }
    }
    return -1;
}

uint32_t bs_xkb_keysym_from_name(const uint8_t *name, size_t len) {
    if (name == NULL || len == 0 || len > 127) {
        return 0;
    }
    char buf[128];
    for (size_t i = 0; i < len; i++) {
        if (name[i] == 0) {
            return 0;
        }
        buf[i] = (char)name[i];
    }
    buf[len] = 0;
    return (uint32_t)xkb_keysym_from_name(buf, XKB_KEYSYM_CASE_INSENSITIVE);
}

uint32_t bs_xkb_utf32_to_keysym(uint32_t cp) {
    return (uint32_t)xkb_utf32_to_keysym(cp);
}

uint32_t bs_xkb_keysym_to_utf32(uint32_t sym) {
    return (uint32_t)xkb_keysym_to_utf32((xkb_keysym_t)sym);
}

int32_t bs_xkb_keysym_get_name(uint32_t sym, uint8_t *out, size_t cap) {
    if (out == NULL || cap == 0) {
        return -1;
    }
    int n = xkb_keysym_get_name((xkb_keysym_t)sym, (char *)out, cap);
    if (n < 0 || (size_t)n >= cap) {
        return -1;
    }
    return (int32_t)n;
}
