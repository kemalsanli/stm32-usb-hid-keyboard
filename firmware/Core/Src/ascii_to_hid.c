/**
 * @file    ascii_to_hid.c
 * @author  Kemal Sanlı <github.com/kemalsanli>
 * @copyright MIT — see LICENSE for details
 */
#include "ascii_to_hid.h"
#include "hid_modifiers.h"

typedef struct { uint8_t kc; uint8_t mod; } entry_t;

/* US keyboard layout. Index = ASCII codepoint (0x00..0x7F).
 * kc=0 means "not representable as a single keystroke". */
static const entry_t TABLE[128] = {
    /* 0x00..0x08: control */
    [0x09] = {0x2B, 0x00},        /* TAB */
    /* 0x0A..0x1F: control (LF, CR rejected — use KEY ENTER) */
    [' ']  = {0x2C, 0x00},
    ['!']  = {0x1E, HID_MOD_LSHIFT},
    ['"']  = {0x34, HID_MOD_LSHIFT},
    ['#']  = {0x20, HID_MOD_LSHIFT},
    ['$']  = {0x21, HID_MOD_LSHIFT},
    ['%']  = {0x22, HID_MOD_LSHIFT},
    ['&']  = {0x24, HID_MOD_LSHIFT},
    ['\''] = {0x34, 0x00},
    ['(']  = {0x26, HID_MOD_LSHIFT},
    [')']  = {0x27, HID_MOD_LSHIFT},
    ['*']  = {0x25, HID_MOD_LSHIFT},
    ['+']  = {0x2E, HID_MOD_LSHIFT},
    [',']  = {0x36, 0x00},
    ['-']  = {0x2D, 0x00},
    ['.']  = {0x37, 0x00},
    ['/']  = {0x38, 0x00},
    ['0']  = {0x27, 0x00},
    ['1']  = {0x1E, 0x00},
    ['2']  = {0x1F, 0x00},
    ['3']  = {0x20, 0x00},
    ['4']  = {0x21, 0x00},
    ['5']  = {0x22, 0x00},
    ['6']  = {0x23, 0x00},
    ['7']  = {0x24, 0x00},
    ['8']  = {0x25, 0x00},
    ['9']  = {0x26, 0x00},
    [':']  = {0x33, HID_MOD_LSHIFT},
    [';']  = {0x33, 0x00},
    ['<']  = {0x36, HID_MOD_LSHIFT},
    ['=']  = {0x2E, 0x00},
    ['>']  = {0x37, HID_MOD_LSHIFT},
    ['?']  = {0x38, HID_MOD_LSHIFT},
    ['@']  = {0x1F, HID_MOD_LSHIFT},
    ['A']  = {0x04, HID_MOD_LSHIFT},
    ['B']  = {0x05, HID_MOD_LSHIFT},
    ['C']  = {0x06, HID_MOD_LSHIFT},
    ['D']  = {0x07, HID_MOD_LSHIFT},
    ['E']  = {0x08, HID_MOD_LSHIFT},
    ['F']  = {0x09, HID_MOD_LSHIFT},
    ['G']  = {0x0A, HID_MOD_LSHIFT},
    ['H']  = {0x0B, HID_MOD_LSHIFT},
    ['I']  = {0x0C, HID_MOD_LSHIFT},
    ['J']  = {0x0D, HID_MOD_LSHIFT},
    ['K']  = {0x0E, HID_MOD_LSHIFT},
    ['L']  = {0x0F, HID_MOD_LSHIFT},
    ['M']  = {0x10, HID_MOD_LSHIFT},
    ['N']  = {0x11, HID_MOD_LSHIFT},
    ['O']  = {0x12, HID_MOD_LSHIFT},
    ['P']  = {0x13, HID_MOD_LSHIFT},
    ['Q']  = {0x14, HID_MOD_LSHIFT},
    ['R']  = {0x15, HID_MOD_LSHIFT},
    ['S']  = {0x16, HID_MOD_LSHIFT},
    ['T']  = {0x17, HID_MOD_LSHIFT},
    ['U']  = {0x18, HID_MOD_LSHIFT},
    ['V']  = {0x19, HID_MOD_LSHIFT},
    ['W']  = {0x1A, HID_MOD_LSHIFT},
    ['X']  = {0x1B, HID_MOD_LSHIFT},
    ['Y']  = {0x1C, HID_MOD_LSHIFT},
    ['Z']  = {0x1D, HID_MOD_LSHIFT},
    ['[']  = {0x2F, 0x00},
    ['\\'] = {0x31, 0x00},
    [']']  = {0x30, 0x00},
    ['^']  = {0x23, HID_MOD_LSHIFT},
    ['_']  = {0x2D, HID_MOD_LSHIFT},
    ['`']  = {0x35, 0x00},
    ['a']  = {0x04, 0x00},
    ['b']  = {0x05, 0x00},
    ['c']  = {0x06, 0x00},
    ['d']  = {0x07, 0x00},
    ['e']  = {0x08, 0x00},
    ['f']  = {0x09, 0x00},
    ['g']  = {0x0A, 0x00},
    ['h']  = {0x0B, 0x00},
    ['i']  = {0x0C, 0x00},
    ['j']  = {0x0D, 0x00},
    ['k']  = {0x0E, 0x00},
    ['l']  = {0x0F, 0x00},
    ['m']  = {0x10, 0x00},
    ['n']  = {0x11, 0x00},
    ['o']  = {0x12, 0x00},
    ['p']  = {0x13, 0x00},
    ['q']  = {0x14, 0x00},
    ['r']  = {0x15, 0x00},
    ['s']  = {0x16, 0x00},
    ['t']  = {0x17, 0x00},
    ['u']  = {0x18, 0x00},
    ['v']  = {0x19, 0x00},
    ['w']  = {0x1A, 0x00},
    ['x']  = {0x1B, 0x00},
    ['y']  = {0x1C, 0x00},
    ['z']  = {0x1D, 0x00},
    ['{']  = {0x2F, HID_MOD_LSHIFT},
    ['|']  = {0x31, HID_MOD_LSHIFT},
    ['}']  = {0x30, HID_MOD_LSHIFT},
    ['~']  = {0x35, HID_MOD_LSHIFT},
};

bool ascii_to_hid(char c, uint8_t *out_keycode, uint8_t *out_mods) {
    unsigned u = (unsigned)(unsigned char)c;
    if (u > 0x7F) return false;
    entry_t e = TABLE[u];
    if (e.kc == 0) return false;
    *out_keycode = e.kc;
    *out_mods    = e.mod;
    return true;
}
