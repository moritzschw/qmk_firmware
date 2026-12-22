#include "keyboard_report_util.hpp"
#include "test_common.hpp"
#include "test_fixture.hpp"
#include "test_keymap_key.hpp"
extern "C" {
#include "subject.h"
#include "bindings.h"
#include "eeconfig.h"
#include "process_key_lock.h"
}
using ::testing::_;
using ::testing::AnyNumber;
using ::testing::AnyOf;
using ::testing::InSequence;
class Mo : public TestFixture {
   public:
    void SetUp() override {
        TestDriver driver;
        EXPECT_CALL(driver, send_keyboard_mock(_)).Times(AnyNumber());
        cancel_key_lock();
        caps_word_off();
        clear_mods();
        clear_weak_mods();
        clear_oneshot_mods();
        oneshot_enable();
        capsword_enabled = true;
        default_layer_set(1);
    }
    void TearDown() override {
        TestDriver driver;
        EXPECT_CALL(driver, send_keyboard_mock(_)).Times(AnyNumber());
        cancel_key_lock();
        caps_word_off();
        default_layer_set(1);
    }
};
struct Punct {
    uint16_t key;
    uint8_t  hid;
    bool     shift;
    bool     continues;
};
class Punctuation : public Mo, public ::testing::WithParamInterface<Punct> {};
TEST_P(Punctuation, ActiveReportAndContinuation) {
    auto       p = GetParam();
    TestDriver driver;
    KeymapKey  key(0, 0, 0, p.key), a(0, 1, 0, KC_A);
    set_keymap({key, a});
    EXPECT_CALL(driver, send_keyboard_mock(AnyOf(KeyboardReport(), KeyboardReport(KC_LSFT)))).Times(AnyNumber());
    {
        InSequence seq;
        EXPECT_CALL(driver, send_keyboard_mock((p.shift ? KeyboardReport(KC_LSFT, p.hid) : KeyboardReport(p.hid))));
        EXPECT_CALL(driver, send_keyboard_mock((p.continues ? KeyboardReport(KC_LSFT, KC_A) : KeyboardReport(KC_A))));
    }
    caps_word_on();
    tap_key(key);
    EXPECT_EQ(is_caps_word_on(), p.continues);
    tap_key(a);
    VERIFY_AND_CLEAR(driver);
}
TEST_P(Punctuation, InactiveReport) {
    auto       p = GetParam();
    TestDriver driver;
    KeymapKey  key(0, 0, 0, p.key);
    set_keymap({key});
    bool shift = p.key == DE_UNDS || p.key == DE_QUES || p.key == DE_COLN;
    EXPECT_CALL(driver, send_keyboard_mock(AnyOf(KeyboardReport(), KeyboardReport(KC_LSFT)))).Times(AnyNumber());
    EXPECT_CALL(driver, send_keyboard_mock((shift ? KeyboardReport(KC_LSFT, p.hid) : KeyboardReport(p.hid))));
    tap_key(key);
    EXPECT_FALSE(is_caps_word_on());
    EXPECT_EQ(get_mods() | get_weak_mods() | get_oneshot_mods(), 0);
    VERIFY_AND_CLEAR(driver);
}
INSTANTIATE_TEST_CASE_P(German, Punctuation, ::testing::Values(Punct{DE_DOT, KC_DOT, false, true}, Punct{DE_SS, KC_MINS, false, true}, Punct{DE_UNDS, KC_SLSH, true, true}, Punct{DE_MINS, KC_SLSH, true, true}, Punct{DE_QUES, KC_MINS, true, true}, Punct{DE_COLN, KC_DOT, true, false}, Punct{KC_SPC, KC_SPC, false, false}));
struct Symbol {
    uint16_t key;
    uint8_t  hid, mod;
};
class Symbols : public Mo, public ::testing::WithParamInterface<Symbol> {};
TEST_P(Symbols, LowerReportReleaseAndNormalTyping) {
    auto       p = GetParam();
    TestDriver driver;
    KeymapKey  lower(0, 0, 0, MO(6)), key(6, 1, 0, p.key), a(0, 2, 0, KC_A);
    set_keymap({lower, key, a});
    EXPECT_CALL(driver, send_keyboard_mock(AnyOf(KeyboardReport(), KeyboardReport(KC_LSFT), KeyboardReport(KC_RALT)))).Times(AnyNumber());
    {
        InSequence seq;
        EXPECT_CALL(driver, send_keyboard_mock((p.mod ? KeyboardReport(p.mod == MOD_BIT(KC_RALT) ? KC_RALT : KC_LSFT, p.hid) : KeyboardReport(p.hid))));
        EXPECT_REPORT(driver, (KC_A));
    }
    lower.press();
    run_one_scan_loop();
    EXPECT_TRUE(layer_state_is(6));
    tap_key(key);
    EXPECT_EQ(get_mods() | get_weak_mods() | get_oneshot_mods(), 0);
    lower.release();
    run_one_scan_loop();
    EXPECT_FALSE(layer_state_is(6));
    tap_key(a);
    VERIFY_AND_CLEAR(driver);
}
INSTANTIATE_TEST_CASE_P(German, Symbols, ::testing::Values(Symbol{SYMBOL_0, KC_Q, MOD_BIT(KC_RALT)}, Symbol{SYMBOL_1, KC_NUHS, 0}, Symbol{SYMBOL_2, KC_6, MOD_BIT(KC_LSFT)}, Symbol{SYMBOL_3, KC_RBRC, MOD_BIT(KC_LSFT)}, Symbol{SYMBOL_4, KC_8, MOD_BIT(KC_LSFT)}, Symbol{SYMBOL_5, KC_9, MOD_BIT(KC_LSFT)}));
TEST_F(Mo, PermissionControlsPersistWithoutActivating) {
    TestDriver driver;
    KeymapKey  on(0, 0, 0, MY_CWON), off(0, 1, 0, MY_CWOF), toggle(0, 2, 0, CW_TOGG);
    set_keymap({on, off, toggle});
    EXPECT_NO_REPORT(driver);
    capsword_enabled = false;
    on.press();
    run_one_scan_loop();
    EXPECT_FALSE(capsword_enabled);
    on.release();
    run_one_scan_loop();
    EXPECT_TRUE(capsword_enabled);
    EXPECT_FALSE(is_caps_word_on());
    EXPECT_TRUE(eeconfig_read_user() & 1);
    tap_key(toggle);
    EXPECT_TRUE(is_caps_word_on());
    tap_key(off);
    EXPECT_FALSE(capsword_enabled);
    EXPECT_FALSE(is_caps_word_on());
    EXPECT_FALSE(eeconfig_read_user() & 1);
    tap_key(toggle);
    EXPECT_FALSE(is_caps_word_on());
    VERIFY_AND_CLEAR(driver);
}
TEST_F(Mo, GestureRequiresPermissionAndExactShiftMask) {
    TestDriver driver;
    EXPECT_CALL(driver, send_keyboard_mock(_)).Times(AnyNumber());
    keyrecord_t r   = {};
    r.event.pressed = true;
    for (bool allowed : {false, true})
        for (uint8_t mods : {uint8_t(MOD_MASK_SHIFT), uint8_t(MOD_MASK_SHIFT | MOD_BIT(KC_LCTL)), uint8_t(MOD_BIT(KC_LSFT))}) {
            caps_word_off();
            capsword_enabled = allowed;
            set_mods(mods);
            clear_oneshot_mods();
            EXPECT_TRUE(process_record_user(KC_A, &r));
            EXPECT_EQ(is_caps_word_on(), allowed && mods == MOD_MASK_SHIFT);
        }
    caps_word_off();
    clear_mods();
    set_oneshot_mods(MOD_MASK_SHIFT);
    capsword_enabled = true;
    EXPECT_TRUE(process_record_user(KC_BSPC, &r));
    EXPECT_TRUE(is_caps_word_on());
    caps_word_off();
    clear_oneshot_mods();
    VERIFY_AND_CLEAR(driver);
}
TEST_F(Mo, DisabledFnPositionsBlockLayerFallback) {
    const uint16_t keys[] = {DISABLED_FN_KEYS};
    for (auto key : keys)
        EXPECT_EQ(key, KC_NO);
}
TEST_F(Mo, SavingActiveSettingsPreservesLegacyBits) {
    TestDriver driver;
    EXPECT_NO_REPORT(driver);
    eeconfig_update_user(0x0c);
    keyboard_post_init_user();
    setCapsWord(true, true);
    EXPECT_EQ(eeconfig_read_user(), 0x0du);
    setOneShot(true, true);
    EXPECT_EQ(eeconfig_read_user(), 0x0fu);
    VERIFY_AND_CLEAR(driver);
}
TEST_F(Mo, StartupRestoresAllFlagCombinationsWithoutChangingStoredValues) {
    TestDriver driver;
    EXPECT_CALL(driver, send_keyboard_mock(_)).Times(AnyNumber());
    for (uint32_t raw = 0; raw < 16; ++raw)
        for (bool os : {false, true}) {
            if (os)
                oneshot_enable();
            else
                oneshot_disable();
            eeconfig_update_user(raw);
            keymap_config_t saved;
            eeconfig_read_keymap(&saved);
            default_layer_set(4);
            caps_word_on();
            keyboard_post_init_user();
            EXPECT_EQ(capsword_enabled, bool(raw & 1));
            EXPECT_EQ(oneshot_enabled, os);
            EXPECT_EQ(bool(user_config.autocorrect), bool(raw & 4));
            EXPECT_EQ(bool(user_config.autoshift), bool(raw & 8));
            EXPECT_FALSE(is_caps_word_on());
            EXPECT_EQ(eeconfig_read_user(), raw);
            keymap_config_t after;
            eeconfig_read_keymap(&after);
            EXPECT_EQ(after.raw, saved.raw);
            EXPECT_EQ(default_layer_state, 4u);
        }
    VERIFY_AND_CLEAR(driver);
}
TEST_F(Mo, ResetChoosesQwertzAndEnabledInactiveCapsWord) {
    TestDriver driver;
    EXPECT_NO_REPORT(driver);
    eeconfig_init_user();
    EXPECT_EQ(default_layer_state, 4u);
    EXPECT_EQ(eeconfig_read_default_layer(), 4u);
    EXPECT_TRUE(capsword_enabled);
    EXPECT_FALSE(is_caps_word_on());
    EXPECT_TRUE(is_oneshot_enabled());
    EXPECT_EQ(eeconfig_read_user(), 3u);
    VERIFY_AND_CLEAR(driver);
}
class Persistence : public Mo, public ::testing::WithParamInterface<uint16_t> {};
TEST_P(Persistence, SelectionSavesOnReleaseAndPreservesOverlayAndUserConfig) {
    TestDriver driver;
    EXPECT_NO_REPORT(driver);
    auto      keycode = GetParam();
    KeymapKey key(0, 0, 0, keycode);
    set_keymap({key});
    eeconfig_update_default_layer(1);
    eeconfig_update_user(5);
    key.press();
    run_one_scan_loop();
    EXPECT_EQ(default_layer_state, 1u);
    EXPECT_EQ(eeconfig_read_default_layer(), 1u);
    key.release();
    run_one_scan_loop();
    uint32_t expected = 1u << QK_PERSISTENT_DEF_LAYER_GET_LAYER(keycode);
    EXPECT_EQ(default_layer_state, expected);
    EXPECT_EQ(eeconfig_read_default_layer(), expected);
    EXPECT_EQ(eeconfig_read_user(), 5u);
    layer_on(3);
    auto overlays = layer_state;
    default_layer_set(1);
    default_layer_set(eeconfig_read_default_layer());
    keyboard_post_init_user();
    EXPECT_EQ(default_layer_state, expected);
    EXPECT_EQ(layer_state, overlays);
    VERIFY_AND_CLEAR(driver);
}
INSTANTIATE_TEST_CASE_P(Bases, Persistence, ::testing::Values(PERM_QWERTZ, PERM_QWERTY, PERM_DVORAK));
TEST_F(Mo, OneshotControlsAndStartupIndicatorFollowQmk) {
    TestDriver driver;
    KeymapKey  on(0, 0, 0, MY_OSON), off(0, 1, 0, MY_OSOF);
    set_keymap({on, off});
    EXPECT_NO_REPORT(driver);
    tap_key(off);
    EXPECT_FALSE(is_oneshot_enabled());
    EXPECT_FALSE(oneshot_enabled);
    keyboard_post_init_user();
    EXPECT_FALSE(oneshot_enabled);
    tap_key(on);
    EXPECT_TRUE(is_oneshot_enabled());
    EXPECT_TRUE(oneshot_enabled);
    keyboard_post_init_user();
    EXPECT_TRUE(oneshot_enabled);
    VERIFY_AND_CLEAR(driver);
}
TEST_F(Mo, ShiftTapDancesRespectPermissionAndKeepDoubleTapCapsLock) {
    TestDriver driver;
    EXPECT_CALL(driver, send_keyboard_mock(_)).Times(AnyNumber());
    KeymapKey left(0, 0, 0, TD(0)), right(0, 1, 0, TD(1));
    set_keymap({left, right});
    capsword_enabled = false;
    left.press();
    run_one_scan_loop();
    right.press();
    idle_for(TAPPING_TERM + 10);
    left.release();
    run_one_scan_loop();
    right.release();
    run_one_scan_loop();
    EXPECT_FALSE(is_caps_word_on());
    idle_for(TAPPING_TERM + 1);
    capsword_enabled = true;
    left.press();
    run_one_scan_loop();
    right.press();
    idle_for(TAPPING_TERM + 10);
    left.release();
    run_one_scan_loop();
    right.release();
    run_one_scan_loop();
    EXPECT_TRUE(is_caps_word_on());
    caps_word_off();
    idle_for(TAPPING_TERM + 1);
    VERIFY_AND_CLEAR(driver);
    EXPECT_CALL(driver, send_keyboard_mock(KeyboardReport())).Times(AnyNumber());
    EXPECT_REPORT(driver, (KC_CAPS));
    tap_key(left);
    tap_key(left);
    idle_for(TAPPING_TERM + 1);
    VERIFY_AND_CLEAR(driver);
}
TEST_F(Mo, ShiftInversionAndTimeoutRemain) {
    TestDriver driver;
    KeymapKey  shift(0, 0, 0, KC_LSFT), a(0, 1, 0, KC_A);
    set_keymap({shift, a});
    EXPECT_CALL(driver, send_keyboard_mock(AnyOf(KeyboardReport(), KeyboardReport(KC_LSFT)))).Times(AnyNumber());
    {
        InSequence seq;
        EXPECT_REPORT(driver, (KC_A));
        EXPECT_REPORT(driver, (KC_LSFT, KC_A));
    }
    caps_word_on();
    shift.press();
    run_one_scan_loop();
    tap_key(a);
    shift.release();
    run_one_scan_loop();
    tap_key(a);
    EXPECT_TRUE(is_caps_word_on());
    idle_for(CAPS_WORD_IDLE_TIMEOUT + 10);
    EXPECT_FALSE(is_caps_word_on());
    VERIFY_AND_CLEAR(driver);
}
TEST_F(Mo, OrdinaryShiftBackspaceStillSendsDeleteAndReleases) {
    TestDriver driver;
    KeymapKey  shift(0, 0, 0, KC_LSFT), backspace(0, 1, 0, KC_BSPC), a(0, 2, 0, KC_A);
    set_keymap({shift, backspace, a});
    EXPECT_CALL(driver, send_keyboard_mock(AnyOf(KeyboardReport(), KeyboardReport(KC_LSFT)))).Times(AnyNumber());
    {
        InSequence seq;
        EXPECT_REPORT(driver, (KC_DEL));
        EXPECT_REPORT(driver, (KC_A));
    }
    shift.press();
    run_one_scan_loop();
    backspace.press();
    run_one_scan_loop();
    shift.release();
    run_one_scan_loop();
    backspace.release();
    run_one_scan_loop();
    tap_key(a);
    EXPECT_EQ(get_mods() | get_weak_mods() | get_oneshot_mods(), 0);
    VERIFY_AND_CLEAR(driver);
}
static int      changed_count, watching_count;
static bool     changed_value, watching_value;
extern "C" void key_lock_changed_user(bool on) {
    ++changed_count;
    changed_value = on;
}
extern "C" void key_lock_watching_changed_user(bool on) {
    ++watching_count;
    watching_value = on;
}
TEST_F(Mo, KeyLockCallbacksSurviveUpstreamMerge) {
    TestDriver driver;
    EXPECT_NO_REPORT(driver);
    changed_count = watching_count = 0;
    keyrecord_t r                  = {};
    r.event.pressed                = true;
    uint16_t code                  = QK_LOCK;
    EXPECT_FALSE(process_key_lock(&code, &r));
    EXPECT_EQ(watching_count, 1);
    EXPECT_TRUE(watching_value);
    code = KC_A;
    EXPECT_TRUE(process_key_lock(&code, &r));
    EXPECT_EQ(changed_count, 1);
    EXPECT_TRUE(changed_value);
    EXPECT_FALSE(watching_value);
    r.event.pressed = false;
    EXPECT_FALSE(process_key_lock(&code, &r));
    r.event.pressed = true;
    code            = KC_A;
    EXPECT_FALSE(process_key_lock(&code, &r));
    EXPECT_EQ(changed_count, 2);
    EXPECT_FALSE(changed_value);
    EXPECT_FALSE(watching_value);
    r.event.pressed = false;
    EXPECT_TRUE(process_key_lock(&code, &r));
    VERIFY_AND_CLEAR(driver);
}
TEST_F(Mo, UpstreamCancelClearsAllFourKeyStateWords) {
    TestDriver driver;
    EXPECT_NO_REPORT(driver);
    keyrecord_t r = {};
    for (uint16_t locked : {uint16_t(0x04), uint16_t(0x45), uint16_t(0x85), uint16_t(0xc5)}) {
        r.event.pressed = true;
        uint16_t code   = QK_LOCK;
        EXPECT_FALSE(process_key_lock(&code, &r));
        code = locked;
        EXPECT_TRUE(process_key_lock(&code, &r));
        r.event.pressed = false;
        EXPECT_FALSE(process_key_lock(&code, &r));
    }
    cancel_key_lock();
    for (uint16_t locked : {uint16_t(0x04), uint16_t(0x45), uint16_t(0x85), uint16_t(0xc5)}) {
        uint16_t code = locked;
        EXPECT_TRUE(process_key_lock(&code, &r));
    }
    VERIFY_AND_CLEAR(driver);
}
TEST_F(Mo, GermanUmlautModTapStillTapsWithoutControl) {
    TestDriver driver;
    KeymapKey  key(0, 0, 0, UMLAUT_MOD_TAP);
    set_keymap({key});
    EXPECT_CALL(driver, send_keyboard_mock(KeyboardReport())).Times(AnyNumber());
    EXPECT_REPORT(driver, (KC_QUOT));
    tap_key(key);
    idle_for(TAPPING_TERM + 10);
    EXPECT_EQ(get_mods() | get_weak_mods(), 0);
    VERIFY_AND_CLEAR(driver);
}
TEST_F(Mo, GermanUmlautModTapStillHoldsRightControl) {
    TestDriver driver;
    KeymapKey  key(0, 0, 0, UMLAUT_MOD_TAP), a(0, 1, 0, KC_A);
    set_keymap({key, a});
    EXPECT_CALL(driver, send_keyboard_mock(AnyOf(KeyboardReport(), KeyboardReport(KC_RCTL)))).Times(AnyNumber());
    EXPECT_REPORT(driver, (KC_RCTL, KC_A));
    key.press();
    idle_for(TAPPING_TERM + 10);
    EXPECT_EQ(get_mods(), MOD_BIT(KC_RCTL));
    tap_key(a);
    key.release();
    run_one_scan_loop();
    EXPECT_EQ(get_mods() | get_weak_mods(), 0);
    VERIFY_AND_CLEAR(driver);
}

