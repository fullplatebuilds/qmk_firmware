#include "dynamic_core.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void) {
    char line[1024], output[38];
    dt_reset();
    while (fgets(line, sizeof(line), stdin)) {
        if (line[0] == 'R') dt_reset();
        else if (line[0] == 'U') dt_backspace();
        else if (line[0] == 'F') {
            unsigned character, slot;
            if (sscanf(line + 1, "%u %u", &character, &slot) != 2) return 1;
            dt_feed((char)character, (uint8_t)slot);
        } else if (line[0] == 'P') {
            dt_reset();
            for (size_t index = 1; line[index] && line[index] != '\n'; index++) dt_feed(line[index], DT_NONE);
            dt_rank_letters(output);
            fwrite(output, 1, 26, stdout);
            putchar('\n');
        } else if (line[0] == 'M') {
            dt_mapping(output);
            for (unsigned index = 0; index < 38; index++) putchar(output[index] ? output[index] : '.');
            putchar('\n');
        } else return 2;
    }
    return ferror(stdin) ? 3 : 0;
}
