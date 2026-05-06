/**
 * @file    cmd_parser.h
 * @brief   "Ducky-Lite" line parser — tokenises one ASCII command line
 *          into a @ref command_t struct.
 *
 * The protocol carried over UART is one ASCII line per command, terminated
 * by `\n`. Six commands plus an `OK`/`ERR` reply taxonomy are defined; see
 * the project README's "Command protocol" section for the wire format.
 *
 * @par Pure C
 * No HAL or hardware dependencies. The parser is host-buildable with
 * plain `gcc` and is exercised by `tests/host/test_cmd_parser.c`.
 *
 * @author    Kemal Sanlı <github.com/kemalsanli>
 * @copyright MIT — see LICENSE for details
 */
#ifndef CMD_PARSER_H
#define CMD_PARSER_H

#include <stdint.h>
#include <stdbool.h>

/**
 * @brief Discriminator for the @ref command_t variant.
 */
typedef enum {
    CMD_NONE    = 0, /**< Default-initialised; never produced on success. */
    CMD_STRING,      /**< `STRING <text>` — type a literal string. */
    CMD_KEY,         /**< `KEY <name>` — press a single named key. */
    CMD_RAW,         /**< `RAW <hex>` — emit a literal HID Usage ID. */
    CMD_MOD,         /**< `MOD <mods> KEY|RAW <arg>` — modified key combo. */
    CMD_DELAY,       /**< `DELAY <ms>` — busy-wait. */
    CMD_COMMENT,     /**< `# <text>` or empty line — no HID side effect. */
} cmd_kind_t;

/**
 * @brief Outcome of @ref cmd_parse.
 *
 * The parser only returns parse-time errors. Runtime errors
 * (`ERR NO_USB`, `ERR USB_TIMEOUT`, `ERR OVERRUN`) are emitted by the
 * higher-level command executor in `main.c`.
 */
typedef enum {
    CMD_OK          = 0, /**< Parsed successfully. */
    CMD_ERR_PARSE,       /**< Syntax error / oversize / missing token. */
    CMD_ERR_UNKNOWN,     /**< First token is not a known keyword. */
    CMD_ERR_ARG,         /**< Recognised keyword, but argument was rejected. */
} cmd_result_t;

/**
 * @brief Parsed command, populated by @ref cmd_parse on success.
 *
 * Which fields are valid depends on @c kind:
 *   - @c CMD_STRING / @c CMD_COMMENT — only @c text.
 *   - @c CMD_KEY / @c CMD_RAW       — only @c hid_keycode.
 *   - @c CMD_MOD                    — @c mod_mask, @c mod_inner_kind, @c hid_keycode.
 *   - @c CMD_DELAY                  — only @c delay_ms.
 */
typedef struct {
    cmd_kind_t  kind;            /**< Variant discriminator. */
    const char *text;            /**< STRING/COMMENT payload (alias into input). */
    uint8_t     hid_keycode;     /**< HID Usage ID for KEY / RAW / MOD-inner. */
    uint8_t     mod_mask;        /**< Modifier byte mask for MOD (see @ref hid_modifiers.h). */
    cmd_kind_t  mod_inner_kind;  /**< Either @c CMD_KEY or @c CMD_RAW when @c kind == @c CMD_MOD. */
    uint16_t    delay_ms;        /**< 1..5000 inclusive, for @c CMD_DELAY. */
} command_t;

/**
 * @brief Parse one NUL-terminated command line.
 *
 * @par Destructive in-place mutation
 * The function scribbles on @p line:
 *   - Writes `'\0'` at token boundaries (the first space, plus internal
 *     splits in @c MOD).
 *   - Upper-cases the leading keyword in place. For @c MOD it also
 *     upper-cases the `<mods>` and inner `<KEY|RAW>` tokens, and
 *     replaces `'+'` delimiters in `<mods>` with `'\0'`.
 *   - The @c STRING and @c COMMENT payloads are *not* upper-cased; case
 *     is preserved.
 *
 * @par Lifetime
 * For @c CMD_STRING and @c CMD_COMMENT, @c out->text aliases into
 * @p line; the caller must keep @p line alive until it has finished
 * reading @c out->text.
 *
 * @par Token separator
 * A single ASCII space (`0x20`). Tabs are *not* accepted between the
 * keyword and its arguments.
 *
 * @par Failure semantics
 * On a non-@c CMD_OK return, @c *out is unspecified other than the
 * zero-initialised fields it always starts with. Always check the
 * return value before reading any other field.
 *
 * @param line Mutable, NUL-terminated input line (without the trailing `\n`).
 * @param out  Receives the parsed command on success.
 * @return     A @ref cmd_result_t code.
 */
cmd_result_t cmd_parse(char *line, command_t *out);

/**
 * @brief Look up a named key (case-insensitive).
 *
 * Recognised names mirror the protocol's @c KEY argument list:
 * @c ENTER, @c ESC, @c BACKSPACE, @c TAB, @c SPACE, @c CAPS,
 * @c F1–@c F12, @c INSERT, @c HOME, @c PGUP, @c DELETE, @c END,
 * @c PGDN, @c RIGHT, @c LEFT, @c DOWN, @c UP.
 *
 * @param name NUL-terminated key name.
 * @return     The matching HID Usage ID, or @c 0x00 if @p name is not
 *             a known key.
 */
uint8_t cmd_keyname_to_keycode(const char *name);

#endif /* CMD_PARSER_H */
