#include "dynamic_qmk.h"
#include "dynamic_core.h"
#include "dynamic_links.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static uint8_t mods, last_registered, last_unregistered;
static unsigned registrations, releases;
uint8_t get_mods(void) { return mods; }
uint8_t get_weak_mods(void) { return 0; }
uint8_t get_oneshot_mods(void) { return 0; }
void register_code(uint8_t keycode) { registrations++; last_registered = keycode; }
void unregister_code(uint8_t keycode) { releases++; last_unregistered = keycode; }

static bool event(uint16_t code, uint8_t position, bool pressed, bool active, uint8_t taps) {
    keyrecord_t record = {.event = {.key = {0, position}, .pressed = pressed}, .tap = {taps}};
    return dynamic_typing_process(code, &record, active);
}

static void reset(void) {
    mods = 0;
    event(KC_NO, 0, true, false, 0);
    event(KC_NO, 0, true, true, 0);
    dynamic_typing_reset();
    registrations = releases = 0;
}

static uint8_t output(char character) {
    return character == '\'' ? KC_QUOT : character == '-' ? KC_MINS : KC_A + character - 'a';
}

static uint8_t link_for(uint8_t slot) {
    for (uint8_t code = KC_A; code <= KC_Z; code++) if (dynamic_slot(code) == slot) return code;
    assert(false);
    return 0;
}

