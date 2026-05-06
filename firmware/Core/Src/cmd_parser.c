/**
 * @file    cmd_parser.c
 * @author  Kemal Sanlı <github.com/kemalsanli>
 * @copyright MIT — see LICENSE for details
 */
#include "cmd_parser.h"
#include "hid_modifiers.h"
#include <ctype.h>
#include <string.h>
#include <strings.h>
#include <stdlib.h>

typedef struct { const char *name; uint8_t kc; } key_entry_t;

static const key_entry_t KEYS[] = {
    {"ENTER", 0x28}, {"ESC", 0x29}, {"BACKSPACE", 0x2A},
    {"TAB", 0x2B}, {"SPACE", 0x2C}, {"CAPS", 0x39},
    {"F1", 0x3A}, {"F2", 0x3B}, {"F3", 0x3C}, {"F4", 0x3D},
    {"F5", 0x3E}, {"F6", 0x3F}, {"F7", 0x40}, {"F8", 0x41},
    {"F9", 0x42}, {"F10", 0x43}, {"F11", 0x44}, {"F12", 0x45},
    {"INSERT", 0x49}, {"HOME", 0x4A}, {"PGUP", 0x4B},
    {"DELETE", 0x4C}, {"END", 0x4D}, {"PGDN", 0x4E},
    {"RIGHT", 0x4F}, {"LEFT", 0x50}, {"DOWN", 0x51}, {"UP", 0x52},
};
#define N_KEYS (sizeof(KEYS) / sizeof(KEYS[0]))

uint8_t cmd_keyname_to_keycode(const char *name) {
    for (size_t i = 0; i < N_KEYS; i++) {
        if (strcasecmp(name, KEYS[i].name) == 0) return KEYS[i].kc;
    }
    return 0x00;
}

static void upcase(char *s) { for (; *s; s++) *s = (char)toupper((unsigned char)*s); }

/* Parse "CTRL+ALT" into a modifier mask. Returns 0xFF on error.
 * Rejects empty input, leading '+', trailing '+', and consecutive '+' delimiters. */
static uint8_t parse_mods(char *s) {
    if (s == NULL || *s == '\0' || *s == '+') return 0xFF;
    /* Reject trailing '+' and consecutive '+' delimiters. */
    for (size_t i = 0; s[i] != '\0'; i++) {
        if (s[i] == '+' && (s[i + 1] == '\0' || s[i + 1] == '+')) return 0xFF;
    }
    uint8_t mask = 0;
    char *tok = strtok(s, "+");
    while (tok) {
        upcase(tok);
        if      (strcmp(tok, "CTRL")  == 0) mask |= HID_MOD_LCTRL;
        else if (strcmp(tok, "SHIFT") == 0) mask |= HID_MOD_LSHIFT;
        else if (strcmp(tok, "ALT")   == 0) mask |= HID_MOD_LALT;
        else if (strcmp(tok, "GUI")   == 0) mask |= HID_MOD_LGUI;
        else return 0xFF;
        tok = strtok(NULL, "+");
    }
    if (mask == 0) return 0xFF;
    return mask;
}

static char *skip_ws(char *s) {
    while (*s == ' ' || *s == '\t') s++;
    return s;
}

/* Parse a hex/decimal-as-hex byte (0..255). Returns 0xFFFF on error. */
static uint16_t parse_hex_byte(const char *s) {
    char *end = NULL;
    long v = strtol(s, &end, 16);
    if (end == s || *end != '\0' || v < 0 || v > 0xFF) return 0xFFFF;
    return (uint16_t)v;
}

cmd_result_t cmd_parse(char *line, command_t *out) {
    memset(out, 0, sizeof *out);

    if (line == NULL || *line == '\0') {
        out->kind = CMD_COMMENT;
        out->text = "";
        return CMD_OK;
    }

    if (line[0] == '#') {
        out->kind = CMD_COMMENT;
        out->text = line + 1;
        return CMD_OK;
    }

    char *sp = strchr(line, ' ');
    char *rest = "";
    if (sp) {
        *sp = '\0';
        rest = sp + 1;
    }
    upcase(line);

    if (strcmp(line, "STRING") == 0) {
        out->kind = CMD_STRING;
        out->text = rest;
        return CMD_OK;
    }
    if (strcmp(line, "KEY") == 0) {
        rest = skip_ws(rest);
        char tmp[32];
        strncpy(tmp, rest, sizeof tmp - 1);
        tmp[sizeof tmp - 1] = '\0';
        upcase(tmp);
        uint8_t kc = cmd_keyname_to_keycode(tmp);
        if (kc == 0) return CMD_ERR_ARG;
        out->kind = CMD_KEY;
        out->hid_keycode = kc;
        return CMD_OK;
    }
    if (strcmp(line, "RAW") == 0) {
        rest = skip_ws(rest);
        if (rest[0] == '0' && (rest[1] == 'x' || rest[1] == 'X')) rest += 2;
        uint16_t v = parse_hex_byte(rest);
        if (v == 0xFFFF) return CMD_ERR_ARG;
        out->kind = CMD_RAW;
        out->hid_keycode = (uint8_t)v;
        return CMD_OK;
    }
    if (strcmp(line, "DELAY") == 0) {
        rest = skip_ws(rest);
        char *end = NULL;
        long ms = strtol(rest, &end, 10);
        if (end == rest || *end != '\0' || ms < 1 || ms > 5000) return CMD_ERR_ARG;
        out->kind = CMD_DELAY;
        out->delay_ms = (uint16_t)ms;
        return CMD_OK;
    }
    if (strcmp(line, "MOD") == 0) {
        rest = skip_ws(rest);
        char *sp2 = strchr(rest, ' ');
        if (!sp2) return CMD_ERR_PARSE;
        *sp2 = '\0';
        uint8_t mask = parse_mods(rest);
        if (mask == 0xFF) return CMD_ERR_ARG;
        char *inner = skip_ws(sp2 + 1);
        char *sp3 = strchr(inner, ' ');
        if (!sp3) return CMD_ERR_PARSE;
        *sp3 = '\0';
        upcase(inner);
        char *arg = skip_ws(sp3 + 1);

        if (strcmp(inner, "KEY") == 0) {
            char tmp[32];
            strncpy(tmp, arg, sizeof tmp - 1);
            tmp[sizeof tmp - 1] = '\0';
            upcase(tmp);
            uint8_t kc = cmd_keyname_to_keycode(tmp);
            if (kc == 0) return CMD_ERR_ARG;
            out->kind = CMD_MOD;
            out->mod_inner_kind = CMD_KEY;
            out->mod_mask = mask;
            out->hid_keycode = kc;
            return CMD_OK;
        }
        if (strcmp(inner, "RAW") == 0) {
            if (arg[0] == '0' && (arg[1] == 'x' || arg[1] == 'X')) arg += 2;
            uint16_t v = parse_hex_byte(arg);
            if (v == 0xFFFF) return CMD_ERR_ARG;
            out->kind = CMD_MOD;
            out->mod_inner_kind = CMD_RAW;
            out->mod_mask = mask;
            out->hid_keycode = (uint8_t)v;
            return CMD_OK;
        }
        return CMD_ERR_PARSE;
    }
    return CMD_ERR_UNKNOWN;
}
