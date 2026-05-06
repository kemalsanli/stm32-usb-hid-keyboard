#include "test_framework.h"
#include "hid_layout.h"
#include "hid_modifiers.h"

static void test_default_is_tr(void) {
    /* Boot default is Türkçe Q. */
    EXPECT_EQ_INT(hid_layout_get(), HID_LAYOUT_TR, "boot default = TR");
}

static void test_tr_dotted_i_overridden(void) {
    /* The whole point of the TR layout: ASCII 'i' (dotted) lives at the
     * apostrophe position (0x34) on Türkçe Q rather than at 0x0C. */
    hid_layout_set(HID_LAYOUT_TR);
    uint8_t kc = 0, mods = 0;
    EXPECT(hid_layout_translate('i', &kc, &mods), "TR 'i' translates");
    EXPECT_EQ_INT(kc,   0x34, "TR 'i' keycode = 0x34");
    EXPECT_EQ_INT(mods, 0,    "TR 'i' no modifier");

    EXPECT(hid_layout_translate('I', &kc, &mods), "TR 'I' translates");
    EXPECT_EQ_INT(kc,   0x34,           "TR 'I' keycode = 0x34");
    EXPECT_EQ_INT(mods, HID_MOD_LSHIFT, "TR 'I' = shift+0x34");
}

static void test_tr_other_letters_fallback_to_us(void) {
    /* Non-overridden letters should match the US table. */
    hid_layout_set(HID_LAYOUT_TR);
    uint8_t kc, mods;
    EXPECT(hid_layout_translate('a', &kc, &mods), "TR 'a' OK");
    EXPECT_EQ_INT(kc,   0x04, "TR 'a' keycode = 0x04 (fallback)");
    EXPECT_EQ_INT(mods, 0,    "TR 'a' no mod");

    EXPECT(hid_layout_translate('Z', &kc, &mods), "TR 'Z' OK");
    EXPECT_EQ_INT(kc,   0x1D,           "TR 'Z' keycode = 0x1D");
    EXPECT_EQ_INT(mods, HID_MOD_LSHIFT, "TR 'Z' = shift");

    EXPECT(hid_layout_translate(' ', &kc, &mods), "TR space OK");
    EXPECT_EQ_INT(kc,   0x2C, "TR space = 0x2C");

    EXPECT(hid_layout_translate('1', &kc, &mods), "TR '1' OK");
    EXPECT_EQ_INT(kc,   0x1E, "TR '1' = 0x1E");
}

static void test_us_dotted_i_at_0x0c(void) {
    /* Switching back to US should restore the original ASCII 'i' = 0x0C. */
    hid_layout_set(HID_LAYOUT_US);
    uint8_t kc, mods;
    EXPECT(hid_layout_translate('i', &kc, &mods), "US 'i' OK");
    EXPECT_EQ_INT(kc,   0x0C, "US 'i' keycode = 0x0C");
    EXPECT_EQ_INT(mods, 0,    "US 'i' no mod");

    EXPECT(hid_layout_translate('I', &kc, &mods), "US 'I' OK");
    EXPECT_EQ_INT(kc,   0x0C,           "US 'I' = 0x0C");
    EXPECT_EQ_INT(mods, HID_MOD_LSHIFT, "US 'I' = shift");
}

static void test_control_chars_rejected_in_both_layouts(void) {
    uint8_t kc, mods;
    hid_layout_set(HID_LAYOUT_TR);
    EXPECT(!hid_layout_translate('\n', &kc, &mods), "TR LF rejected");
    EXPECT(!hid_layout_translate('\r', &kc, &mods), "TR CR rejected");
    hid_layout_set(HID_LAYOUT_US);
    EXPECT(!hid_layout_translate('\n', &kc, &mods), "US LF rejected");
    EXPECT(!hid_layout_translate('\r', &kc, &mods), "US CR rejected");
}

static void test_set_get_round_trip(void) {
    hid_layout_set(HID_LAYOUT_US);
    EXPECT_EQ_INT(hid_layout_get(), HID_LAYOUT_US, "set US, get US");
    hid_layout_set(HID_LAYOUT_TR);
    EXPECT_EQ_INT(hid_layout_get(), HID_LAYOUT_TR, "set TR, get TR");
}

TEST_MAIN_BEGIN() {
    RUN_TEST(test_default_is_tr);
    RUN_TEST(test_tr_dotted_i_overridden);
    RUN_TEST(test_tr_other_letters_fallback_to_us);
    RUN_TEST(test_us_dotted_i_at_0x0c);
    RUN_TEST(test_control_chars_rejected_in_both_layouts);
    RUN_TEST(test_set_get_round_trip);
    TEST_MAIN_END();
}
