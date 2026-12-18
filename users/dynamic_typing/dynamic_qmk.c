#include "dynamic_qmk.h"
#include "dynamic_core.h"
#include "dynamic_links.h"

static uint8_t held[MATRIX_ROWS][MATRIX_COLS];
static bool was_active, escape_next;

void dynamic_typing_reset(void) {
    dt_reset();
    escape_next = false;
}

static char printable(uint16_t keycode, bool shift) {
    if (keycode >= KC_A && keycode <= KC_Z) return 'a' + keycode - KC_A;
    if (keycode >= KC_1 && keycode <= KC_0) {
        const char *numbers = shift ? "!@#$%^&*()" : "1234567890";
        return numbers[keycode - KC_1];
    }
    switch (keycode) {
        case KC_QUOT: return shift ? '"' : '\'';
        case KC_MINS: return shift ? '_' : '-';
        case KC_COMM: return shift ? '<' : ',';
        case KC_DOT: return shift ? '>' : '.';
        case KC_SLSH: return shift ? '?' : '/';
        case KC_SCLN: return shift ? ':' : ';';
        case KC_EQL: return shift ? '+' : '=';
        case KC_LBRC: return shift ? '{' : '[';
        case KC_RBRC: return shift ? '}' : ']';
        case KC_BSLS: return shift ? '|' : '\\';
        case KC_GRV: return shift ? '~' : '`';
        case KC_SPC: return ' ';
        case KC_ENT: return '\n';
        case KC_TAB: return '\t';
        default: return 0;
    }
}

static uint8_t output_key(char character) {
    if (character >= 'a' && character <= 'z') return KC_A + character - 'a';
    return character == '\'' ? KC_QUOT : KC_MINS;
}

static bool still_held(uint8_t keycode) {
    for (uint8_t row = 0; row < MATRIX_ROWS; row++)
        for (uint8_t col = 0; col < MATRIX_COLS; col++)
            if (held[row][col] == keycode) return true;
    return false;
}

static void press_output(uint8_t *saved, uint8_t output) {
    // A changed layout can put an already-held HID code on another key.
    // Retrigger it so the host receives a second character.
    if (still_held(output)) unregister_code(output);
    *saved = output;
    register_code(output);
}

bool dynamic_typing_process(uint16_t keycode, keyrecord_t *record, bool active) {
    uint8_t *saved = &held[record->event.key.row][record->event.key.col];
    // Release the original output even after a toggle, modifier or layer change.
    if (!record->event.pressed && *saved) {
        uint8_t output = *saved;
        *saved = 0;
        if (!still_held(output)) unregister_code(output);
        return false;
    }
    if (active != was_active) {
        dynamic_typing_reset();
        was_active = active;
    }
    if (!active || !record->event.pressed) return true;
    uint8_t mods = get_mods() | get_weak_mods() | get_oneshot_mods();
    if (mods & (MOD_MASK_CTRL | MOD_MASK_ALT | MOD_MASK_GUI)) {
        dynamic_typing_reset();
        return true;
    }
    if (keycode >= KC_LCTL && keycode <= KC_RGUI) {
        if (keycode != KC_LSFT && keycode != KC_RSFT) dynamic_typing_reset();
        return true;
    }
    if (IS_QK_LAYER_TAP(keycode)) {
        if (!record->tap.count) return true;
        keycode = QK_LAYER_TAP_GET_TAP_KEYCODE(keycode);
    }
    if (keycode == KC_ESC) {
        escape_next = !escape_next;
        return false;
    }
    if (keycode == KC_BSPC) {
        dt_backspace();
        return true;
    }
    uint8_t slot = dynamic_slot(keycode);
    char mapping[38];
    dt_mapping(mapping);
    bool shifted = mods & MOD_MASK_SHIFT;
    if (!escape_next && slot < 38 && mapping[slot]) {
        if (*saved) return false;
        uint8_t output = output_key(mapping[slot]);
        press_output(saved, output);
        char character = printable(output, shifted);
        dt_feed(character, slot);
        return false;
    }
    char character = printable(keycode, shifted);
    if (character) {
        if (*saved) return false;
        escape_next = false;
        press_output(saved, keycode);
        dt_feed(character, slot);
        return false;
    } else if (keycode != KC_NO && keycode != KC_TRNS) {
        dynamic_typing_reset();
    }
    return true;
}
