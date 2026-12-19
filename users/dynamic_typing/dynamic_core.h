#pragma once
#include <stdbool.h>
#include <stdint.h>

#define DT_NONE 255
#define DT_HISTORY 128

void dt_reset(void);
void dt_feed(char character, uint8_t slot);
void dt_backspace(void);
void dt_mapping(char output[38]);
void dt_rank_letters(char output[26]);
