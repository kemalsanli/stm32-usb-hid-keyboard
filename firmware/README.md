# Firmware

## Build

    make -j

## Flash

    make flash

(Equivalent to `st-flash write build/stm32-hid-kb.bin 0x8000000`.)

## Regenerate from .ioc (rare)

Run from the repo root (the script uses repo-rooted relative paths):

    "/Applications/STMicroelectronics/STM32CubeMX.app/Contents/MacOs/STM32CubeMX" -q firmware/cubemx.script

After regen, verify in `Core/Src/main.c` that `SystemClock_Config()` still
contains `RCC_OscInitStruct.HSEState = RCC_HSE_ON;`. As a defense-in-depth
check, the firmware also runs a runtime guard inside `USER CODE BEGIN 2`
that calls `Error_Handler()` if `HAL_RCC_GetSysClockFreq()` is not
168 MHz on the PLL — that block survives every regeneration because of
the USER CODE markers. So even if a future CubeMX version re-introduces
the headless `HSEState` glitch, the failure is loud rather than the
firmware booting at the wrong clock.

The .ioc carries `RCC.HSEState=RCC_HSE_ON` plus `HSEState` in
`RCC.IPParameters` so CubeMX 6.17.0 preserves the value on regen. If a
future CubeMX version drops it again, restore the line in main.c by hand
or accept the hard fault from the runtime guard until the .ioc syntax is
adjusted.

### Other items to re-apply after a CubeMX regen

The following live OUTSIDE USER CODE markers and CubeMX will overwrite
them on regen. After running `STM32CubeMX -q firmware/cubemx.script`,
diff the worktree (`git diff HEAD`) and re-apply each item from the
previous version:

**`firmware/Makefile`** (CubeMX rewrites this file in full from its
template):
- `GCC_PATH` glob default near the top — picks the gcc-arm-embedded
  cask install on macOS (newlib-bundled).
- `C_SOURCES += \` block listing
  `Core/Src/{ring_buffer,ascii_to_hid,cmd_parser,led_status}.c`.
- `C_DEFS += -DCUSTOM_HID_EPIN_SIZE=0x08U` — overrides the middleware
  default (2) so the IN endpoint matches our 8-byte boot keyboard
  report.
- The `flash:` target at the bottom invoking `st-flash write`.

**`firmware/USB_DEVICE/Target/usbd_conf.h`**:
- `#define USBD_CUSTOM_HID_REPORT_DESC_SIZE 63U` — without this the
  middleware defaults to 163 and our descriptor truncates / overshoots.

**`firmware/USB_DEVICE/App/usbd_desc.c`**:
- `USBD_VID 0x0483`, `USBD_PID_FS 0x5740`,
  `USBD_MANUFACTURER_STRING "STM32 Hobby"`,
  `USBD_PRODUCT_STRING_FS "STM32F407 HID Keyboard"`,
  `USBD_CONFIGURATION_STRING_FS "HID Config"`,
  `USBD_INTERFACE_STRING_FS "HID Interface"`. Reverts to ST defaults
  on regen.

**`firmware/Core/Src/stm32f4xx_it.c`** — *critical: silent boot hang risk*:
- The standard Cortex-M handlers (`NMI_Handler`, `HardFault_Handler`,
  `MemManage_Handler`, `BusFault_Handler`, `UsageFault_Handler`,
  `SVC_Handler`, `DebugMon_Handler`, `PendSV_Handler`, **`SysTick_Handler`**)
  must be defined here. CubeMX 6.17.0 in `-q` headless mode does **not**
  generate them — and without `SysTick_Handler { HAL_IncTick(); }`,
  `HAL_Delay` never returns (SysTick interrupts go to
  `Default_Handler` = infinite loop in `startup_stm32f407xx.s`). The
  symptom is "firmware boots, runs once, then hangs silently" with no
  visible LED activity. Our copy lives inside `USER CODE BEGIN 0`, so
  it should survive regen, but verify the block is still present after
  any CubeMX run.

The Boot Keyboard report descriptor itself in
`firmware/USB_DEVICE/App/usbd_custom_hid_if.c` lives entirely inside
`USER CODE BEGIN/END 0` markers, so it survives regen — no action
needed there.

Tip: `git diff HEAD` after a regen will show every clobbered item;
`git checkout -p` lets you cherry-pick the user-applied blocks back in.

## Hardware

- Power: ESP32 5 V → board **E5V** pin (set jumper **JP1 → E5V**).
- Programming: mini-USB (CN1) to host Mac (only during flashing).
- HID: micro-USB OTG (CN5) to target host (PS4 or laptop).
- ESP32 UART: PA2 (STM32 TX → ESP32 RX), PA3 (STM32 RX ← ESP32 TX), shared GND.
