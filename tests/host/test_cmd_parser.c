#include "test_framework.h"
#include "cmd_parser.h"
#include "hid_modifiers.h"
#include <string.h>

static void test_string_command(void) {
    char line[] = "STRING Hello world";
    command_t cmd;
    EXPECT(cmd_parse(line, &cmd) == CMD_OK, "STRING parses OK");
    EXPECT_EQ_INT(cmd.kind, CMD_STRING, "kind=STRING");
    EXPECT_STR_EQ(cmd.text, "Hello world", "text payload preserved");
}

static void test_string_empty_payload(void) {
    char line[] = "STRING";
    command_t cmd;
    EXPECT(cmd_parse(line, &cmd) == CMD_OK, "bare STRING is OK");
    EXPECT_EQ_INT(cmd.kind, CMD_STRING, "kind=STRING");
    EXPECT_STR_EQ(cmd.text, "", "empty text");
}

static void test_string_keeps_internal_spaces(void) {
    char line[] = "STRING  two  spaces  ";
    command_t cmd;
    EXPECT(cmd_parse(line, &cmd) == CMD_OK, "STRING parses OK");
    EXPECT_STR_EQ(cmd.text, " two  spaces  ", "preserves spaces after first");
}

static void test_key_named(void) {
    char line[] = "KEY ENTER";
    command_t cmd;
    EXPECT(cmd_parse(line, &cmd) == CMD_OK, "KEY ENTER OK");
    EXPECT_EQ_INT(cmd.kind, CMD_KEY, "kind=KEY");
    EXPECT_EQ_INT(cmd.hid_keycode, 0x28, "ENTER keycode 0x28");
}

static void test_key_unknown(void) {
    char line[] = "KEY ZQRX";
    command_t cmd;
    EXPECT(cmd_parse(line, &cmd) == CMD_ERR_ARG, "unknown KEY name -> ERR ARG");
}

static void test_raw_hex(void) {
    char line[] = "RAW 0x39";
    command_t cmd;
    EXPECT(cmd_parse(line, &cmd) == CMD_OK, "RAW 0x39 OK");
    EXPECT_EQ_INT(cmd.kind, CMD_RAW, "kind=RAW");
    EXPECT_EQ_INT(cmd.hid_keycode, 0x39, "raw value 0x39");
}

static void test_raw_decimal_or_hex_no_prefix(void) {
    char line1[] = "RAW 39";
    command_t cmd;
    EXPECT(cmd_parse(line1, &cmd) == CMD_OK, "RAW 39 OK (decimal-as-hex 0x39)");
    EXPECT_EQ_INT(cmd.hid_keycode, 0x39, "39 parsed as hex");
}

static void test_raw_out_of_range(void) {
    char line[] = "RAW 0x1FF";
    command_t cmd;
    EXPECT(cmd_parse(line, &cmd) == CMD_ERR_ARG, "RAW > 0xFF -> ERR ARG");
}

static void test_mod_with_key(void) {
    char line[] = "MOD CTRL+ALT KEY DELETE";
    command_t cmd;
    EXPECT(cmd_parse(line, &cmd) == CMD_OK, "MOD CTRL+ALT KEY DELETE OK");
    EXPECT_EQ_INT(cmd.kind, CMD_MOD, "kind=MOD");
    EXPECT_EQ_INT(cmd.mod_inner_kind, CMD_KEY, "inner=KEY");
    EXPECT_EQ_INT(cmd.mod_mask, HID_MOD_LCTRL | HID_MOD_LALT, "mask=CTRL|ALT");
    EXPECT_EQ_INT(cmd.hid_keycode, 0x4C, "DELETE keycode 0x4C");
}

static void test_mod_with_raw(void) {
    char line[] = "MOD GUI RAW 0x06";
    command_t cmd;
    EXPECT(cmd_parse(line, &cmd) == CMD_OK, "MOD GUI RAW 0x06 OK");
    EXPECT_EQ_INT(cmd.mod_mask, HID_MOD_LGUI, "mask=GUI");
    EXPECT_EQ_INT(cmd.mod_inner_kind, CMD_RAW, "inner=RAW");
    EXPECT_EQ_INT(cmd.hid_keycode, 0x06, "0x06");
}

static void test_delay(void) {
    char line[] = "DELAY 250";
    command_t cmd;
    EXPECT(cmd_parse(line, &cmd) == CMD_OK, "DELAY 250 OK");
    EXPECT_EQ_INT(cmd.kind, CMD_DELAY, "kind=DELAY");
    EXPECT_EQ_INT(cmd.delay_ms, 250, "ms=250");
}