TEST_F(Mo, DisplayControlsWithoutOledAreConsumedWithoutReports) {
    TestDriver driver;
    KeymapKey  on(0, 0, 0, DSP_ON), off(0, 1, 0, DSP_OFF), plus(0, 2, 0, DSP_PLS), minus(0, 3, 0, DSP_MNS), a(0, 4, 0, KC_A);
    set_keymap({on, off, plus, minus, a});
    EXPECT_NO_REPORT(driver);
    tap_key(on);
    tap_key(off);
    tap_key(plus);
    tap_key(minus);
    VERIFY_AND_CLEAR(driver);
    EXPECT_CALL(driver, send_keyboard_mock(KeyboardReport())).Times(AnyNumber());
    EXPECT_REPORT(driver, (KC_A));
    tap_key(a);
    VERIFY_AND_CLEAR(driver);
}
TEST_F(Mo, BothTriLayerCombinationsRemainAvailableWithoutOled) {
    TestDriver driver;
    EXPECT_NO_REPORT(driver);
    layer_on(6);
    layer_on(7);
    EXPECT_TRUE(layer_state_is(8));
    layer_off(7);
    EXPECT_FALSE(layer_state_is(8));
    layer_off(6);
    layer_on(3);
    layer_on(4);
    EXPECT_TRUE(layer_state_is(5));
    layer_off(4);
    EXPECT_FALSE(layer_state_is(5));
    layer_off(3);
    EXPECT_EQ(layer_state, 0u);
    VERIFY_AND_CLEAR(driver);
}
