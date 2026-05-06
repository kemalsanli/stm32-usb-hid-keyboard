/**
 * @file    hid_modifiers.h
 * @brief   Bit definitions for the USB HID Boot Keyboard modifier byte.
 *
 * Single source of truth for the eight modifier bits packed into byte 0
 * of the standard 8-byte boot keyboard report (Usage Page 7, see
 * USB HID 1.11). Combine bits with bitwise-OR to express simultaneously
 * held modifiers, e.g. `HID_MOD_LCTRL | HID_MOD_LSHIFT`.
 *
 * @author    Kemal Sanlı <github.com/kemalsanli>
 * @copyright MIT — see LICENSE for details
 */
#ifndef HID_MODIFIERS_H
#define HID_MODIFIERS_H

#define HID_MOD_LCTRL   0x01  /**< Left Control. */
#define HID_MOD_LSHIFT  0x02  /**< Left Shift. */
#define HID_MOD_LALT    0x04  /**< Left Alt / Option. */
#define HID_MOD_LGUI    0x08  /**< Left GUI (Win / Cmd / Super). */
#define HID_MOD_RCTRL   0x10  /**< Right Control. */
#define HID_MOD_RSHIFT  0x20  /**< Right Shift. */
#define HID_MOD_RALT    0x40  /**< Right Alt / AltGr. */
#define HID_MOD_RGUI    0x80  /**< Right GUI. */

#endif /* HID_MODIFIERS_H */
