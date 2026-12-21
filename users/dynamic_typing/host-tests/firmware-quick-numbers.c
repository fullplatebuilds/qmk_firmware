#include "quick_numbers.h"
#include <assert.h>

int main(void) {
    quick_numbers_state_t held = quick_numbers_next(NUMBERS_OFF, NUMBERS_THUMB_DOWN);
    assert(held == NUMBERS_HELD);

    quick_numbers_state_t armed = quick_numbers_next(held, NUMBERS_THUMB_UP);
    assert(armed == NUMBERS_ARMED);
    assert(quick_numbers_next(armed, NUMBERS_OTHER_DOWN) == NUMBERS_OFF);
    assert(quick_numbers_next(armed, NUMBERS_THUMB_DOWN) == NUMBERS_OFF);
    assert(quick_numbers_next(NUMBERS_OFF, NUMBERS_THUMB_UP) == NUMBERS_OFF);

    quick_numbers_state_t used = quick_numbers_next(held, NUMBERS_OTHER_DOWN);
    assert(used == NUMBERS_USED_WHILE_HELD);
    assert(quick_numbers_next(used, NUMBERS_OTHER_DOWN) == NUMBERS_USED_WHILE_HELD);
    assert(quick_numbers_next(used, NUMBERS_THUMB_UP) == NUMBERS_OFF);

    for (quick_numbers_state_t state = held; state <= used; state++) {
        quick_numbers_state_t locked = quick_numbers_next(state, NUMBERS_LOCK_DOWN);
        assert(locked == NUMBERS_LOCKED);
        assert(quick_numbers_next(locked, NUMBERS_THUMB_UP) == NUMBERS_LOCKED);
        assert(quick_numbers_next(locked, NUMBERS_OTHER_DOWN) == NUMBERS_LOCKED);
        assert(quick_numbers_next(locked, NUMBERS_THUMB_DOWN) == NUMBERS_OFF);
    }
}
