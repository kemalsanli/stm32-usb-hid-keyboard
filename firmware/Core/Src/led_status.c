/**
 * @file    led_status.c
 * @author  Kemal Sanlı <github.com/kemalsanli>
 * @copyright MIT — see LICENSE for details
 */
#include "led_status.h"
#include <stdint.h>          /* uint32_t — declared types-of-record-use */
#include "main.h"            /* LD3..LD6 GPIO defines + HAL_* declarations */

/* Module-scope statics. Single super-loop owner; no ISR access.
 * The "armed" sentinel for the pulse timers is `s_*_off_at != 0`. There is a
 * theoretical 1-in-2^32 race where HAL_GetTick() + 50U overflows to exactly 0
 * and the flash gets stuck on until the next call — accepted as a non-issue
 * for this project's timescales (~50 days of uptime to even see the window). */
static uint32_t s_heartbeat_last  = 0;
static uint32_t s_error_off_at    = 0;
static uint32_t s_activity_off_at = 0;

void led_init(void) {
    led_usb_set(false);
    HAL_GPIO_WritePin(LD4_GREEN_GPIO_Port, LD4_GREEN_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LD5_RED_GPIO_Port,   LD5_RED_Pin,   GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LD6_BLUE_GPIO_Port,  LD6_BLUE_Pin,  GPIO_PIN_RESET);
}

void led_usb_set(bool on) {
    HAL_GPIO_WritePin(LD3_ORANGE_GPIO_Port, LD3_ORANGE_Pin,
                      on ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void led_heartbeat_tick(void) {
    uint32_t now = HAL_GetTick();
    if (now - s_heartbeat_last >= 500U) {
        s_heartbeat_last = now;
        HAL_GPIO_TogglePin(LD4_GREEN_GPIO_Port, LD4_GREEN_Pin);
    }
}

/* Repeat calls extend the pulse to (now + 50 ms); they do not stack
 * or queue. A burst of activity therefore looks like a longer flash
 * rather than a flicker. */
void led_error_flash(void) {
    HAL_GPIO_WritePin(LD5_RED_GPIO_Port, LD5_RED_Pin, GPIO_PIN_SET);
    s_error_off_at = HAL_GetTick() + 50U;
}

void led_activity_flash(void) {
    HAL_GPIO_WritePin(LD6_BLUE_GPIO_Port, LD6_BLUE_Pin, GPIO_PIN_SET);
    s_activity_off_at = HAL_GetTick() + 50U;
}

void led_animations_tick(void) {
    uint32_t now = HAL_GetTick();
    if (s_error_off_at && (int32_t)(now - s_error_off_at) >= 0) {
        HAL_GPIO_WritePin(LD5_RED_GPIO_Port, LD5_RED_Pin, GPIO_PIN_RESET);
        s_error_off_at = 0;
    }
    if (s_activity_off_at && (int32_t)(now - s_activity_off_at) >= 0) {
        HAL_GPIO_WritePin(LD6_BLUE_GPIO_Port, LD6_BLUE_Pin, GPIO_PIN_RESET);
        s_activity_off_at = 0;
    }
}
