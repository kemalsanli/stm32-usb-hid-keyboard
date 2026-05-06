/**
 * @file    hid_layout.h
 * @brief   Layout-aware ASCII → HID translation.
 *
 * The host's active keyboard layout determines how the HID Usage IDs
 * we emit are interpreted on screen. This module dispatches to a
 * layout-specific lookup table at runtime so that the same firmware
 * works correctly on hosts configured for different locales.
 *
 * Currently shipped:
 *   - @ref HID_LAYOUT_US — the canonical U.S. table (see @ref ascii_to_hid.h).
 *   - @ref HID_LAYOUT_TR — Türkçe-Q overrides on top of the U.S. table
 *                          (currently only `i`/`I` differ; more entries
 *                          can be added as locale-specific glyphs are
 *                          observed empirically).
 *
 * The @c RAW and @c KEY commands emit literal HID Usage IDs and are
 * unaffected by the active layout.
 *
 * @author    Kemal Sanlı <github.com/kemalsanli>
 * @copyright MIT — see LICENSE for details
 */
#ifndef HID_LAYOUT_H
#define HID_LAYOUT_H

#include <stdint.h>
#include <stdbool.h>

/** Selector for the active translation table. */
typedef enum {
    HID_LAYOUT_US = 0, /**< U.S. keyboard layout. */
    HID_LAYOUT_TR = 1, /**< Türkçe Q keyboard layout. */
} hid_layout_t;

/**
 * @brief Set the active layout.
 *
 * Effective immediately for subsequent @ref hid_layout_translate calls.
 * The default at boot is @ref HID_LAYOUT_TR (see @c hid_layout.c).
 *
 * @param layout Layout to activate.
 */
void hid_layout_set(hid_layout_t layout);

/** @return The currently-active layout. */
hid_layout_t hid_layout_get(void);

/**
 * @brief Translate one ASCII character to (HID Usage ID, modifier mask)
 *        for the currently-active layout.
 *
 * Behaves like @ref ascii_to_hid but routes the lookup through whichever
 * locale-specific table is currently selected.
 *
 * @param c            ASCII character.
 * @param out_keycode  Receives the HID Usage ID.
 * @param out_mods     Receives the modifier byte mask.
 * @return             @c true on success; @c false if @p c cannot be
 *                     represented under the active layout.
 */
bool hid_layout_translate(char c, uint8_t *out_keycode, uint8_t *out_mods);

#endif /* HID_LAYOUT_H */
