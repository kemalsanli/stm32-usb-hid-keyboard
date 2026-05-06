/**
 * @file    ascii_to_hid.h
 * @brief   ASCII → (HID Usage ID, modifier mask) lookup for the U.S.
 *          keyboard layout.
 *
 * The translation always describes the *physical* key the host should
 * see pressed; the host applies its own keyboard layout when rendering
 * the character. With a U.S.-configured host this matches the source
 * ASCII; with another locale (e.g. Türkçe Q) the host-side mapping
 * differs and a different translation table is required — see
 * @ref hid_layout.h.
 *
 * @par Pure C
 * No HAL dependencies. Host-buildable; covered by
 * `tests/host/test_ascii_to_hid.c`.
 *
 * @author    Kemal Sanlı <github.com/kemalsanli>
 * @copyright MIT — see LICENSE for details
 */
#ifndef ASCII_TO_HID_H
#define ASCII_TO_HID_H

#include <stdint.h>
#include <stdbool.h>

/**
 * @brief Translate one ASCII character into the U.S.-layout HID Usage
 *        ID and modifier mask required to type it.
 *
 * On success, @p *out_keycode receives the HID Usage ID and
 * @p *out_mods receives the modifier byte mask (see @ref hid_modifiers.h).
 *
 * On failure (codepoint outside `0x20..0x7E` except for `0x09` Tab,
 * which IS supported, or any control character including `LF`, `CR`,
 * `DEL`), the out parameters are not modified and the function returns
 * @c false.
 *
 * @param c            Input ASCII character.
 * @param out_keycode  Receives the HID Usage ID.
 * @param out_mods     Receives the modifier byte mask.
 * @return             @c true on success; @c false if @p c cannot be
 *                     represented as a single keystroke.
 */
bool ascii_to_hid(char c, uint8_t *out_keycode, uint8_t *out_mods);

#endif /* ASCII_TO_HID_H */
