#pragma once

typedef enum {
  NUMBERS_OFF,
  NUMBERS_HELD,
  NUMBERS_ARMED,
  NUMBERS_USED_WHILE_HELD,
  NUMBERS_LOCKED,
} quick_numbers_state_t;

typedef enum {
  NUMBERS_THUMB_DOWN,
  NUMBERS_THUMB_UP,
  NUMBERS_OTHER_DOWN,
  NUMBERS_LOCK_DOWN,
} quick_numbers_event_t;

static inline quick_numbers_state_t quick_numbers_next(quick_numbers_state_t state, quick_numbers_event_t event) {
  switch (event) {
    case NUMBERS_THUMB_DOWN:
      return state == NUMBERS_OFF ? NUMBERS_HELD : NUMBERS_OFF;
    case NUMBERS_THUMB_UP:
      if (state == NUMBERS_HELD) return NUMBERS_ARMED;
      if (state == NUMBERS_USED_WHILE_HELD) return NUMBERS_OFF;
      return state;
    case NUMBERS_OTHER_DOWN:
      if (state == NUMBERS_HELD) return NUMBERS_USED_WHILE_HELD;
      if (state == NUMBERS_ARMED) return NUMBERS_OFF;
      return state;
    case NUMBERS_LOCK_DOWN:
      return state == NUMBERS_OFF ? NUMBERS_OFF : NUMBERS_LOCKED;
  }
  return state;
}