static void test_delay_too_large(void) {
    char line[] = "DELAY 10000";
    command_t cmd;
    EXPECT(cmd_parse(line, &cmd) == CMD_ERR_ARG, "DELAY > 5000 -> ERR ARG");
}

static void test_comment(void) {
    char line[] = "# this is a comment";
    command_t cmd;
    EXPECT(cmd_parse(line, &cmd) == CMD_OK, "comment OK");
    EXPECT_EQ_INT(cmd.kind, CMD_COMMENT, "kind=COMMENT");
}

static void test_unknown_command(void) {
    char line[] = "XYZZY whatever";
    command_t cmd;
    EXPECT(cmd_parse(line, &cmd) == CMD_ERR_UNKNOWN, "unknown -> ERR UNKNOWN");
}

static void test_case_insensitive_keyword(void) {
    char line[] = "string Hello";
    command_t cmd;
    EXPECT(cmd_parse(line, &cmd) == CMD_OK, "lowercase keyword accepted");
    EXPECT_EQ_INT(cmd.kind, CMD_STRING, "kind=STRING");
    EXPECT_STR_EQ(cmd.text, "Hello", "payload");
}

static void test_mod_empty_token_rejected(void) {
    char line1[] = "MOD + KEY ENTER";
    command_t cmd;
    EXPECT(cmd_parse(line1, &cmd) == CMD_ERR_ARG, "lone + in MOD -> ERR ARG");
    char line2[] = "MOD CTRL+ KEY ENTER";
    EXPECT(cmd_parse(line2, &cmd) == CMD_ERR_ARG, "trailing + -> ERR ARG");
    char line3[] = "MOD +CTRL KEY ENTER";
    EXPECT(cmd_parse(line3, &cmd) == CMD_ERR_ARG, "leading + -> ERR ARG");
    char line4[] = "MOD CTRL++SHIFT KEY ENTER";
    EXPECT(cmd_parse(line4, &cmd) == CMD_ERR_ARG, "consecutive + -> ERR ARG");
}

static void test_mod_single_mod_no_plus(void) {
    char line[] = "MOD ALT KEY DELETE";
    command_t cmd;
    EXPECT(cmd_parse(line, &cmd) == CMD_OK, "single mod (no +) OK");
    EXPECT_EQ_INT(cmd.mod_mask, HID_MOD_LALT, "mask=ALT only");
    EXPECT_EQ_INT(cmd.mod_inner_kind, CMD_KEY, "inner=KEY");
    EXPECT_EQ_INT(cmd.hid_keycode, 0x4C, "DELETE keycode");
}

static void test_delay_boundaries(void) {
    char line0[] = "DELAY 0";
    command_t cmd;
    EXPECT(cmd_parse(line0, &cmd) == CMD_ERR_ARG, "DELAY 0 -> ERR ARG");
    char line1[] = "DELAY 1";
    EXPECT(cmd_parse(line1, &cmd) == CMD_OK, "DELAY 1 OK");
    EXPECT_EQ_INT(cmd.delay_ms, 1, "ms=1");
    char line2[] = "DELAY 5000";
    EXPECT(cmd_parse(line2, &cmd) == CMD_OK, "DELAY 5000 OK");
    EXPECT_EQ_INT(cmd.delay_ms, 5000, "ms=5000");
    char line3[] = "DELAY 5001";
    EXPECT(cmd_parse(line3, &cmd) == CMD_ERR_ARG, "DELAY 5001 -> ERR ARG");
}

static void test_delay_trailing_garbage(void) {
    char line[] = "DELAY 100abc";
    command_t cmd;
    EXPECT(cmd_parse(line, &cmd) == CMD_ERR_ARG, "DELAY with trailing garbage -> ERR ARG");
}

TEST_MAIN_BEGIN() {
    RUN_TEST(test_string_command);
    RUN_TEST(test_string_empty_payload);
    RUN_TEST(test_string_keeps_internal_spaces);
    RUN_TEST(test_key_named);
    RUN_TEST(test_key_unknown);
    RUN_TEST(test_raw_hex);
    RUN_TEST(test_raw_decimal_or_hex_no_prefix);
    RUN_TEST(test_raw_out_of_range);
    RUN_TEST(test_mod_with_key);
    RUN_TEST(test_mod_with_raw);
    RUN_TEST(test_delay);
    RUN_TEST(test_delay_too_large);
    RUN_TEST(test_comment);
    RUN_TEST(test_unknown_command);
    RUN_TEST(test_case_insensitive_keyword);
    RUN_TEST(test_mod_empty_token_rejected);
    RUN_TEST(test_mod_single_mod_no_plus);
    RUN_TEST(test_delay_boundaries);
    RUN_TEST(test_delay_trailing_garbage);
    TEST_MAIN_END();
}