int main(void) {
    char initial[38], before[38], after[38], expected[38];
    reset();
    dt_mapping(initial);
    assert(event(KC_W, 0, true, false, 0));
    assert(registrations == 0);

    reset();
    assert(!event(KC_W, 0, true, true, 0));
    uint8_t first = output(initial[0]);
    assert(last_registered == first);
    dt_mapping(before);
    assert(!event(KC_F, 1, true, true, 0));
    assert(last_registered == output(before[1]));
    assert(!event(KC_W, 0, false, false, 0));
    assert(last_unregistered == first);
    assert(!event(KC_F, 1, false, false, 0));
    assert(last_unregistered == output(before[1]));
    assert(releases == 2);

    reset();
    mods = MOD_MASK_SHIFT;
    assert(event(KC_LSFT, 4, true, true, 0));
    assert(!event(KC_W, 0, true, true, 0));
    assert(last_registered == output(initial[0]));
    assert(!event(KC_W, 0, false, true, 0));
    dt_mapping(before);
    assert(!event(KC_F, 1, true, true, 0));
    assert(last_registered == output(before[1]));
    assert(!event(KC_F, 1, false, true, 0));

    reset();
    mods = MOD_MASK_CTRL;
    assert(event(KC_LCTL, 4, true, true, 0));
    assert(event(KC_W, 0, true, true, 0));
    assert(registrations == 0);
    mods = 0;
    assert(event(KC_LCTL, 4, false, true, 0));
    dt_mapping(after);
    assert(memcmp(initial, after, 38) == 0);

    reset();
    assert(!event(KC_W, 0, true, true, 0));
    assert(!event(KC_W, 0, false, true, 0));
    dt_mapping(before);
    assert(event(KC_LEFT, 4, true, true, 0));
    dt_mapping(after);
    assert(memcmp(initial, after, 38) == 0);
    assert(!event(KC_W, 0, true, true, 0));
    assert(!event(KC_W, 0, false, true, 0));
    dt_mapping(before);
    assert(event(QK_LAYER_TAP | KC_SPC, 4, true, true, 0));
    dt_mapping(after);
    assert(memcmp(before, after, 38) == 0);
    assert(!event(QK_LAYER_TAP | KC_SPC, 4, true, true, 1));
    assert(!event(QK_LAYER_TAP | KC_SPC, 4, false, true, 1));
    dt_mapping(after);
    assert(memcmp(initial, after, 38) == 0);
    assert(event(QK_LAYER_TAP | KC_BSPC, 4, true, true, 1));
    dt_mapping(after);
    assert(memcmp(before, after, 38) == 0);

    reset();
    assert(!event(QK_LAYER_TAP | KC_ESC, 4, true, true, 1));
    assert(!event(KC_W, 0, true, true, 0));
    assert(registrations == 1 && last_registered == KC_W);
    assert(!event(KC_W, 0, false, true, 0));
    dt_mapping(after);
    dt_reset();
    dt_feed('w', 0);
    dt_mapping(expected);
    assert(memcmp(after, expected, 38) == 0);
    dynamic_typing_reset();
    assert(!event(KC_ESC, 4, true, true, 0));
    assert(!event(KC_ESC, 4, true, true, 0));
    assert(!event(KC_W, 0, true, true, 0));
    assert(!event(KC_W, 0, false, true, 0));

    reset();
    assert(!event(KC_W, 0, true, true, 0));
    dt_mapping(before);
    assert(memcmp(initial, before, 38) != 0);
    assert(!event(KC_ESC, 4, true, true, 0));
    dynamic_typing_reset();
    assert(registrations == 1 && releases == 0);
    assert(!event(KC_W, 0, false, true, 0));
    assert(releases == 1 && last_unregistered == first);
    assert(event(KC_BSPC, 4, true, true, 0));
    dt_mapping(after);
    assert(memcmp(initial, after, 38) == 0);
    assert(first != KC_W);
    assert(!event(KC_W, 0, true, true, 0));
    assert(last_registered == first);
    assert(!event(KC_W, 0, false, true, 0));

    reset();
    dt_feed('d', 2);
    dt_feed('o', 7);
    dt_feed('n', 12);
    assert(!event(KC_QUOT, 4, true, true, 0));
    dt_mapping(after);
    dt_reset();
    dt_feed('d', 2);
    dt_feed('o', 7);
    dt_feed('n', 12);
    dt_feed('\'', 19);
    dt_mapping(expected);
    assert(memcmp(after, expected, 38) == 0);
    assert(!event(KC_QUOT, 4, false, true, 0));

    reset();
    dt_feed('d', 2);
    dt_feed('o', 7);
    dt_feed('n', 12);
    dt_mapping(before);
    uint8_t apostrophe_slot = DT_NONE;
    for (uint8_t slot = 0; slot < 38; slot++) if (before[slot] == '\'') apostrophe_slot = slot;
    assert(apostrophe_slot != DT_NONE);
    assert(!event(link_for(apostrophe_slot), 0, true, true, 0));
    assert(last_registered == KC_QUOT);
    assert(!event(KC_QUOT, 4, true, true, 0));
    assert(registrations == 2 && releases == 1);
    assert(!event(link_for(apostrophe_slot), 0, false, true, 0));
    assert(releases == 1);
    assert(!event(KC_QUOT, 4, false, true, 0));
    assert(releases == 2);

    reset();
    dt_feed('d', 2);
    dt_feed('o', 7);
    dt_feed('n', 12);
    mods = MOD_MASK_SHIFT;
    assert(!event(link_for(apostrophe_slot), 0, true, true, 0));
    assert(last_registered == KC_QUOT);
    dt_mapping(after);
    assert(memcmp(initial, after, 38) == 0);
    assert(!event(link_for(apostrophe_slot), 0, false, true, 0));

    // Two physical keys may map to the same HID output as the layout changes.
    bool collision_tested = false;
    for (uint8_t slot = 0; slot < 38 && !collision_tested; slot++) {
        if (!initial[slot]) continue;
        reset();
        assert(!event(link_for(slot), 0, true, true, 0));
        uint8_t held_output = last_registered;
        dt_mapping(after);
        for (uint8_t next = 0; next < 38; next++) {
            if (next != slot && after[next] == initial[slot]) {
                assert(!event(link_for(next), 1, true, true, 0));
                assert(last_registered == held_output);
                assert(releases == 1 && last_unregistered == held_output);
                assert(!event(link_for(slot), 0, false, true, 0));
                assert(releases == 1);
                assert(!event(link_for(next), 1, false, false, 0));
                assert(releases == 2 && last_unregistered == held_output);
                collision_tested = true;
                break;
            }
        }
        if (!collision_tested) assert(!event(link_for(slot), 0, false, true, 0));
    }
    assert(collision_tested);
    puts("QMK adapter passed: static/gaming bypass, held Shift, shortcuts, stable releases, rollover collisions, layer taps, Escape fallback, punctuation and Backspace.");
}
