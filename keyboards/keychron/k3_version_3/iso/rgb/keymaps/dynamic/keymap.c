/* Copyright 2024 ~ 2025 @ Keychron (https://www.keychron.com)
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

#include QMK_KEYBOARD_H
#include "keychron_common.h"
#include "dynamic_qmk.h"
#include "quick_numbers.h"

enum layers {
  STD_BASE,
  STD_FN,
  PER_BASE,
  PER_FUNCTION,
  PER_NUMBERS_NAVIGATION,
  PER_UTILS,
  PER_SYMBOLS,
  PER_QUICK_NUMBERS,
  GAME_1_GENSHIN,
  GAME_2,
  G1_MOD,
};

// Thumb mods
#define ESC_FUN LT(PER_FUNCTION, KC_ESC)
#define SPC_NUM LT(PER_NUMBERS_NAVIGATION, KC_SPC)
#define TAB_UTIL LT(PER_UTILS, KC_TAB)
#define BSPC_SYM LT(PER_SYMBOLS, KC_BSPC)

// Nav layer defines
#define KC_UNDO LCTL(KC_Z)
#define KC_REDO LCTL(KC_Y)
#define KC_CUT LCTL(KC_X)
#define KC_COPY LCTL(KC_C)
#define KC_PASTE LCTL(KC_V)

enum extra_keycodes {
  KC_AO = SAFE_RANGE,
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
  KC_DTOG,
  KC_DRST,
  KC_GTOG,
  KC_GNXT,
  KC_NLAY,
  KC_NLCK,
};

static bool left_shift = false;
static bool left_ctrl = false;
static bool left_alt = false;
static bool dynamic_mode_enabled = false;
static bool game_mode_enabled = false;
static const uint8_t game_layers[] = {GAME_1_GENSHIN, GAME_2};
static uint8_t current_game;
static quick_numbers_state_t numbers_state;

static void set_numbers_state(quick_numbers_state_t next) {
  bool was_active = numbers_state != NUMBERS_OFF;
  bool active = next != NUMBERS_OFF;
  numbers_state = next;
  if (active == was_active) return;
  if (active) layer_on(PER_QUICK_NUMBERS);
  else layer_off(PER_QUICK_NUMBERS);
  dynamic_typing_reset();
}

#ifdef RGB_MATRIX_ENABLE
#define MODE_INDICATOR_DURATION 1000

typedef struct {
  uint32_t started;
  uint8_t led;
  bool white;
  bool active;
} mode_indicator_t;

static mode_indicator_t dynamic_indicator, game_indicator;
static bool indicator_rgb_forced;
static uint8_t indicator_previous_mode;
static hsv_t indicator_previous_hsv;
static uint8_t numbers_indicator_led = NO_LED;

static void ensure_indicator_lighting(void) {
  if (!rgb_matrix_is_enabled()) {
    indicator_previous_mode = rgb_matrix_get_mode();
    indicator_previous_hsv = rgb_matrix_get_hsv();
    rgb_matrix_enable_noeeprom();
    rgb_matrix_mode_noeeprom(RGB_MATRIX_SOLID_COLOR);
    rgb_matrix_sethsv_noeeprom(indicator_previous_hsv.h, indicator_previous_hsv.s, 0);
    indicator_rgb_forced = true;
  }
}

static void start_mode_indicator(mode_indicator_t *indicator, keypos_t key, bool white) {
  uint8_t led = g_led_config.matrix_co[key.row][key.col];
  if (led == NO_LED) return;
  *indicator = (mode_indicator_t){timer_read32(), led, white, true};
  ensure_indicator_lighting();
}

static void restore_indicator_lighting(void) {
  if (!indicator_rgb_forced) return;
  rgb_matrix_mode_noeeprom(indicator_previous_mode);
  rgb_matrix_sethsv_noeeprom(indicator_previous_hsv.h, indicator_previous_hsv.s, indicator_previous_hsv.v);
  rgb_matrix_disable_noeeprom();
  indicator_rgb_forced = false;
}

static bool indicator_is_current(const mode_indicator_t *indicator) {
  return indicator->active && timer_elapsed32(indicator->started) < MODE_INDICATOR_DURATION;
}

void housekeeping_task_user(void) {
  dynamic_indicator.active = indicator_is_current(&dynamic_indicator);
  game_indicator.active = indicator_is_current(&game_indicator);
  if (!dynamic_indicator.active && !game_indicator.active && numbers_state == NUMBERS_OFF) {
    restore_indicator_lighting();
  }
}

static void draw_mode_indicator(const mode_indicator_t *indicator, uint8_t led_min, uint8_t led_max) {
  if (indicator_is_current(indicator) && indicator->led >= led_min && indicator->led < led_max) {
    uint8_t green_blue = indicator->white ? 255 : 0;
    rgb_matrix_set_color(indicator->led, 255, green_blue, green_blue);
  }
}

bool rgb_matrix_indicators_advanced_user(uint8_t led_min, uint8_t led_max) {
  draw_mode_indicator(&dynamic_indicator, led_min, led_max);
  draw_mode_indicator(&game_indicator, led_min, led_max);
  if (numbers_state != NUMBERS_OFF && numbers_indicator_led >= led_min && numbers_indicator_led < led_max) {
    if (numbers_state == NUMBERS_LOCKED) rgb_matrix_set_color(numbers_indicator_led, 255, 120, 0);
    else rgb_matrix_set_color(numbers_indicator_led, 0, 170, 255);
  }
  return true;
}
#endif

static void change_game(bool next, keypos_t toggle_key) {
  set_numbers_state(NUMBERS_OFF);
  layer_off(G1_MOD);
  layer_off(game_layers[current_game]);
  if (next) {
    current_game = (current_game + 1) % ARRAY_SIZE(game_layers);
  } else {
    game_mode_enabled = !game_mode_enabled;
  }
  if (game_mode_enabled) layer_on(game_layers[current_game]);
  dynamic_typing_reset();
#ifdef RGB_MATRIX_ENABLE
  // Match the K2: white on ISO extra / Z for game 1 / 2, red on the exit key.
  keypos_t indicator_key = game_mode_enabled ? (keypos_t){.row = 4, .col = 1 + current_game} : toggle_key;
  start_mode_indicator(&game_indicator, indicator_key, game_mode_enabled);
#endif
}

layer_state_t default_layer_state_set_user(layer_state_t state) {
  if (get_highest_layer(state) != PER_BASE) set_numbers_state(NUMBERS_OFF);
  if (game_mode_enabled && get_highest_layer(state) != PER_BASE) {
    game_mode_enabled = false;
    layer_off(G1_MOD);
    layer_off(game_layers[current_game]);
    dynamic_typing_reset();
  }
  return state;
}

// clang-format off
const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = {
    [STD_BASE] = LAYOUT_iso_85(
        KC_ESC,   KC_F1,    KC_F2,    KC_F3,    KC_F4,    KC_F5,    KC_F6,    KC_F7,    KC_F8,    KC_F9,    KC_F10,   KC_F11,   KC_F12,   KC_PSCR,  KC_DEL,   UG_NEXT,
        KC_GRV,   KC_1,     KC_2,     KC_3,     KC_4,     KC_5,     KC_6,     KC_7,     KC_8,     KC_9,     KC_0,     KC_MINS,  KC_EQL,   KC_BSPC,            KC_PGUP,
        KC_TAB,   KC_Q,     KC_W,     KC_E,     KC_R,     KC_T,     KC_Y,     KC_U,     KC_I,     KC_O,     KC_P,     KC_LBRC,  KC_RBRC,                      KC_PGDN,
        KC_CAPS,  KC_A,     KC_S,     KC_D,     KC_F,     KC_G,     KC_H,     KC_J,     KC_K,     KC_L,     KC_SCLN,  KC_QUOT,  KC_NUHS,  KC_ENT,             KC_HOME,
        KC_LSFT,  KC_NUBS,  KC_Z,     KC_X,     KC_C,     KC_V,     KC_B,     KC_N,     KC_M,     KC_COMM,  KC_DOT,   KC_SLSH,            KC_RSFT,  KC_UP,    KC_END,
        KC_LCTL,  KC_LGUI,  KC_LALT,                                KC_SPC,                                 KC_RALT, MO(STD_FN),KC_RCTL,  KC_LEFT,  KC_DOWN,  KC_RGHT),

    [STD_FN] = LAYOUT_iso_85(
        _______,  KC_BRID,  KC_BRIU,  KC_TASK,  KC_FILE,  UG_VALD,  UG_VALU,  KC_MPRV,  KC_MPLY,  KC_MNXT,  KC_MUTE,  KC_VOLD,  KC_VOLU,  _______,  _______,  UG_TOGG,
        _______,  BT_HST1,  BT_HST2,  BT_HST3,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,            _______,
        UG_TOGG,  UG_NEXT,  UG_VALU,  UG_HUEU,  UG_SATU,  UG_SPDU,  _______,  _______,  _______,  _______,  _______,  _______,  _______,                      _______,
        _______,  UG_PREV,  UG_VALD,  UG_HUED,  UG_SATD,  UG_SPDD,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,            _______,
        _______,  _______,  _______,  _______,  _______,  _______,  BAT_LVL,  _______,  _______,  _______,  _______,  _______,            _______,  _______,  _______,
        _______,  _______,  _______,                                _______,                                _______,  _______,  _______,  _______,  _______,  _______),

    [PER_BASE] = LAYOUT_iso_85(
        KC_DRST,  KC_LGUI,  KC_OE,    KC_W,     KC_F,     KC_P,     KC_B,     KC_J,     KC_L,     KC_U,     KC_Y,     KC_AE,    KC_AO,    XXXXXXX,  UG_NEXT,  UG_TOGG,
        XXXXXXX,  KC_Q,     KC_A,     KC_R,     KC_S,     KC_T,     KC_G,     KC_M,     KC_N,     KC_E,     KC_I,     KC_O,     KC_QUOT,  KC_BSPC,            XXXXXXX,
        XXXXXXX,  KC_Z,     KC_X,     KC_C,     KC_D,     KC_V,     KC_BTN3,  KC_K,     KC_H,     KC_COMM,  KC_DOT,   KC_SLSH,  XXXXXXX,                      XXXXXXX,
        XXXXXXX,  XXXXXXX,  XXXXXXX,  ESC_FUN,  SPC_NUM,  TAB_UTIL, KC_ENT,   BSPC_SYM, KC_NLAY,  XXXXXXX,  XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_ENT,             XXXXXXX,
        KC_GNXT,  XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_LALT,  KC_LCTL,  KC_LSFT,  KC_RCTL,  KC_RALT,  KC_RSFT,  XXXXXXX,  XXXXXXX,            XXXXXXX,  KC_UP,    XXXXXXX,
        KC_GTOG,  KC_DTOG,  XXXXXXX,                                KC_LGUI,                                XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_LEFT,  KC_DOWN,  KC_RGHT),

    [PER_FUNCTION] = LAYOUT_iso_85(
        _______,  KC_LGUI,  KC_F12,   KC_F7,    KC_F8,    KC_F9,    KC_PSCR,  KC_NO,    KC_NO,    KC_NO,    KC_NO,    KC_NO,    _______,  _______,  UG_NEXT,  UG_TOGG,
        _______,  _______,  KC_F11,   KC_F4,    KC_F5,    KC_F6,    KC_SCRL,  KC_NO,    KC_NO,    KC_NO,    KC_NO,    KC_NO,    _______,  KC_BSPC,            _______,
        _______,  KC_F10,   KC_F1,    KC_F2,    KC_F3,    KC_PAUS,  _______,  KC_NO,    KC_NO,    KC_NO,    KC_NO,    KC_NO,    _______,                      _______,
        _______,  _______,  _______,  KC_TRNS,  KC_NO,    KC_NO,    KC_ENT,   KC_BSPC,  KC_DEL,   _______,  _______,  _______,  _______,  KC_ENT,             _______,
        _______,  _______,  _______,  _______,  KC_LALT,  KC_LCTL,  KC_LSFT,  KC_RCTL,  KC_RALT,  KC_RSFT,  _______,  _______,            _______,  KC_UP,    _______,
        _______,  _______,  _______,                                KC_LGUI,                                _______,  _______,  _______,  KC_LEFT,  KC_DOWN,  KC_RGHT),

    [PER_NUMBERS_NAVIGATION] = LAYOUT_iso_85(
        _______,  KC_LGUI,  KC_LBRC,  KC_7,     KC_8,     KC_9,     KC_NUHS,  KC_REDO,  KC_PASTE, KC_COPY,  KC_CUT,   KC_UNDO,  _______,  _______,  UG_NEXT,  UG_TOGG,
        _______,  KC_EQL,   KC_SCLN,  KC_4,     KC_5,     KC_6,     KC_0,     KC_CAPS,  KC_LEFT,  KC_DOWN,  KC_UP,    KC_RGHT,  _______,  KC_BSPC,            _______,
        _______,  KC_PLUS,  KC_1,     KC_2,     KC_3,     KC_DOT,   _______,  KC_INS,   KC_HOME,  KC_PGDN,  KC_PGUP,  KC_END,   _______,                      _______,
        _______,  _______,  _______,  KC_NO,    KC_TRNS,  KC_NO,    KC_ENT,   KC_LPRN,  KC_RPRN,  _______,  _______,  _______,  _______,  KC_ENT,             _______,
        _______,  _______,  _______,  _______,  KC_LALT,  KC_LCTL,  KC_LSFT,  KC_RCTL,  KC_RALT,  KC_RSFT,  _______,  _______,            _______,  KC_UP,    _______,
        _______,  _______,  _______,                                KC_LGUI,                                _______,  _______,  _______,  KC_LEFT,  KC_DOWN,  KC_RGHT),

    [PER_UTILS] = LAYOUT_iso_85(
        _______,  KC_LGUI,  KC_LBRC,  KC_7,     KC_UNDO,  KC_REDO,  KC_CUT,   KC_NO,    KC_NO,    KC_NO,    KC_NO,    KC_NO,    _______,  _______,  UG_NEXT,  UG_TOGG,
        _______,  _______,  KC_COLN,  KC_CUT,   KC_COPY,  KC_PASTE, KC_UNDO,  KC_NO,    KC_NO,    KC_NO,    KC_NO,    KC_NO,    _______,  KC_BSPC,            _______,
        _______,  KC_GRV,   KC_1,     KC_2,     KC_PASTE, KC_REDO,  _______,  KC_NO,    KC_NO,    KC_NO,    KC_NO,    KC_NO,    _______,                      _______,
        _______,  _______,  _______,  KC_NO,    KC_NO,    KC_TRNS,  KC_ENT,   KC_TMUX,  KC_TMUX,  _______,  _______,  _______,  _______,  KC_ENT,             _______,
        _______,  _______,  _______,  _______,  KC_LALT,  KC_LCTL,  KC_LSFT,  KC_RCTL,  KC_RALT,  KC_RSFT,  _______,  _______,            _______,  KC_UP,    _______,
        _______,  _______,  _______,                                KC_LGUI,                                _______,  _______,  _______,  KC_LEFT,  KC_DOWN,  KC_RGHT),

    [PER_SYMBOLS] = LAYOUT_iso_85(
        _______,  KC_LGUI,  KC_LCBR,  KC_AMPR,  KC_ASTR,  KC_LPRN,  KC_RCBR,  KC_NO,    KC_NO,    KC_LBRC,  KC_RBRC,  KC_NO,    _______,  _______,  UG_NEXT,  UG_TOGG,
        _______,  _______,  KC_COLN,  KC_DLR,   KC_PERC,  KC_CIRC,  KC_PLUS,  KC_LCBR,  KC_WSPL,  KC_TRML,  KC_TRMR,  KC_WSPR,  KC_RCBR,  KC_BSPC,            _______,
        _______,  KC_TILD,  KC_EXLM,  KC_AT,    KC_HASH,  KC_PIPE,  _______,  KC_NO,    KC_NO,    KC_LTHN,  KC_GTHN,  KC_NO,    _______,                      _______,
        _______,  _______,  _______,  KC_LGUI,  KC_MINS,  KC_UNDS,  KC_ENT,   KC_TRNS,  KC_NO,    _______,  _______,  _______,  _______,  KC_ENT,             _______,
        _______,  _______,  _______,  _______,  KC_LALT,  KC_LCTL,  KC_LSFT,  KC_RCTL,  KC_RALT,  KC_RSFT,  _______,  _______,            _______,  KC_UP,    _______,
        _______,  _______,  _______,                                KC_LGUI,                                _______,  _______,  _______,  KC_LEFT,  KC_DOWN,  KC_RGHT),

    [PER_QUICK_NUMBERS] = LAYOUT_iso_85(
        XXXXXXX,  XXXXXXX,  KC_EXLM,  KC_AT,    KC_HASH,  KC_DLR,   KC_PERC,  KC_CIRC,  KC_AMPR,  KC_ASTR,  KC_LPRN,  KC_RPRN,  XXXXXXX,  XXXXXXX,  KC_DEL,   XXXXXXX,
        XXXXXXX,  KC_NLCK,  KC_5,     KC_4,     KC_3,     KC_1,     KC_2,     KC_6,     KC_0,     KC_7,     KC_8,     KC_9,     KC_QUOT,  KC_BSPC,            XXXXXXX,
        XXXXXXX,  KC_MINS,  KC_PLUS,  KC_EQL,   KC_COLN,  KC_SCLN,  XXXXXXX,  KC_LBRC,  KC_RBRC,  KC_COMM,  KC_DOT,   KC_SLSH,  XXXXXXX,                      XXXXXXX,
        XXXXXXX,  XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_SPC,   KC_TAB,   XXXXXXX,  KC_BSPC,  KC_NLAY,  XXXXXXX,  XXXXXXX,  XXXXXXX,  XXXXXXX,  XXXXXXX,            XXXXXXX,
        XXXXXXX,  XXXXXXX,  XXXXXXX,  XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_LSFT,  XXXXXXX,  XXXXXXX,  KC_RSFT,  XXXXXXX,  XXXXXXX,            XXXXXXX,  XXXXXXX,   XXXXXXX,
        KC_GTOG,  XXXXXXX,  XXXXXXX,                                XXXXXXX,                                XXXXXXX,  XXXXXXX,  XXXXXXX,  XXXXXXX,  XXXXXXX,   XXXXXXX),

    [GAME_1_GENSHIN] = LAYOUT_iso_85(
        XXXXXXX,  XXXXXXX,  KC_3,     KC_W,     KC_E,     KC_T,     KC_R,     KC_Y,     KC_U,     KC_F7,    KC_O,     KC_P,     XXXXXXX,  XXXXXXX,  XXXXXXX,  _______,
        XXXXXXX,  KC_Q,     KC_A,     KC_S,     KC_D,     KC_F,     KC_M,     KC_G,     KC_J,     XXXXXXX,  KC_L,     XXXXXXX,  XXXXXXX,  _______,            XXXXXXX,
        XXXXXXX,  KC_Z,     KC_B,     KC_B,     KC_C,     KC_V,     KC_BTN3,  XXXXXXX,  XXXXXXX,  XXXXXXX,  XXXXXXX,  XXXXXXX,  XXXXXXX,                      XXXXXXX,
        XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_ESC,   KC_SPC, MO(G1_MOD), KC_ENT,   KC_NO,    XXXXXXX,  XXXXXXX,  XXXXXXX,  XXXXXXX,  XXXXXXX,  _______,            XXXXXXX,
        _______,  XXXXXXX,  XXXXXXX,  KC_LSFT,  KC_LALT,  KC_LCTL,  KC_X,     KC_RCTL,  KC_RALT,  KC_RSFT,  XXXXXXX,  XXXXXXX,            XXXXXXX,  _______,  XXXXXXX,
        _______,  XXXXXXX,  XXXXXXX,                                KC_LGUI,                                XXXXXXX,  XXXXXXX,  _______,  _______,  _______,  _______),

    [GAME_2] = LAYOUT_iso_85(
        _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,
        _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,            _______,
        _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,                      _______,
        _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,            _______,
        _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,            _______,  _______,  _______,
        _______,  _______,  _______,                                _______,                                _______,  _______,  _______,  _______,  _______,  _______),

    [G1_MOD] = LAYOUT_iso_85(
        XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_W,     KC_2,     KC_3,     _______,  _______,  _______,  _______,  _______,  _______,  XXXXXXX,  XXXXXXX,  XXXXXXX,  _______,
        XXXXXXX,  KC_1,     KC_1,     KC_S,     KC_L,     KC_4,     KC_5,     _______,  KC_J,     KC_E_AP,  KC_L,     _______,  XXXXXXX,  _______,            XXXXXXX,
        XXXXXXX,  KC_F1,    KC_F2,    KC_F3,    KC_F4,    KC_F5,    KC_BTN3,  _______,  _______,  _______,  _______,  _______,  XXXXXXX,                      XXXXXXX,
        XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_ESC,   KC_SPC,   _______,  KC_ENT,   KC_NO,    _______,  XXXXXXX,  XXXXXXX,  XXXXXXX,  XXXXXXX,  _______,            XXXXXXX,
        _______,  XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_LALT,  KC_LCTL,  KC_LSFT,  KC_RCTL,  KC_RALT,  XXXXXXX,  XXXXXXX,  XXXXXXX,            XXXXXXX,  _______,  XXXXXXX,
        _______,  XXXXXXX,  XXXXXXX,                                KC_LGUI,                                XXXXXXX,  XXXXXXX,  _______,  _______,  _______,  _______)
};
// clang-format on

bool pre_process_record_user(uint16_t keycode, keyrecord_t *record) {
  if (keycode != KC_NLAY) return true;
  if (!game_mode_enabled && (!record->event.pressed || numbers_state != NUMBERS_OFF ||
      get_highest_layer(layer_state | default_layer_state) == PER_BASE)) {
    set_numbers_state(quick_numbers_next(numbers_state,
      record->event.pressed ? NUMBERS_THUMB_DOWN : NUMBERS_THUMB_UP));
#ifdef RGB_MATRIX_ENABLE
    if (record->event.pressed && numbers_state != NUMBERS_OFF) {
      numbers_indicator_led = g_led_config.matrix_co[record->event.key.row][record->event.key.col];
      if (numbers_indicator_led != NO_LED) ensure_indicator_lighting();
    }
#endif
  }
  return false;
}

void post_process_record_user(uint16_t keycode, keyrecord_t *record) {
  // Let QMK resolve and cache the action before dropping the layer, including for KC_NO.
  if (numbers_state != NUMBERS_OFF && record->event.pressed && IS_KEYEVENT(record->event)) {
    set_numbers_state(quick_numbers_next(numbers_state, NUMBERS_OTHER_DOWN));
  }
}

bool process_record_user(uint16_t keycode, keyrecord_t *record) {
  if (keycode == KC_NLCK) {
    if (record->event.pressed) set_numbers_state(quick_numbers_next(numbers_state, NUMBERS_LOCK_DOWN));
    return false;
  }
#ifdef RGB_MATRIX_ENABLE
  if (indicator_rgb_forced && IS_UNDERGLOW_KEYCODE(keycode)) {
    dynamic_indicator.active = game_indicator.active = false;
    restore_indicator_lighting();
  }
#endif
  if (keycode == KC_DTOG) {
    if (record->event.pressed && !game_mode_enabled) {
      dynamic_mode_enabled = !dynamic_mode_enabled;
      dynamic_typing_reset();
#ifdef RGB_MATRIX_ENABLE
      start_mode_indicator(&dynamic_indicator, record->event.key, dynamic_mode_enabled);
#endif
    }
    return false;
  }
  if (keycode == KC_DRST) {
    if (record->event.pressed) dynamic_typing_reset();
    return false;
  }
  if (!dynamic_typing_process(keycode, record, dynamic_mode_enabled && !game_mode_enabled &&
      get_highest_layer(layer_state | default_layer_state) == PER_BASE)) return false;
  switch (keycode) {
    case KC_GTOG:
      if (record->event.pressed) change_game(false, record->event.key);
      return false;
    case KC_GNXT:
      if (record->event.pressed && game_mode_enabled) change_game(true, record->event.key);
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

    /* Other characters */
    case KC_AO:
      if (record->event.pressed){
        tap_code16(KC_SCRL);
        tap_code16(KC_A);
        tap_code16(KC_ASTR);
        tap_code16(KC_SPC); // Space + backspace as workaround for ubuntu text editor - untested
        tap_code16(KC_BSPC);
      }
      return false; // Skip all further processing of this key
    case KC_AE:
      if (record->event.pressed){
        tap_code16(KC_SCRL);
        tap_code16(KC_A);
        tap_code16(KC_DQUO);
        tap_code16(KC_SPC); // Space + backspace as workaround for ubuntu text editor - untested
        tap_code16(KC_BSPC);
      }
      return false; // Skip all further processing of this key
    case KC_OE:
      if (record->event.pressed){
        tap_code16(KC_SCRL);
        tap_code16(KC_O);
        tap_code16(KC_DQUO);
        tap_code16(KC_SPC); // Space + backspace as workaround for ubuntu text editor - untested
        tap_code16(KC_BSPC);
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
        tap_code16(KC_SPC); // Space + backspace as workaround for ubuntu text editor - untested
        tap_code16(KC_BSPC);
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
    }

    if (!process_record_keychron_common(keycode, record)) {
        return false;
    }

    return true;
}
