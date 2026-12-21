#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "keycodes.h"

#define MATRIX_ROWS 6
#define MATRIX_COLS 16
#define MOD_MASK_CTRL 0x11
#define MOD_MASK_SHIFT 0x22
#define MOD_MASK_ALT 0x44
#define MOD_MASK_GUI 0x88
#define QK_LAYER_TAP_GET_TAP_KEYCODE(code) ((code) & 0xFF)

typedef struct {
    struct {
        struct { uint8_t row, col; } key;
        bool pressed;
    } event;
    struct { uint8_t count; } tap;
} keyrecord_t;

uint8_t get_mods(void);
uint8_t get_weak_mods(void);
uint8_t get_oneshot_mods(void);
void register_code(uint8_t keycode);
void unregister_code(uint8_t keycode);
