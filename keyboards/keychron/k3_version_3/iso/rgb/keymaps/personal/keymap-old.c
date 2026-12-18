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
#include "keychron_common.h"
#include "print.h"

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
  PER_MISC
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
  KC_E_AP
};

static bool left_shift = false;
static bool left_ctrl = false;
static bool left_alt = false;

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
    default:
      return true; // Process all other keycodes normally
  }
}

const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = {
[STD_BASE] = LAYOUT_iso_85(
     KC_ESC,   KC_F1,    KC_F2,    KC_F3,    KC_F4,    KC_F5,    KC_F6,    KC_F7,    KC_F8,    KC_F9,    KC_F10,   KC_F11,   KC_F12,   KC_PSCR,  KC_DEL,   RGB_MOD,
     KC_GRV,   KC_1,     KC_2,     KC_3,     KC_4,     KC_5,     KC_6,     KC_7,     KC_8,     KC_9,     KC_0,     KC_MINS,  KC_EQL,   KC_BSPC,            KC_PGUP,
     KC_TAB,   KC_Q,     KC_W,     KC_E,     KC_R,     KC_T,     KC_Y,     KC_U,     KC_I,     KC_O,     KC_P,     KC_LBRC,  KC_RBRC,                      KC_PGDN,
     KC_CAPS,  KC_A,     KC_S,     KC_D,     KC_F,     KC_G,     KC_H,     KC_J,     KC_K,     KC_L,     KC_SCLN,  KC_QUOT,  KC_BSLS,  KC_ENT,             KC_HOME,
     KC_LSFT,  KC_NUBS,  KC_Z,     KC_X,     KC_C,     KC_V,     KC_B,     KC_N,     KC_M,     KC_COMM,  KC_DOT,   KC_SLSH,            KC_RSFT,  KC_UP,    KC_END,
     KC_LCTL,  KC_LWIN,  KC_LALT,                                KC_SPC,                                 KC_RALT,  FN_MOD,   KC_RCTL,  KC_LEFT,  KC_DOWN,  KC_RGHT),

[STD_FN] = LAYOUT_iso_85(
     KC_TRNS,  KC_BRID,  KC_BRIU,  KC_TASK,  KC_FILE,  RGB_VAD,  RGB_VAI,  KC_MPRV,  KC_MPLY,  KC_MNXT,  KC_MUTE,  KC_VOLD,  KC_VOLU,  KC_TRNS,  KC_TRNS,  RGB_TOG,
     KC_TRNS,  BT_HST1,  BT_HST2,  BT_HST3,  KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_TRNS,            KC_TRNS,
     RGB_TOG,  RGB_MOD,  RGB_VAI,  RGB_HUI,  RGB_SAI,  RGB_SPI,  KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_TRNS,                      KC_TRNS,
     KC_TRNS,  RGB_RMOD, RGB_VAD,  RGB_HUD,  RGB_SAD,  RGB_SPD,  KC_TRNS,  KC_J,     KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_TRNS,            KC_TRNS,
     KC_TRNS,  KC_TRNS,  KC_Z,     KC_TRNS,  KC_TRNS,  KC_TRNS,  BAT_LVL,  NK_TOGG,  KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_TRNS,            KC_TRNS,  KC_TRNS,  KC_TRNS,
     KC_TRNS,  KC_TRNS,  KC_TRNS,                                KC_TRNS,                                KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_TRNS),

[PER_BASE] = LAYOUT_iso_85(
     XXXXXXX,  KC_LWIN,  KC_OE,    KC_W,     KC_F,     KC_P,     KC_B,     KC_J,     KC_L,     KC_U,     KC_Y,     KC_AE,    KC_AO,    FN_MOD,   RGB_MOD,  RGB_TOG,
     XXXXXXX,  KC_Q,     KC_A,     KC_R,     KC_S,     KC_T,     KC_G,     KC_M,     KC_N,     KC_E,     KC_I,     KC_O,     KC_QUOT,  KC_BSPC,            XXXXXXX,
     XXXXXXX,  KC_Z,     KC_X,     KC_C,     KC_D,     KC_V,     KC_SLEP,  KC_K,     KC_H,     KC_COMM,  KC_DOT,   KC_SLSH,  XXXXXXX,  KC_ENT,             XXXXXXX,
     XXXXXXX,  XXXXXXX,  XXXXXXX,  ESC_FUN,  SPC_NUM,  TAB_UTIL, KC_ENT,   BSPC_SYM, DEL_MISC, XXXXXXX,  XXXXXXX,  XXXXXXX,            XXXXXXX,            XXXXXXX,
     XXXXXXX,  KC_BTN1,  KC_BTN2,  KC_BTN3,  KC_LALT,  KC_LCTL,  KC_LSFT,  KC_RCTL,  KC_RALT,  XXXXXXX,  XXXXXXX,  XXXXXXX,            XXXXXXX,  KC_UP,    XXXXXXX,
     XXXXXXX,  XXXXXXX,  XXXXXXX,                                KC_LWIN,                                XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_LEFT,  KC_DOWN,  KC_RGHT),


[PER_FUNCTION] = LAYOUT_iso_85(
     XXXXXXX,  XXXXXXX,  KC_F12,   KC_F7,    KC_F8,    KC_F9,    KC_PSCR,  KC_NO,    KC_NO,    KC_NO,    KC_NO,    KC_NO,    XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_TRNS,
     XXXXXXX,  XXXXXXX,  KC_F11,   KC_F4,    KC_F5,    KC_F6,    KC_SCRL,  KC_NO,    KC_NO,    KC_NO,    KC_NO,    KC_NO,    XXXXXXX,  KC_TRNS,            XXXXXXX,
     XXXXXXX,  KC_F10,   KC_F1,    KC_F2,    KC_F3,    KC_PAUS,  XXXXXXX,  KC_NO,    KC_NO,    KC_NO,    KC_NO,    KC_NO,    XXXXXXX,  KC_TRNS,            XXXXXXX,
     XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_TRNS,  KC_NO,    KC_NO,    KC_ENT,   KC_BSPC,  KC_DEL,   XXXXXXX,  XXXXXXX,  XXXXXXX,            XXXXXXX,            XXXXXXX,
     XXXXXXX,  XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_LALT,  KC_LCTL,  KC_LSFT,  KC_RCTL,  KC_RALT,  XXXXXXX,  XXXXXXX,  XXXXXXX,            XXXXXXX,  KC_TRNS,  XXXXXXX,
     XXXXXXX,  XXXXXXX,  XXXXXXX,                                KC_LWIN,                                XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_TRNS,  KC_TRNS,  KC_TRNS),

[PER_NUMBERS_NAVIGATION] = LAYOUT_iso_85(
     XXXXXXX,  XXXXXXX,  KC_LBRC,  KC_7,     KC_8,     KC_9,     KC_BSLS,  KC_REDO,  KC_PASTE, KC_COPY,  KC_CUT,   KC_UNDO,  XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_TRNS,
     XXXXXXX,  KC_EQL,   KC_SCLN,  KC_4,     KC_5,     KC_6,     KC_0,     KC_CAPS,  KC_LEFT,  KC_DOWN,  KC_UP,    KC_RGHT,  XXXXXXX,  KC_TRNS,            XXXXXXX,
     XXXXXXX,  KC_PLUS,  KC_1,     KC_2,     KC_3,     KC_DOT,   XXXXXXX,  KC_INS,   KC_HOME,  KC_PGDN,  KC_PGUP,  KC_END,   XXXXXXX,  KC_TRNS,            XXXXXXX,
     XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_NO,    KC_TRNS,  KC_NO,    KC_ENT,   KC_LPRN,  KC_RPRN,  XXXXXXX,  XXXXXXX,  XXXXXXX,            XXXXXXX,            XXXXXXX,
     XXXXXXX,  XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_LALT,  KC_LCTL,  KC_LSFT,  KC_RCTL,  KC_RALT,  XXXXXXX,  XXXXXXX,  XXXXXXX,            XXXXXXX,  KC_TRNS,  XXXXXXX,
     XXXXXXX,  XXXXXXX,  XXXXXXX,                                KC_LWIN,                                XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_TRNS,  KC_TRNS,  KC_TRNS),

[PER_UTILS] = LAYOUT_iso_85(
     XXXXXXX,  XXXXXXX,  KC_LBRC,  KC_7,     KC_8,     KC_CUT,   KC_CUT,   KC_NO,    KC_NO,    KC_NO,    KC_NO,    KC_NO,    XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_TRNS,
     XXXXXXX,  XXXXXXX,  KC_COLN,  KC_4,     KC_5,     KC_COPY,  KC_UNDO,  KC_NO,    KC_NO,    KC_NO,    KC_NO,    KC_NO,    XXXXXXX,  KC_TRNS,            XXXXXXX,
     XXXXXXX,  KC_GRV,   KC_1,     KC_2,     KC_PASTE, KC_REDO,  XXXXXXX,  KC_NO,    KC_NO,    KC_NO,    KC_NO,    KC_NO,    XXXXXXX,  KC_TRNS,            XXXXXXX,
     XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_NO,    KC_NO,    KC_TRNS,  KC_ENT,   KC_TMUX,  KC_TMUX,  XXXXXXX,  XXXXXXX,  XXXXXXX,            XXXXXXX,            XXXXXXX,
     XXXXXXX,  XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_LALT,  KC_LCTL,  KC_LSFT,  KC_RCTL,  KC_RALT,  XXXXXXX,  XXXXXXX,  XXXXXXX,            XXXXXXX,  KC_TRNS,  XXXXXXX,
     XXXXXXX,  XXXXXXX,  XXXXXXX,                                KC_LWIN,                                XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_TRNS,  KC_TRNS,  KC_TRNS),

[PER_SYMBOLS] = LAYOUT_iso_85(
     XXXXXXX,  XXXXXXX,  KC_LCBR,  KC_AMPR,  KC_ASTR,  KC_LPRN,  KC_RCBR,  KC_NO,    KC_NO,    KC_LBRC,  KC_RBRC,  KC_NO,    XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_TRNS,
     XXXXXXX,  XXXXXXX,  KC_COLN,  KC_DLR,   KC_PERC,  KC_CIRC,  KC_PLUS,  KC_LCBR,  KC_WSPL,  KC_TRML,  KC_TRMR,  KC_WSPR,  KC_RCBR,  KC_TRNS,            XXXXXXX,
     XXXXXXX,  KC_TILD,  KC_EXLM,  KC_AT,    KC_HASH,  KC_PIPE,  XXXXXXX,  KC_NO,    KC_NO,    KC_LTHN,  KC_GTHN,  KC_NO,    XXXXXXX,  KC_TRNS,            XXXXXXX,
     XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_LWIN,  KC_MINS,  KC_UNDS,  KC_ENT,   KC_TRNS,  KC_NO,    XXXXXXX,  XXXXXXX,  XXXXXXX,            XXXXXXX,            XXXXXXX,
     XXXXXXX,  XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_LALT,  KC_LCTL,  KC_LSFT,  KC_RCTL,  KC_RALT,  XXXXXXX,  XXXXXXX,  XXXXXXX,            XXXXXXX,  KC_TRNS,  XXXXXXX,
     XXXXXXX,  XXXXXXX,  XXXXXXX,                                KC_LWIN,                                XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_TRNS,  KC_TRNS,  KC_TRNS),

[PER_MISC] = LAYOUT_iso_85(
     XXXXXXX,  XXXXXXX,  KC_3,     KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_TRNS,  XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_TRNS,
     XXXXXXX,  XXXXXXX,  KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_UNDO,  KC_TRNS,  KC_TRNS,  KC_E_AP,  KC_TRNS,  KC_TRNS,  XXXXXXX,  KC_TRNS,            XXXXXXX,
     XXXXXXX,  KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_REDO,  XXXXXXX,  KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_TRNS,  KC_TRNS,  XXXXXXX,  KC_TRNS,            XXXXXXX,
     XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_APP,   KC_SPC,   KC_TAB,   KC_ENT,   KC_NO,    KC_TRNS,  XXXXXXX,  XXXXXXX,  XXXXXXX,            XXXXXXX,            XXXXXXX,
     XXXXXXX,  XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_LALT,  KC_LCTL,  KC_LSFT,  KC_RCTL,  KC_RALT,  XXXXXXX,  XXXXXXX,  XXXXXXX,            XXXXXXX,  KC_TRNS,  XXXXXXX,
     XXXXXXX,  XXXXXXX,  XXXXXXX,                                KC_LWIN,                                XXXXXXX,  XXXXXXX,  XXXXXXX,  KC_TRNS,  KC_TRNS,  KC_TRNS),
};
