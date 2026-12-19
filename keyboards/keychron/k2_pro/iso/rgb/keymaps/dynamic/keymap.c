/* Copyright 2022 @ Keychron (https://www.keychron.com)
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

/*
Proposed layout idea

Thumb 1
Escape
F1-12 on the left + print screen
Repeats on right thumbs

Thumb 2
Space
Nav on the right
Numpad on the left
Parenthesis on two rightmost thumbs

Thumb 3
Tab
Copy paste cut / redo undo / save / find on the left
Less than and greater than on right thumbs

Thumb 4
Enter

Thumb 5
Backspace
Symbols on the left
Brackets on the right
Minus and underscore and super on left thumbs

Thumb 6
Delete
Repeats on left thumbs (except escape becomes menu)

Thumb 7 (middle one below)
Ctrl

Thumb 8 (middle two below)
Alt

Thumb 9 (left no cap)
LShift

Thumb 10 (right no cap)
RShift

Super on top left
*/

#include QMK_KEYBOARD_H

#include "print.h"
#include "dynamic_qmk.h"

void keyboard_post_init_user(void) {
  // Customise these values to desired behaviour
  // debug_enable=true;
  // debug_matrix=true;
  // debug_keyboard=true;
  // debug_mouse=true;
}

// Layer definitions
enum layers{
  STD_BASE,
  STD_FN,
  PER_BASE,
  PER_FUNCTION,
  PER_NUMBERS_NAVIGATION,
  PER_UTILS,
  PER_SYMBOLS,
  PER_MISC,
  GAME_1_GENSHIN,        // Genshin Impact
  GAME_2,
  G1_MOD
};

// Fn mod
#define FN_MOD MO(STD_FN)

// Thumb mods
#define ESC_FUN LT(PER_FUNCTION, KC_ESC)
#define SPC_NUM LT(PER_NUMBERS_NAVIGATION, KC_SPC)
#define TAB_UTIL LT(PER_UTILS, KC_TAB)
#define BSPC_SYM LT(PER_SYMBOLS, KC_BSPC)
#define DEL_MISC LT(PER_MISC, KC_DEL)

// Nav layer defines
#define KC_UNDO LCTL(KC_Z)
#define KC_REDO LCTL(KC_Y)
#define KC_CUT LCTL(KC_X)
#define KC_COPY LCTL(KC_C)
#define KC_PASTE LCTL(KC_V)

enum extra_keycodes {
  KC_AO = NEW_SAFE_RANGE,
  KC_AE,
  KC_OE,
  KC_LTHN,
  KC_GTHN,
  KC_WSPL, // workspace left
  KC_WSPR, // workspace right
  KC_TRML, // terminal left
  KC_TRMR, // terminal right
  KC_TMUX, // tmux prefix
  KC_E_AP,
  KC_GTOG,
  KC_GNXT,
  KC_DTOG
};

#define GAME_LAYER_COUNT 2
#define GAME_INDICATOR_DURATION 1000
#define GAME_INDICATOR_ROW 4
#define GAME_INDICATOR_FIRST_COL 1
#define GAME_MODE_EXIT_INDICATOR_ROW 5
#define GAME_MODE_EXIT_INDICATOR_COL 0

static const uint8_t game_layers[GAME_LAYER_COUNT] = {GAME_1_GENSHIN, GAME_2};
static uint8_t current_game = 0;
static bool game_mode_enabled = false;
static uint32_t game_indicator_timer = 0;
static bool game_indicator_active = false;
static bool game_mode_exit_indicator = false;
#ifdef RGB_MATRIX_ENABLE
static bool game_indicator_rgb_forced = false;
static uint8_t game_indicator_previous_mode;
static uint8_t game_indicator_previous_hue;
static uint8_t game_indicator_previous_sat;
static uint8_t game_indicator_previous_val;
#endif

