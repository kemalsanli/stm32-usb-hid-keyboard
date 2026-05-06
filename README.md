# STM32F407 USB HID Keyboard

A programmable USB HID Boot Keyboard for the STM32F407G-DISC1 Discovery
board. Plug it into any USB host that accepts a generic keyboard, and
drive it from any text-protocol-speaking source — a microcontroller, a
USB-UART dongle, an SBC — over a 4-wire UART link.

The host sees a standard USB HID keyboard. Your controller speaks
**Ducky-Lite**: six tiny commands carried as ASCII lines over 115200 8N1.
The firmware translates each command into the appropriate sequence of
HID reports.

```
┌────────────────┐    UART (4-wire)     ┌─────────────────┐    USB OTG_FS    ┌────────────┐
│ Command source │── TX/RX/5V/GND ─────►│  STM32F407 Disc │── (CN5 OTG) ────►│  USB host  │
│ (MCU,          │                      │   (this repo)   │                  │            │
│  USB-UART, …)  │◄────── ACK / NACK ───│                 │                  └────────────┘
└────────────────┘                      └─────────────────┘
```

## Highlights

- **USB HID Boot Protocol Keyboard** — 8-byte report, 6-key rollover, USB HID 1.11 Appendix B.1 descriptor. Boot-protocol-compatible, so the host accepts the device even at BIOS/UEFI / firmware-recovery time.
- **Layout-aware ASCII translation** — Türkçe Q default, US table built in, more locales straightforward to add.
- **Layout-agnostic input** via `RAW <hex>` and `KEY <name>` (Enter, F1–F12, arrow keys, modifiers, etc.).
- **Modifier chords** — `MOD CTRL+ALT KEY DELETE` syntax, four left-side modifiers (CTRL, SHIFT, ALT, GUI).
- **Defense in depth** — runtime SYSCLK sanity check, IWDG watchdog with chunked-delay refresh, fault handlers light a panic LED.
- **Single-binary super-loop firmware** — no RTOS, ~33 KB flash, ~6 KB RAM.
- **2595-expectation host-side regression suite** — pure-C parser/lookup modules build and run with plain `gcc` on macOS / Linux.
- **Status LEDs** — power, ST-LINK, USB-enumeration, 1 Hz heartbeat, error pulse, activity pulse.

## Hardware

### Pin assignments

| Function | Discovery pin |
|---|---|
| USART2 TX (board → controller) | PA2 |
| USART2 RX (controller → board) | PA3 |
| 5 V power input from controller | E5V (P1 header), with `JP1 → E5V` |
| Common ground | any `GND` on P1 / P2 |
| USB host port (HID enumeration) | CN5 (micro-USB, USB OTG_FS) |
| Programming + ST-LINK debug | CN1 (mini-USB) |

The controller can also power the STM32 if its 5 V rail is set to `E5V`
on JP1; otherwise, leave JP1 on `U5V` and supply power via CN1.

### Status LEDs

| LED | Meaning |
|---|---|
| LD1 (red) | VBUS power |
| LD2 (red) | ST-LINK communication |
| LD3 (orange) | USB enumerated by the host |
| LD4 (green) | 1 Hz heartbeat — super-loop is alive |
| LD5 (red) | Error pulse — parse / unknown / argument / overrun |
| LD6 (blue) | Activity pulse — a command was successfully dispatched |
| LD7 (green) | OTG VBUS sense |

## Quick start

Toolchain (macOS via Homebrew shown; Linux equivalents exist):

```sh
brew install --cask gcc-arm-embedded   # Arm GNU Toolchain (includes newlib)
brew install stlink                     # st-flash
# STM32CubeMX is needed only to regenerate the .ioc; not for routine work
```

Build and flash:

```sh
git clone https://github.com/<your-fork>/stm32-usb-hid-keyboard.git
cd stm32-usb-hid-keyboard
make -C firmware -j                   # build
make -C firmware flash                # ST-LINK over CN1
```

Wire a UART source to PA2 / PA3 / GND (3.3 V level), plug an OTG-capable
micro-USB into CN5 → USB host, and start sending commands:

```sh
printf "STRING hello world\n" > /dev/cu.usbserial-XXXX
```

The host's focused window will receive `hello world`. The board replies
`OK` on the same UART link.

## Command protocol — Ducky-Lite

All commands are ASCII lines terminated with `\n`. The firmware emits
exactly one reply line per command. The link is **half-duplex**: the
controller should wait for a reply before sending the next command.

| Command | Behaviour | Example |
|---|---|---|
| `STRING <text>` | Type each char of `<text>`, layout-translated | `STRING hello world` |
| `KEY <name>` | Press and release a single named key | `KEY ENTER`, `KEY F1`, `KEY UP` |
| `RAW <hex>` | Emit a literal HID Usage ID (layout-agnostic) | `RAW 0x39` (CapsLock) |
| `MOD <mods> KEY <name>` | Modified named-key combo | `MOD CTRL+ALT KEY DELETE` |
| `MOD <mods> RAW <hex>` | Modified raw HID Usage | `MOD GUI RAW 0x04` |
| `DELAY <ms>` | Wait up to 5000 ms before the next command | `DELAY 250` |
| `# <free text>` | Comment, replied `OK`, no HID side effect | `# this is a comment` |

