#pragma once
#include QMK_KEYBOARD_H

void dynamic_typing_reset(void);
bool dynamic_typing_process(uint16_t keycode, keyrecord_t *record, bool active);