static bool left_shift = false;
static bool left_ctrl = false;
static bool left_alt = false;
static bool dynamic_mode_enabled = false;

static void update_game_layers(void) {
  for (uint8_t i = 0; i < GAME_LAYER_COUNT; i++) {
    layer_off(game_layers[i]);
  }
  if (game_mode_enabled) {
    layer_on(game_layers[current_game]);
  }
}

static void start_game_indicator(bool game_mode_exit) {
  game_indicator_timer = timer_read32();
  game_indicator_active = true;
  game_mode_exit_indicator = game_mode_exit;
#ifdef RGB_MATRIX_ENABLE
  if (!rgb_matrix_is_enabled()) {
    game_indicator_previous_mode = rgb_matrix_get_mode();
    game_indicator_previous_hue = rgb_matrix_get_hue();
    game_indicator_previous_sat = rgb_matrix_get_sat();
    game_indicator_previous_val = rgb_matrix_get_val();

    rgb_matrix_enable_noeeprom();
    rgb_matrix_mode_noeeprom(RGB_MATRIX_SOLID_COLOR);
    rgb_matrix_sethsv_noeeprom(game_indicator_previous_hue, game_indicator_previous_sat, 0);
    game_indicator_rgb_forced = true;
  }
#endif
}

static void stop_game_indicator(void) {
  game_indicator_active = false;
#ifdef RGB_MATRIX_ENABLE
  if (game_indicator_rgb_forced) {
    rgb_matrix_mode_noeeprom(game_indicator_previous_mode);
    rgb_matrix_sethsv_noeeprom(game_indicator_previous_hue, game_indicator_previous_sat, game_indicator_previous_val);
    rgb_matrix_disable_noeeprom();
    game_indicator_rgb_forced = false;
  }
#endif
}

// bool sup_mod(uint16_t keycode,
//              uint16_t mod_keycode,
//              uint16_t mod) {
//   if (get_mods() & MOD_BIT(mod)) {
//     unregister_code16(mod);
//     tap_code16(mod_keycode);
//     tap_code16(keycode);
//     return true;
//   }
//   return false;
// }

// bool sup_mod_blk(uint16_t keycode,
//                 uint16_t mod_keycode,
//                 uint16_t mod,
//                 uint16_t suppress_mod) {
//   if (get_mods() & MOD_BIT(mod)) {
//     register_code16(suppress_mod);
//     unregister_code16(mod);
//     unregister_code16(suppress_mod);
//     tap_code16(mod_keycode);
//     tap_code16(keycode);
//     return true;
//   }
//   return false;
// }