**Modifiers:** `CTRL`, `SHIFT`, `ALT`, `GUI` — combine with `+` (e.g.
`CTRL+SHIFT`). Map to the left-side modifier bits.

**Named keys:** `ENTER`, `ESC`, `BACKSPACE`, `TAB`, `SPACE`, `CAPS`,
`F1`–`F12`, `INSERT`, `HOME`, `PGUP`, `DELETE`, `END`, `PGDN`, `RIGHT`,
`LEFT`, `DOWN`, `UP`.

**Replies:**

| Reply | Meaning |
|---|---|
| `OK\n` | Command accepted and executed |
| `BOOT OK\n` | Sent once at boot — link-up signal for the controller |
| `ERR PARSE\n` | Bad syntax or oversize line |
| `ERR UNKNOWN\n` | Unknown keyword |
| `ERR ARG\n` | Argument out of range / unknown key name |
| `ERR NO_USB\n` | Host has not enumerated the device yet |
| `ERR USB_TIMEOUT\n` | HID send retried without success |
| `ERR OVERRUN\n` | UART RX ring buffer dropped a byte |

## Architecture

Layered into small, focused modules with clear boundaries.

| Module | Role |
|---|---|
| `ring_buffer` | SPSC byte ring buffer, `\n`-line extractor, sticky overrun and oversize flags |
| `cmd_parser` | Tokenises one command line into a `command_t` struct (in-place mutation) |
| `ascii_to_hid` | US ASCII → (HID Usage ID, modifier mask) lookup |
| `hid_layout` | Layout-aware dispatcher — Türkçe Q overrides 'i'/'I' over the US table |
| `hid_keyboard` | Builds 8-byte HID reports, sends via USB Custom HID, manages press / release / inter-key timing |
| `led_status` | Heartbeat, USB status, error / activity pulses (HAL only) |
| `main.c` | Init + super-loop: drain → parse → execute → reply |

**Concurrency model.** Single super-loop. Two ISR producers — USART2 RX
byte → ring buffer; USB OTG core → ST middleware. No RTOS. The SPSC ring
buffer with `volatile` indices is lock-free on Cortex-M4 (single-instruction
aligned reads / writes).

**Defense in depth.** A runtime clock-validity guard in `USER CODE BEGIN 2`
catches PLL drift across CubeMX regeneration. The IWDG (≈ 1 s timeout) is
fed once per loop iteration plus chunked refresh inside long blocking calls
(`STRING` per-char, `DELAY` per 500 ms slice). All Cortex-M fault handlers
light a panic LED before spinning, so silent hangs become loud.

## Build, flash, test

```sh
make -C firmware            # build
make -C firmware flash      # flash via ST-LINK (CN1 mini-USB)
make -C tests/host test     # 2595 host expectations, 0 failures
```

Sample host-test output:

```
0 failures of 3 expectations.        # smoke
0 failures of 2348 expectations.     # ring_buffer
0 failures of 163 expectations.      # ascii_to_hid
0 failures of 52 expectations.       # cmd_parser
0 failures of 29 expectations.       # hid_layout
All host tests passed.
```

ELF: ~33 KB text, ~6 KB RAM (stack + .bss).

See [`firmware/README.md`](firmware/README.md) for the full toolchain
notes and a checklist of items to re-apply after a CubeMX `-q` regen
(some live outside USER CODE markers and need manual reapplication).

## Project layout

```
.
├── firmware/
│   ├── stm32-hid-kb.ioc        # CubeMX configuration (committed)
│   ├── cubemx.script           # headless code-generation script
│   ├── Makefile                # GCC_PATH glob, custom C_DEFS, flash target
│   ├── Core/
│   │   ├── Inc/                # public headers (Doxygen-style API docs)
│   │   └── Src/                # CubeMX + hand-written modules
│   ├── USB_DEVICE/             # CubeMX USB Device library glue
│   ├── Drivers/, Middlewares/  # CubeMX-shipped HAL / CMSIS / USB Library
│   └── README.md               # build, flash, regen-after-CubeMX details
└── tests/host/                 # standalone gcc test harness
```

Each public module documents itself in its header (`firmware/Core/Inc/*.h`).
The headers are written in Doxygen style — `@brief`, `@param`, `@return`,
`@par` — so the module API can be browsed without leaving the source tree.

## Use cases

- Programmable macro keyboard / hotkey pad
- Test rig that drives a target via real keyboard input
- Accessibility input from a custom controller
- Sending boot-time keystrokes to BIOS / firmware-recovery menus
- Any host that accepts a USB HID keyboard but isn't easy to script

## Author

Kemal Sanlı — [github.com/kemalsanli](https://github.com/kemalsanli)

Issues, pull requests, and forks are welcome.

## Acknowledgements

Built on the STMicroelectronics STM32Cube ecosystem: the F4 HAL drivers,
CMSIS headers, and the USB Device Library (Custom HID class). Vendor
code keeps its own license headers; everything else in this repository
is MIT.

## License

[MIT](LICENSE).
