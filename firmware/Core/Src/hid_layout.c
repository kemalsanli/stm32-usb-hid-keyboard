/**
 * @file    hid_layout.c
 * @author  Kemal Sanlı <github.com/kemalsanli>
 * @copyright MIT — see LICENSE for details
 */
#include "hid_layout.h"
#include "ascii_to_hid.h"
#include "hid_modifiers.h"

/* Default to Türkçe Q because the firmware's primary deployment is on
 * Türkçe-locale hosts. Switch with `hid_layout_set(HID_LAYOUT_US)` (or
 * the future `LAYOUT US` runtime command) if the host is configured for
 * U.S. layout instead. */
static hid_layout_t s_layout = HID_LAYOUT_TR;

void hid_layout_set(hid_layout_t layout) { s_layout = layout; }
hid_layout_t hid_layout_get(void)        { return s_layout; }

/* Türkçe Q overrides relative to the US table.
 *
 * Most ASCII letters/digits are at the same physical position in Türkçe Q
 * as in US-Q, so we delegate to the US table by default and only override
 * the cases known to differ. As new Türkçe-Q-specific differences are
 * discovered empirically, add entries here.
 *
 * Known differences in Türkçe Q (Microsoft-Turkish Q layout):
 *   - 'i' / 'I' (dotted): live at the position US-Q calls apostrophe (0x34),
 *     not at 0x0C. (US-Q's 0x0C position is dotless 'ı' / 'I' on TR-Q.)
 *
 * Apostrophe, quote, slash, colon, semicolon and several other ASCII
 * punctuation marks differ on Türkçe Q; they are NOT yet overridden here.
 * Add them as needed once empirically confirmed on the target host. */
static bool tr_translate(char c, uint8_t *kc, uint8_t *mod) {
    switch (c) {
        case 'i': *kc = 0x34; *mod = 0;              return true;
        case 'I': *kc = 0x34; *mod = HID_MOD_LSHIFT; return true;
        default:  return ascii_to_hid(c, kc, mod);   /* fallback to US */
    }
}

bool hid_layout_translate(char c, uint8_t *out_keycode, uint8_t *out_mods) {
    switch (s_layout) {
        case HID_LAYOUT_TR: return tr_translate(c, out_keycode, out_mods);
        case HID_LAYOUT_US:
        default:            return ascii_to_hid(c, out_keycode, out_mods);
    }
}