bool process_record_user(uint16_t keycode, keyrecord_t *record) {
  if (keycode == KC_DTOG) {
    if (record->event.pressed) {
      dynamic_mode_enabled = !dynamic_mode_enabled;
      dynamic_typing_reset();
    }
    return false;
  }
  if (!dynamic_typing_process(keycode, record, dynamic_mode_enabled && !game_mode_enabled &&
      get_highest_layer(layer_state | default_layer_state) == PER_BASE)) return false;

  switch (keycode) {
    case KC_GTOG:
      if (record->event.pressed) {
        game_mode_enabled = !game_mode_enabled;
        update_game_layers();
        if (game_mode_enabled) {
          start_game_indicator(false);
        } else {
          start_game_indicator(true);
        }
      }
      return false;
    case KC_GNXT:
      if (record->event.pressed && game_mode_enabled) {
        current_game = (current_game + 1) % GAME_LAYER_COUNT;
        update_game_layers();
        start_game_indicator(false);
      }
      return false;
    /* Handle modifier switches - for resets when overwriting them */
    case KC_LSFT:
      if (record->event.pressed){
        left_shift = true;
      } else {
        left_shift = false;
      }
      return true;
    case KC_LCTL:
      if (record->event.pressed){
        left_ctrl = true;
      } else {
        left_ctrl = false;
      }
      return true;
    case KC_LALT:
      if (record->event.pressed){
        left_alt = true;
      } else {
        left_alt = false;
      }
      return true;


    /* Suppress accidental activations of home row mods during same hand rolls */
    // case HOME_T:
    //   if (record->event.pressed) {
    //     if (sup_mod(KC_T, KC_S, KC_LCTL))                  { return false; } else
    //     if (sup_mod_blk(KC_T, KC_R, KC_LALT, KC_LCTL))     { return false; } else
    //     if (sup_mod_blk(KC_T, KC_A, KC_LWIN, KC_LCTL))     { return false; }
    //   }
    //   return true;
    // case HOME_S:
    //   if (record->event.pressed) {
    //     if (sup_mod(KC_S, KC_T, KC_LSFT))                  { return false; } else
    //     if (sup_mod_blk(KC_S, KC_R, KC_LALT, KC_LCTL))     { return false; } else
    //     if (sup_mod_blk(KC_S, KC_A, KC_LWIN, KC_LCTL))     { return false; }
    //   }
    //   return true;
    // case HOME_R:
    //   if (record->event.pressed) {
    //     if (sup_mod(KC_R, KC_T, KC_LSFT))                  { return false; } else
    //     if (sup_mod(KC_R, KC_S, KC_LCTL))                  { return false; } else
    //     if (sup_mod_blk(KC_R, KC_A, KC_LWIN, KC_LCTL))     { return false; }
    //   }
    //   return true;
    // case HOME_A:
    //   if (record->event.pressed) {
    //     if (sup_mod(KC_A, KC_T, KC_LSFT))                  { return false; } else
    //     if (sup_mod(KC_A, KC_S, KC_LCTL))                  { return false; } else
    //     if (sup_mod_blk(KC_A, KC_R, KC_LALT, KC_LCTL))     { return false; }
    //   }
    //   return true;
    // case HOME_N:
    //   if (record->event.pressed) {
    //     if (sup_mod(KC_N, KC_E, KC_RCTL))                  { return false; } else
    //     if (sup_mod_blk(KC_N, KC_I, KC_RALT, KC_RCTL))     { return false; } else
    //     if (sup_mod_blk(KC_N, KC_O, KC_RWIN, KC_RCTL))     { return false; }
    //   }
    //   return true;
    // case HOME_E:
    //   if (record->event.pressed) {
    //     if (sup_mod(KC_E, KC_N, KC_RSFT))                  { return false; } else
    //     if (sup_mod_blk(KC_E, KC_I, KC_RALT, KC_RCTL))     { return false; } else
    //     if (sup_mod_blk(KC_E, KC_O, KC_RWIN, KC_RCTL))     { return false; }
    //   }
    //   return true;
    // case HOME_I:
    //   if (record->event.pressed) {
    //     if (sup_mod(KC_I, KC_N, KC_RSFT))                  { return false; } else
    //     if (sup_mod(KC_I, KC_E, KC_RCTL))                  { return false; } else
    //     if (sup_mod_blk(KC_I, KC_O, KC_RWIN, KC_RCTL))     { return false; }
    //   }
    //   return true;
    // case HOME_O:
    //   if (record->event.pressed) {
    //     if (sup_mod(KC_O, KC_N, KC_RSFT))                  { return false; } else
    //     if (sup_mod(KC_O, KC_E, KC_RCTL))                  { return false; } else
    //     if (sup_mod_blk(KC_O, KC_I, KC_RALT, KC_RCTL))     { return false; }
    //   }
    //   return true;

    // /* Additional suppresses */
    // case KC_U:
    //   if (record->event.pressed) {
    //     /* Suppress OU */
    //     if (sup_mod_blk(KC_U, KC_O, KC_RWIN, KC_RCTL))     { return false; }
    //   }
    //   return true;

    /* Letters å ä ö for Windows / Linux */
    case KC_AO:
      if (record->event.pressed){
        tap_code16(KC_SCRL);
        tap_code16(KC_A);
        tap_code16(KC_ASTR);
      }
      return false; // Skip all further processing of this key
    case KC_AE:
      if (record->event.pressed){
        tap_code16(KC_SCRL);
        tap_code16(KC_A);
        tap_code16(KC_DQUO);
      }
      return false; // Skip all further processing of this key
    case KC_OE:
      if (record->event.pressed){
        tap_code16(KC_SCRL);
        tap_code16(KC_O);
        tap_code16(KC_DQUO);
      }
      return false; // Skip all further processing of this key
    case KC_E_AP:
      if (record->event.pressed){
        tap_code16(KC_SCRL);
        tap_code16(KC_E);
        if (left_shift)
          unregister_code16(KC_LSFT);
        tap_code16(KC_QUOT);
        if (left_shift)
          register_code16(KC_LSFT);
      }
      return false; // Skip all further processing of this key
    case KC_LTHN:
      if (record->event.pressed){
        register_code16(KC_LSFT);
        register_code16(KC_COMM);
      } else {
        unregister_code16(KC_COMM);
        if (!left_shift)
          unregister_code16(KC_LSFT);
      }
      return false; // Skip all further processing of this key
    case KC_GTHN:
      if (record->event.pressed){
        register_code16(KC_LSFT);
        register_code16(KC_DOT);
      } else {
        unregister_code16(KC_DOT);
        if (!left_shift)
          unregister_code16(KC_LSFT);
      }
      return false; // Skip all further processing of this key
    case KC_WSPL:
      if (record->event.pressed){
        register_code16(KC_LCTL);
        register_code16(KC_LALT);
        register_code16(KC_LEFT);
      } else {
        unregister_code16(KC_LEFT);
        if (!left_alt)
          unregister_code16(KC_LALT);
        if (!left_ctrl)
          unregister_code16(KC_LCTL);
      }
      return false; // Skip all further processing of this key
    case KC_WSPR:
      if (record->event.pressed){
        register_code16(KC_LCTL);
        register_code16(KC_LALT);
        register_code16(KC_RGHT);
      } else {
        unregister_code16(KC_RGHT);
        if (!left_alt)
          unregister_code16(KC_LALT);
        if (!left_ctrl)
          unregister_code16(KC_LCTL);
      }
      return false; // Skip all further processing of this key
    case KC_TRML:
      if (record->event.pressed){
        register_code16(KC_LCTL);
        register_code16(KC_LEFT);
      } else {
        unregister_code16(KC_LEFT);
        if (!left_ctrl)
          unregister_code16(KC_LCTL);
      }
      return false; // Skip all further processing of this key
    case KC_TRMR:
      if (record->event.pressed){
        register_code16(KC_LCTL);
        register_code16(KC_RGHT);
      } else {
        unregister_code16(KC_RGHT);
        if (!left_ctrl)
          unregister_code16(KC_LCTL);
      }
      return false; // Skip all further processing of this key
    case KC_TMUX:
      if (record->event.pressed){
        register_code16(KC_LCTL);
        tap_code16(KC_B);
        if (!left_ctrl)
          unregister_code16(KC_LCTL);
      }
      return false; // Skip all further processing of this key
    default:
      return true; // Process all other keycodes normally
  }
}

