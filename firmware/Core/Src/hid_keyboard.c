/**
 * @file    hid_keyboard.c
 * @author  Kemal Sanlı <github.com/kemalsanli>
 * @copyright MIT — see LICENSE for details
 */
#include "hid_keyboard.h"
#include "hid_layout.h"
#include "usbd_customhid.h"
#include "usbd_def.h"
#include "main.h"
#include <stddef.h>
#include <string.h>

extern USBD_HandleTypeDef hUsbDeviceFS;
extern IWDG_HandleTypeDef hiwdg;

/* 8-byte boot-keyboard report buffer (USB HID 1.11 Boot Keyboard format):
 *   byte 0     : modifier bitfield (LCtrl..RGUI)
 *   byte 1     : reserved (must be 0)
 *   bytes 2-7  : up to 6 simultaneous HID Usage IDs (0 = no key)
 *
 * MUST be file-scope. USBD_CUSTOM_HID_SendReport returning OK does NOT mean
 * the bytes have been transmitted — only that ep->xfer_buff has been pointed
 * at this buffer and the OTG_FS FIFO-empty IRQ has been armed. The actual
 * FIFO copy (PCD_WriteEmptyTxFifo) happens in IRQ context after we return.
 * The HAL_Delay(HID_INTER_KEY_MS) between press and release gives that IRQ
 * tens of thousands of CPU cycles to drain the buffer before we mutate
 * s_report on the next send_report(). The retry loop also does not mutate
 * the buffer, so a re-transmission of the same report is always safe. */
static uint8_t s_report[8];

static bool send_report(uint8_t mods, uint8_t keycode) {
    s_report[0] = mods;
    s_report[1] = 0;
    s_report[2] = keycode;
    s_report[3] = 0;
    s_report[4] = 0;
    s_report[5] = 0;
    s_report[6] = 0;
    s_report[7] = 0;

    /* Retry 3x on busy. The IN endpoint polls at 10 ms; a 1 ms wait is
     * usually enough for the previous report to drain. We call the
     * middleware's USBD_CUSTOM_HID_SendReport directly (the CubeMX-generated
     * USBD_CUSTOM_HID_SendReport_FS wrapper is a static helper and is not
     * exposed via usbd_custom_hid_if.h). */
    for (int i = 0; i < 3; i++) {
        if (USBD_CUSTOM_HID_SendReport(&hUsbDeviceFS, s_report, 8) == USBD_OK) {
            return true;
        }
        HAL_Delay(1);
    }
    return false;
}

static bool send_release(void) {
    return send_report(0, 0);
}

void hid_kb_init(void) {
    /* USB Device init is done by MX_USB_DEVICE_Init in main. Static storage
     * is already zero-initialised by C, but we re-zero s_report explicitly
     * to make intent clear and to remain robust if the storage class ever
     * changes (e.g. moving to a no-init RAM section). */
    memset(s_report, 0, sizeof s_report);
}

bool hid_kb_is_ready(void) {
    return hUsbDeviceFS.dev_state == USBD_STATE_CONFIGURED;
}

bool hid_kb_send_chord(uint8_t mod_mask, uint8_t keycode) {
    if (!hid_kb_is_ready()) return false;
    if (!send_report(mod_mask, keycode)) return false;
    HAL_Delay(HID_INTER_KEY_MS);
    /* Release attempt: if it fails the host sees a stuck key, but at least
     * we tried. The next successful chord will release everything via the
     * all-zero report it starts with. */
    if (!send_release()) return false;
    HAL_Delay(HID_INTER_KEY_MS);
    return true;
}

bool hid_kb_send_raw(uint8_t keycode) {
    return hid_kb_send_chord(0, keycode);
}

bool hid_kb_send_char(char c) {
    uint8_t kc, mods;
    if (!hid_layout_translate(c, &kc, &mods)) return false;
    return hid_kb_send_chord(mods, kc);
}

bool hid_kb_send_string(const char *text) {
    if (!hid_kb_is_ready()) return false;
    /* Each chord blocks ~16 ms (8 ms press + 8 ms release). At IWDG = ~1 s,
     * a string longer than ~60 chars would otherwise reset the MCU mid-send.
     * Refresh the watchdog between chars so long STRING commands work. */
    for (size_t i = 0; text[i]; i++) {  /* empty string: no-op, returns true */
        HAL_IWDG_Refresh(&hiwdg);
        if (!hid_kb_send_char(text[i])) {
            (void)send_release();   /* best-effort: clear any stuck key */
            return false;
        }
    }
    return true;
}
