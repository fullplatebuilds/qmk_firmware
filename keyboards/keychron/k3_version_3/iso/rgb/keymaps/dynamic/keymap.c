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

enum layers {
  STD_BASE,
  STD_FN,
  PER_BASE,
  PER_FUNCTION,
  PER_NUMBERS_NAVIGATION,
  PER_UTILS,
  PER_SYMBOLS,
  PER_MISC,
};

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
  KC_DRST
};

static bool left_shift = false;
static bool left_ctrl = false;
static bool left_alt = false;
static bool dynamic_mode_enabled = false;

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
        XXXXXXX,  XXXXXXX,  XXXXXXX,  ESC_FUN,  SPC_NUM,  TAB_UTIL, KC_ENT,   BSPC_SYM, DEL_MISC, XXXXXXX,  XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_ENT,             XXXXXXX,
        XXXXXXX,  KC_DTOG,  XXXXXXX,  XXXXXXX,  KC_LALT,  KC_LCTL,  KC_LSFT,  KC_RCTL,  KC_RALT,  KC_RSFT,  XXXXXXX,  XXXXXXX,            XXXXXXX,  KC_UP,    XXXXXXX,
        XXXXXXX,  XXXXXXX,  XXXXXXX,                                KC_LGUI,                                XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_LEFT,  KC_DOWN,  KC_RGHT),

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

    [PER_MISC] = LAYOUT_iso_85(
        _______,  KC_LGUI,  KC_3,     _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  UG_NEXT,  UG_TOGG,
        _______,  _______,  _______,  _______,  _______,  _______,  KC_UNDO,  _______,  _______,  KC_E_AP,  _______,  _______,  _______,  KC_BSPC,            _______,
        _______,  _______,  _______,  _______,  _______,  KC_REDO,  _______,  _______,  _______,  _______,  _______,  _______,  _______,                      _______,
        _______,  _______,  _______,  KC_APP,   KC_SPC,   KC_TAB,   KC_ENT,   KC_NO,    KC_TRNS,  _______,  _______,  _______,  _______,  KC_ENT,             _______,
        _______,  _______,  _______,  _______,  KC_LALT,  KC_LCTL,  KC_LSFT,  KC_RCTL,  KC_RALT,  KC_RSFT,  _______,  _______,            _______,  KC_UP,    _______,
        _______,  _______,  _______,                                KC_LGUI,                                _______,  _______,  _______,  KC_LEFT,  KC_DOWN,  KC_RGHT)
};
// clang-format on

bool process_record_user(uint16_t keycode, keyrecord_t *record) {
  if (keycode == KC_DTOG) {
    if (record->event.pressed) {
      dynamic_mode_enabled = !dynamic_mode_enabled;
      dynamic_typing_reset();
    }
    return false;
  }
  if (keycode == KC_DRST) {
    if (record->event.pressed) dynamic_typing_reset();
    return false;
  }
  if (!dynamic_typing_process(keycode, record, dynamic_mode_enabled &&
      get_highest_layer(layer_state | default_layer_state) == PER_BASE)) return false;
  switch (keycode) {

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