#ifdef RGB_MATRIX_ENABLE
bool rgb_matrix_indicators_advanced_user(uint8_t led_min, uint8_t led_max) {
  if (!game_indicator_active) {
    return true;
  }

  if (timer_elapsed32(game_indicator_timer) >= GAME_INDICATOR_DURATION) {
    stop_game_indicator();
    return true;
  }

  uint8_t led_index;
  if (game_mode_exit_indicator) {
    led_index = g_led_config.matrix_co[GAME_MODE_EXIT_INDICATOR_ROW][GAME_MODE_EXIT_INDICATOR_COL];
  } else {
    led_index = g_led_config.matrix_co[GAME_INDICATOR_ROW][GAME_INDICATOR_FIRST_COL + current_game];
  }

  if (led_index >= led_min && led_index < led_max && led_index != NO_LED) {
    if (game_mode_exit_indicator) {
      rgb_matrix_set_color(led_index, 255, 0, 0);
    } else {
      rgb_matrix_set_color(led_index, 255, 255, 255);
    }
  }
  return true;
}
#endif

#define GAME_LAYER_EMPTY \
  LAYOUT_iso_85( \
      KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, \
      KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, \
      KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, \
      KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, \
      KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, \
      KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS \
  )

const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = {
[STD_BASE] = LAYOUT_iso_85(
  KC_ESC,   KC_F1,    KC_F2,    KC_F3,    KC_F4,    KC_F5,    KC_F6,    KC_F7,    KC_F8,    KC_F9,    KC_F10,   KC_F11,   KC_F12,   KC_PSCR,  KC_DEL,   RGB_MOD,
  KC_GRV,   KC_1,     KC_2,     KC_3,     KC_4,     KC_5,     KC_6,     KC_7,     KC_8,     KC_9,     KC_0,     KC_MINS,  KC_EQL,   KC_BSPC,            KC_PGUP,
  KC_TAB,   KC_Q,     KC_W,     KC_E,     KC_R,     KC_T,     KC_Y,     KC_U,     KC_I,     KC_O,     KC_P,     KC_LBRC,  KC_RBRC,                      KC_PGDN,
  KC_CAPS,  KC_A,     KC_S,     KC_D,     KC_F,     KC_G,     KC_H,     KC_J,     KC_K,     KC_L,     KC_SCLN,  KC_QUOT,  KC_BSLS,  KC_ENT,             KC_HOME,
  KC_LSFT,  KC_NUBS,  KC_Z,     KC_X,     KC_C,     KC_V,     KC_B,     KC_N,     KC_M,     KC_COMM,  KC_DOT,   KC_SLSH,            KC_RSFT,  KC_UP,    KC_END,
  KC_LCTL,  KC_LWIN,  KC_LALT,                                KC_SPC,                                 KC_RALT,  FN_MOD,   KC_RCTL,  KC_LEFT,  KC_DOWN,  KC_RGHT
),

[STD_FN] = LAYOUT_iso_85(
  KC_TRNS,  KC_BRID,  KC_BRIU,  KC_TASK,  KC_FILE,  RGB_VAD,  RGB_VAI,  KC_MPRV,  KC_MPLY,  KC_MNXT,  KC_MUTE,  KC_VOLD,  KC_VOLU,  KC_TRNS,  KC_TRNS,  RGB_TOG,
  KC_TRNS,  BT_HST1,  BT_HST2,  BT_HST3,  KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_TRNS,            KC_TRNS,
  RGB_TOG,  RGB_MOD,  RGB_VAI,  RGB_HUI,  RGB_SAI,  RGB_SPI,  KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_TRNS,                      KC_TRNS,
  KC_TRNS,  RGB_RMOD, RGB_VAD,  RGB_HUD,  RGB_SAD,  RGB_SPD,  KC_TRNS,  KC_J,     KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_TRNS,            KC_TRNS,
  KC_TRNS,  KC_TRNS,  KC_Z,     KC_TRNS,  KC_TRNS,  KC_TRNS,  BAT_LVL,  NK_TOGG,  KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_TRNS,            KC_TRNS,  KC_TRNS,  KC_TRNS,
  KC_TRNS,  KC_TRNS,  KC_TRNS,                                KC_TRNS,                                KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_TRNS
),

[PER_BASE] = LAYOUT_iso_85(
  XXXXXXX,  KC_LWIN,  KC_OE,    KC_W,     KC_F,     KC_P,     KC_B,     KC_J,     KC_L,     KC_U,     KC_Y,     KC_AE,    KC_AO,    FN_MOD,   RGB_MOD,  RGB_TOG,
  XXXXXXX,  KC_Q,     KC_A,     KC_R,     KC_S,     KC_T,     KC_G,     KC_M,     KC_N,     KC_E,     KC_I,     KC_O,     KC_QUOT,  KC_BSPC,            XXXXXXX,
  XXXXXXX,  KC_Z,     KC_X,     KC_C,     KC_D,     KC_V,     XXXXXXX,  KC_K,     KC_H,     KC_COMM,  KC_DOT,   KC_SLSH,  XXXXXXX,                      XXXXXXX,
  XXXXXXX,  XXXXXXX,  XXXXXXX,  ESC_FUN,  SPC_NUM,  TAB_UTIL, KC_ENT,   BSPC_SYM, DEL_MISC, XXXXXXX,  XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_ENT,             XXXXXXX,
  KC_GNXT,  KC_DTOG,  XXXXXXX,  XXXXXXX,  KC_LALT,  KC_LCTL,  KC_LSFT,  KC_RCTL,  KC_RALT,  KC_RSFT,  XXXXXXX,  XXXXXXX,            XXXXXXX,  KC_UP,    XXXXXXX,
  KC_GTOG,  XXXXXXX,  XXXXXXX,                                KC_LWIN,                                XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_LEFT,  KC_DOWN,  KC_RGHT
),

[PER_FUNCTION] = LAYOUT_iso_85(
  XXXXXXX,  XXXXXXX,  KC_F12,   KC_F7,    KC_F8,    KC_F9,    KC_PSCR,  KC_NO,    KC_NO,    KC_NO,    KC_NO,    KC_NO,    XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_TRNS,
  XXXXXXX,  XXXXXXX,  KC_F11,   KC_F4,    KC_F5,    KC_F6,    KC_SCRL,  KC_NO,    KC_NO,    KC_NO,    KC_NO,    KC_NO,    XXXXXXX,  KC_TRNS,            XXXXXXX,
  XXXXXXX,  KC_F10,   KC_F1,    KC_F2,    KC_F3,    KC_PAUS,  XXXXXXX,  KC_NO,    KC_NO,    KC_NO,    KC_NO,    KC_NO,    XXXXXXX,                      XXXXXXX,
  XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_TRNS,  KC_NO,    KC_NO,    KC_ENT,   KC_BSPC,  KC_DEL,   XXXXXXX,  XXXXXXX,  XXXXXXX,            XXXXXXX,  KC_TRNS,  XXXXXXX,
  XXXXXXX,  XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_LALT,  KC_LCTL,  KC_LSFT,  KC_RCTL,  KC_RALT,  KC_RSFT,  XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_TRNS,            XXXXXXX,
  XXXXXXX,  XXXXXXX,  XXXXXXX,                                KC_LWIN,                      XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_TRNS,  KC_TRNS,            KC_TRNS
),

[PER_NUMBERS_NAVIGATION] = LAYOUT_iso_85(
  XXXXXXX,  XXXXXXX,  KC_LBRC,  KC_7,     KC_8,     KC_9,     KC_BSLS,  KC_REDO,  KC_PASTE, KC_COPY,  KC_CUT,   KC_UNDO,  XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_TRNS,
  XXXXXXX,  KC_EQL,   KC_SCLN,  KC_4,     KC_5,     KC_6,     KC_0,     KC_CAPS,  KC_LEFT,  KC_DOWN,  KC_UP,    KC_RGHT,  XXXXXXX,  KC_TRNS,            XXXXXXX,
  XXXXXXX,  KC_PLUS,  KC_1,     KC_2,     KC_3,     KC_DOT,   XXXXXXX,  KC_INS,   KC_HOME,  KC_PGDN,  KC_PGUP,  KC_END,   XXXXXXX,                      XXXXXXX,
  XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_NO,    KC_TRNS,  KC_NO,    KC_ENT,   KC_LPRN,  KC_RPRN,  XXXXXXX,  XXXXXXX,  XXXXXXX,            XXXXXXX,  KC_TRNS,  XXXXXXX,
  XXXXXXX,  XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_LALT,  KC_LCTL,  KC_LSFT,  KC_RCTL,  KC_RALT,  KC_RSFT,  XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_TRNS,            XXXXXXX,
  XXXXXXX,  XXXXXXX,  XXXXXXX,                                KC_LWIN,                      XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_TRNS,  KC_TRNS,            KC_TRNS
),

[PER_UTILS] = LAYOUT_iso_85(
  XXXXXXX,  XXXXXXX,  KC_LBRC,  KC_7,     KC_UNDO,  KC_REDO,  KC_CUT,   KC_NO,    KC_NO,    KC_NO,    KC_NO,    KC_NO,    XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_TRNS,
  XXXXXXX,  XXXXXXX,  KC_COLN,  KC_CUT,   KC_COPY,  KC_PASTE, KC_UNDO,  KC_NO,    KC_NO,    KC_NO,    KC_NO,    KC_NO,    XXXXXXX,  KC_TRNS,            XXXXXXX,
  XXXXXXX,  KC_GRV,   KC_1,     KC_2,     KC_PASTE, KC_REDO,  XXXXXXX,  KC_NO,    KC_NO,    KC_NO,    KC_NO,    KC_NO,    XXXXXXX,                      XXXXXXX,
  XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_NO,    KC_NO,    KC_TRNS,  KC_ENT,   KC_TMUX,  KC_TMUX,  XXXXXXX,  XXXXXXX,  XXXXXXX,            XXXXXXX,  KC_TRNS,  XXXXXXX,
  XXXXXXX,  XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_LALT,  KC_LCTL,  KC_LSFT,  KC_RCTL,  KC_RALT,  KC_RSFT,  XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_TRNS,            XXXXXXX,
  XXXXXXX,  XXXXXXX,  XXXXXXX,                                KC_LWIN,                      XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_TRNS,  KC_TRNS,            KC_TRNS
),

[PER_SYMBOLS] = LAYOUT_iso_85(
  XXXXXXX,  XXXXXXX,  KC_LCBR,  KC_AMPR,  KC_ASTR,  KC_LPRN,  KC_RCBR,  KC_NO,    KC_NO,    KC_LBRC,  KC_RBRC,  KC_NO,    XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_TRNS,
  XXXXXXX,  XXXXXXX,  KC_COLN,  KC_DLR,   KC_PERC,  KC_CIRC,  KC_PLUS,  KC_LCBR,  KC_WSPL,  KC_TRML,  KC_TRMR,  KC_WSPR,  KC_RCBR,  KC_TRNS,            XXXXXXX,
  XXXXXXX,  KC_TILD,  KC_EXLM,  KC_AT,    KC_HASH,  KC_PIPE,  XXXXXXX,  KC_NO,    KC_NO,    KC_LTHN,  KC_GTHN,  KC_NO,    XXXXXXX,                      XXXXXXX,
  XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_LWIN,  KC_MINS,  KC_UNDS,  KC_ENT,   KC_TRNS,  KC_NO,    XXXXXXX,  XXXXXXX,  XXXXXXX,            XXXXXXX,  KC_TRNS,  XXXXXXX,
  XXXXXXX,  XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_LALT,  KC_LCTL,  KC_LSFT,  KC_RCTL,  KC_RALT,  KC_RSFT,  XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_TRNS,            XXXXXXX,
  XXXXXXX,  XXXXXXX,  XXXXXXX,                                KC_LWIN,                      XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_TRNS,  KC_TRNS,            KC_TRNS
),

[PER_MISC] = LAYOUT_iso_85(
  XXXXXXX,  XXXXXXX,  KC_3,     KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_TRNS,  XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_TRNS,
  XXXXXXX,  XXXXXXX,  KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_UNDO,  KC_TRNS,  KC_TRNS,  KC_E_AP,  KC_TRNS,  KC_TRNS,  XXXXXXX,  KC_TRNS,            XXXXXXX,
  XXXXXXX,  KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_REDO,  XXXXXXX,  KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_TRNS,  XXXXXXX,                      XXXXXXX,
  XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_APP,   KC_SPC,   KC_TAB,   KC_ENT,   KC_NO,    KC_TRNS,  XXXXXXX,  XXXXXXX,  XXXXXXX,            XXXXXXX,  KC_TRNS,  XXXXXXX,
  XXXXXXX,  XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_LALT,  KC_LCTL,  KC_LSFT,  KC_RCTL,  KC_RALT,  KC_RSFT,  XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_TRNS,            XXXXXXX,
  XXXXXXX,  XXXXXXX,  XXXXXXX,                                KC_LWIN,                      XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_TRNS,  KC_TRNS,            KC_TRNS
),

[GAME_1_GENSHIN] = LAYOUT_iso_85(
  XXXXXXX,  XXXXXXX,  KC_3,     KC_W,     KC_E,     KC_T,     KC_R,     KC_Y,     KC_U,     KC_F7,    KC_O,     KC_P,     XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_TRNS,
  XXXXXXX,  KC_Q,     KC_A,     KC_S,     KC_D,     KC_F,     KC_M,     KC_G,     KC_J,     XXXXXXX,  KC_L,     XXXXXXX,  XXXXXXX,  KC_TRNS,            XXXXXXX,
  XXXXXXX,  KC_Z,     KC_B,     KC_B,     KC_C,     KC_V,     KC_BTN3,  XXXXXXX,  XXXXXXX,  XXXXXXX,  XXXXXXX,  XXXXXXX,  XXXXXXX,                      XXXXXXX,
  XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_ESC,   KC_SPC, MO(G1_MOD), KC_ENT,   KC_NO,    XXXXXXX,  XXXXXXX,  XXXXXXX,  XXXXXXX,            XXXXXXX,  KC_TRNS,  XXXXXXX,
  KC_TRNS,  XXXXXXX,  XXXXXXX,  KC_LSFT,  KC_LALT,  KC_LCTL,  KC_X,     KC_RCTL,  KC_RALT,  KC_RSFT,  XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_TRNS,            XXXXXXX,
  KC_TRNS,  XXXXXXX,  XXXXXXX,                                KC_LWIN,                      XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_TRNS,  KC_TRNS,            KC_TRNS
),

[GAME_2] = GAME_LAYER_EMPTY,

[G1_MOD] = LAYOUT_iso_85(
  XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_W,     KC_2,     KC_3,     KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_TRNS,  XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_TRNS,
  XXXXXXX,  KC_1,     KC_1,     KC_S,     KC_L,     KC_4,     KC_5,     KC_TRNS,  KC_J,     KC_E_AP,  KC_L,     KC_TRNS,  XXXXXXX,  KC_TRNS,            XXXXXXX,
  XXXXXXX,  KC_F1,    KC_F2,    KC_F3,    KC_F4,    KC_F5,    KC_BTN3,  KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_TRNS,  XXXXXXX,                      XXXXXXX,
  XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_ESC,   KC_SPC,   KC_TRNS,  KC_ENT,   KC_NO,    KC_TRNS,  XXXXXXX,  XXXXXXX,  XXXXXXX,            XXXXXXX,  KC_TRNS,  XXXXXXX,
  KC_TRNS,  XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_LALT,  KC_LCTL,  KC_LSFT,  KC_RCTL,  KC_RALT,  XXXXXXX,  XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_TRNS,            XXXXXXX,
  KC_TRNS,  XXXXXXX,  XXXXXXX,                                KC_LWIN,                      XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_TRNS,  KC_TRNS,            KC_TRNS
),
};
