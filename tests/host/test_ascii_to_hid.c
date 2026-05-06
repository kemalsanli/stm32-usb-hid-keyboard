#include "test_framework.h"
#include "ascii_to_hid.h"
#include "hid_modifiers.h"

static void check(char c, uint8_t exp_kc, uint8_t exp_mod, const char *msg) {
    uint8_t kc = 0, mods = 0;
    EXPECT(ascii_to_hid(c, &kc, &mods), msg);
    EXPECT_EQ_INT(kc, exp_kc, msg);
    EXPECT_EQ_INT(mods, exp_mod, msg);
}

static void test_lowercase_letters(void) {
    check('a', 0x04, 0x00, "a");
    check('z', 0x1D, 0x00, "z");
    check('m', 0x10, 0x00, "m");
}

static void test_uppercase_letters(void) {
    check('A', 0x04, HID_MOD_LSHIFT, "A");
    check('Z', 0x1D, HID_MOD_LSHIFT, "Z");
}

static void test_digits(void) {
    check('1', 0x1E, 0x00, "1");
    check('0', 0x27, 0x00, "0");
    check('9', 0x26, 0x00, "9");
}

static void test_shifted_digit_symbols(void) {
    check('!', 0x1E, HID_MOD_LSHIFT, "!");
    check('@', 0x1F, HID_MOD_LSHIFT, "@");
    check(')', 0x27, HID_MOD_LSHIFT, ")");
}

static void test_space_and_tab(void) {
    check(' ', 0x2C, 0x00, "space");
    check('\t', 0x2B, 0x00, "tab");
}

static void test_punctuation(void) {
    check('-', 0x2D, 0x00, "minus");
    check('_', 0x2D, HID_MOD_LSHIFT, "underscore");
    check('=', 0x2E, 0x00, "equals");
    check('+', 0x2E, HID_MOD_LSHIFT, "plus");
    check('.', 0x37, 0x00, "period");
    check(',', 0x36, 0x00, "comma");
    check('/', 0x38, 0x00, "slash");
    check('?', 0x38, HID_MOD_LSHIFT, "question mark");
}

static void test_control_chars_rejected(void) {
    uint8_t kc, mods;
    EXPECT(!ascii_to_hid('\n', &kc, &mods), "LF rejected (use KEY ENTER)");
    EXPECT(!ascii_to_hid('\r', &kc, &mods), "CR rejected");
    EXPECT(!ascii_to_hid('\x01', &kc, &mods), "ctrl-A rejected");
    EXPECT(!ascii_to_hid('\x7F', &kc, &mods), "DEL rejected");
}

static void test_all_printable_accepted(void) {
    /* Every printable ASCII codepoint plus tab must be representable.
     * This is a regression net: catches any single missing table entry. */
    uint8_t kc, mods;
    EXPECT(ascii_to_hid('\t', &kc, &mods), "tab accepted");
    for (int c = 0x20; c <= 0x7E; c++) {
        EXPECT(ascii_to_hid((char)c, &kc, &mods), "printable accepted");
    }
}

TEST_MAIN_BEGIN() {
    RUN_TEST(test_lowercase_letters);
    RUN_TEST(test_uppercase_letters);
    RUN_TEST(test_digits);
    RUN_TEST(test_shifted_digit_symbols);
    RUN_TEST(test_space_and_tab);
    RUN_TEST(test_punctuation);
    RUN_TEST(test_control_chars_rejected);
    RUN_TEST(test_all_printable_accepted);
    TEST_MAIN_END();
}
