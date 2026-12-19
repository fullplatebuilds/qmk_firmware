#include "dynamic_core.h"
#include "dynamic_model.h"
#include <string.h>

typedef struct {
    uint16_t node;
    uint8_t last, penultimate, previous, before_previous;
} prediction_state;

static prediction_state state;
static prediction_state history[DT_HISTORY];
static uint8_t history_start, history_size;
static const char alphabet[] = "abcdefghijklmnopqrstuvwxyz'-";

void dt_reset(void) {
    state = (prediction_state){DT_ROOT, 0, 0, DT_NONE, DT_NONE};
    history_start = history_size = 0;
}

static bool letter(char character) {
    return character >= 'a' && character <= 'z';
}

void dt_feed(char character, uint8_t slot) {
    if (history_size == DT_HISTORY) {
        history_start = (history_start + 1) % DT_HISTORY;
        history_size--;
    }
    history[(history_start + history_size++) % DT_HISTORY] = state;
    if (character >= 'A' && character <= 'Z') character += 'a' - 'A';
    if (!letter(character) && !((character == '\'' || character == '-') && letter(state.last))) {
        state = (prediction_state){DT_ROOT, 0, 0, DT_NONE, DT_NONE};
        return;
    }
    uint16_t node = 0;
    for (uint16_t edge = dt_offsets[state.node]; edge < dt_offsets[state.node + 1]; edge++) {
        if (alphabet[dt_labels[edge]] == character) {
            node = dt_children[edge];
            break;
        }
    }
    state.node = node;
    state.penultimate = state.last;
    state.last = character;
    state.before_previous = state.previous;
    state.previous = slot;
}

void dt_backspace(void) {
    if (history_size) state = history[(history_start + --history_size) % DT_HISTORY];
    else dt_reset();
}

void dt_rank_letters(char output[26]) {
    uint8_t selected[28], size = 0;
    bool used[28] = {false};
    for (uint16_t edge = dt_offsets[state.node]; edge < dt_offsets[state.node + 1]; edge++) {
        uint8_t symbol = dt_labels[edge];
        selected[size++] = symbol;
        used[symbol] = true;
    }
    uint16_t fallback = 0;
    if (letter(state.last)) {
        fallback = 1 + state.last - 'a';
        if (letter(state.penultimate)) fallback = 27 + (state.penultimate - 'a') * 26 + state.last - 'a';
    }
    for (uint8_t index = 0; index < 26; index++) {
        uint8_t symbol = dt_fallback[fallback * 26 + index];
        if (!used[symbol]) selected[size++] = symbol;
    }
    while (size > 26) {
        uint8_t index = size - 1;
        while (selected[index] >= 26) index--;
        memmove(&selected[index], &selected[index + 1], size - index - 1);
        size--;
    }
    for (uint8_t index = 0; index < 26; index++) output[index] = alphabet[selected[index]];
}

void dt_mapping(char output[38]) {
    char letters[26];
    uint8_t order[26];
    uint16_t scores[26];
    dt_rank_letters(letters);
    memcpy(order, dt_base_order, sizeof(order));
    bool contextual = state.previous < DT_SLOT_COUNT;
    uint8_t direction = contextual && state.before_previous < DT_SLOT_COUNT ?
        dt_directions[state.before_previous * DT_SLOT_COUNT + state.previous] : 0;
    for (uint8_t index = 0; index < 26; index++) {
        uint8_t slot = order[index];
        scores[index] = contextual ? dt_scores[state.previous * 26 + index] : index + 1;
        if (contextual) {
            uint8_t next_direction = dt_directions[state.previous * DT_SLOT_COUNT + slot];
            if (direction && next_direction && direction != next_direction) scores[index] += DT_REVERSAL;
            if (slot == state.before_previous) scores[index] += DT_REPEAT_KEY;
            else if (state.before_previous < DT_SLOT_COUNT &&
                     dt_fingers[slot] == dt_fingers[state.before_previous]) scores[index] += DT_REPEAT_FINGER;
        }
    }
    // Stable insertion sort preserves the baseline tie-break order.
    for (uint8_t index = 1; index < 26; index++) {
        uint8_t slot = order[index], position = index;
        uint16_t score = scores[index];
        while (position && scores[position - 1] > score) {
            order[position] = order[position - 1];
            scores[position] = scores[position - 1];
            position--;
        }
        order[position] = slot;
        scores[position] = score;
    }
    memset(output, 0, 38);
    for (uint8_t index = 0; index < 26; index++) output[order[index]] = letters[index];
}
