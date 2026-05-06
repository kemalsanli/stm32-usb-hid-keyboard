/**
 * @file    led_status.h
 * @brief   Thin HAL wrapper around the four user LEDs on the
 *          STM32F407G-DISC1 board.
 *
 * Mapping:
 *   - LD3 (orange, PD13) — USB enumerated indicator.
 *   - LD4 (green,  PD12) — 1 Hz heartbeat (super-loop alive).
 *   - LD5 (red,    PD14) — error pulse (50 ms one-shot).
 *   - LD6 (blue,   PD15) — activity pulse (50 ms one-shot).
 *
 * Heartbeat and one-shot pulses are non-blocking; call
 * @ref led_heartbeat_tick and @ref led_animations_tick once per
 * super-loop iteration and the timing takes care of itself.
 *
 * @author    Kemal Sanlı <github.com/kemalsanli>
 * @copyright MIT — see LICENSE for details
 */
#ifndef LED_STATUS_H
#define LED_STATUS_H

#include <stdbool.h>

/**
 * @brief Initialise LED state.
 *
 * Drives all four user LEDs low (off). Safe to call after CubeMX's
 * GPIO init — it relies on the pins being configured as outputs.
 */
void led_init(void);

/**
 * @brief Drive LD3 (USB enumeration LED) on or off.
 *
 * Typical use: call once per super-loop iteration with
 * `hid_kb_is_ready()` so the LED tracks USB state.
 *
 * @param on @c true to light, @c false to extinguish.
 */
void led_usb_set(bool on);

/**
 * @brief Toggle LD4 once every 500 ms when called from the loop.
 *
 * Internally checks `HAL_GetTick()`. Cheap to call every iteration; it
 * only changes the GPIO state when the next half-period has elapsed.
 */
void led_heartbeat_tick(void);

/**
 * @brief Light LD5 for 50 ms.
 *
 * Repeated calls extend the pulse to `now + 50 ms`; they do not stack
 * or queue. A burst of activity therefore reads as a longer flash
 * rather than a flicker.
 */
void led_error_flash(void);

/** @brief Like @ref led_error_flash, but for LD6 (activity). */
void led_activity_flash(void);

/**
 * @brief Advance the one-shot timers.
 *
 * Call once per super-loop iteration. When a pulse expires, the
 * corresponding LED is driven low again. Cheap; no-ops when no pulse
 * is in flight.
 */
void led_animations_tick(void);

#endif /* LED_STATUS_H */
