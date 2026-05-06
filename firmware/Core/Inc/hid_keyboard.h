/**
 * @file    hid_keyboard.h
 * @brief   Bridge from the parser layer to the USB Custom HID class.
 *
 * Builds 8-byte boot-keyboard reports, sends them via
 * `USBD_CUSTOM_HID_SendReport`, and manages press/release pairing and
 * inter-key timing. This is the only module in the project that
 * speaks the USB middleware directly.
 *
 * @par Layout
 * `hid_kb_send_string` and `hid_kb_send_char` route through
 * @ref hid_layout_translate, so they honour the currently active
 * keyboard layout. `hid_kb_send_raw` and `hid_kb_send_chord` send
 * literal HID Usage IDs and are layout-agnostic.
 *
 * @par Watchdog interaction
 * `hid_kb_send_string` refreshes the IWDG between characters because a
 * long string can otherwise outlive the ~1 s watchdog window
 * (each chord takes ~16 ms at @ref HID_INTER_KEY_MS = 8 ms).
 *
 * @author    Kemal Sanlı <github.com/kemalsanli>
 * @copyright MIT — see LICENSE for details
 */
#ifndef HID_KEYBOARD_H
#define HID_KEYBOARD_H

#include <stdint.h>
#include <stdbool.h>

/**
 * @brief Press/release dwell and inter-character spacing, in
 *        milliseconds.
 *
 * Tuned to 8 ms because some hosts (consoles, embedded firmware) drop
 * keys at shorter intervals. Faster values (4–5 ms) work on most PCs,
 * but the conservative 8 ms is universal.
 */
#define HID_INTER_KEY_MS 8U

/**
 * @brief Reset the report buffer.
 *
 * USB Device init itself is performed by `MX_USB_DEVICE_Init` (CubeMX
 * scaffolding). This call simply clears the file-scope HID report
 * buffer so subsequent `send_*` calls start from a known state.
 */
void hid_kb_init(void);

/**
 * @brief Has the host enumerated the device?
 *
 * @return @c true once the USB device is in @c USBD_STATE_CONFIGURED.
 *         Higher layers should short-circuit with `ERR NO_USB` if this
 *         is @c false.
 */
bool hid_kb_is_ready(void);

/**
 * @brief Type one character.
 *
 * Translates @p c through @ref hid_layout_translate and sends the
 * resulting press/release pair.
 *
 * @param c ASCII character.
 * @return  @c true on success; @c false if @p c is not representable
 *          or the USB stack rejected the report.
 */
bool hid_kb_send_char(char c);

/**
 * @brief Type a NUL-terminated string.
 *
 * Walks @p text character by character, calling @ref hid_kb_send_char
 * for each. Refreshes the IWDG between characters so long strings do
 * not trip the watchdog. On failure mid-string, attempts a best-effort
 * release report to clear any stuck modifier and returns @c false.
 *
 * @param text NUL-terminated input. Empty strings succeed as a no-op.
 * @return     @c true if every character was emitted successfully.
 */
bool hid_kb_send_string(const char *text);

/**
 * @brief Press and release a literal HID Usage ID.
 *
 * Layout-agnostic. Used by the @c KEY and @c RAW commands.
 *
 * @param keycode HID Usage ID (Keyboard/Keypad page).
 * @return        @c true on success.
 */
bool hid_kb_send_raw(uint8_t keycode);

/**
 * @brief Press and release a key with held modifiers.
 *
 * Layout-agnostic. Used by the @c MOD command.
 *
 * @param mod_mask Modifier byte mask (see @ref hid_modifiers.h).
 * @param keycode  HID Usage ID to press while modifiers are held.
 * @return         @c true on success.
 */
bool hid_kb_send_chord(uint8_t mod_mask, uint8_t keycode);

#endif /* HID_KEYBOARD_H */
