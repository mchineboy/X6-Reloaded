#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "x6_keyboard.h"

static void combinations(void)
{
    const uint32_t directions[] = {1, 2, 4, 8, 5, 9, 6, 10};
    const uint32_t actions[] = {0x10, 0x20, 0x40, 0x80, 0x30, 0xf0};
    for (unsigned d = 0; d < sizeof directions / sizeof *directions; ++d)
        for (unsigned a = 0; a < sizeof actions / sizeof *actions; ++a) {
            struct x6_keyboard k = {0};
            uint32_t dir = directions[d], chord = dir | actions[a];
            x6_keyboard_event(&k, dir, 1, 100);
            assert(x6_keyboard_read(&k, 100) == dir);
            x6_keyboard_event(&k, dir, 0, 101);
            /* Frames between separate release/press packets must retain direction. */
            assert(x6_keyboard_read(&k, 101) == dir);
            assert(x6_keyboard_read(&k, 102) == dir);
            x6_keyboard_event(&k, chord, 1, 102);
            assert(x6_keyboard_read(&k, 102) == chord);
            x6_keyboard_event(&k, chord, 2, 103);
            assert(x6_keyboard_read(&k, 103) == chord);
            x6_keyboard_event(&k, chord, 0, 104);
            assert(x6_keyboard_read(&k, 104) == chord);
            x6_keyboard_event(&k, dir, 1, 105);
            assert(x6_keyboard_read(&k, 105) == dir); /* No stuck action. */
            x6_keyboard_event(&k, dir, 0, 106);
            assert(x6_keyboard_read(&k, 107) == dir);
            assert(x6_keyboard_read(&k, 108) == 0); /* Genuine release is bounded. */

            /* Also handle a new snapshot arriving before a late old release. */
            x6_keyboard_event(&k, dir, 1, 110);
            x6_keyboard_event(&k, chord, 1, 111);
            x6_keyboard_event(&k, dir, 0, 112);
            assert(x6_keyboard_read(&k, 115) == chord);
            x6_keyboard_event(&k, dir, 1, 116);
            x6_keyboard_event(&k, chord, 0, 117);
            assert(x6_keyboard_read(&k, 120) == dir);
        }
}

int main(void)
{
    combinations();
    struct x6_keyboard k = {0};
    x6_keyboard_event(&k, 2, 1, UINT32_MAX - 1);
    x6_keyboard_event(&k, 2, 0, UINT32_MAX);
    assert(x6_keyboard_read(&k, 0) == 2);
    assert(x6_keyboard_read(&k, 1) == 0);
    x6_keyboard_event(&k, 2, 1, 10);
    x6_keyboard_event(&k, 2, 0, 11);
    assert(x6_keyboard_read(&k, 10) == 2); /* Callback after the frame's timer read. */
    const uint32_t codes[] = {0x2a1, 0x1f6, 0x1c3}, bits[] = {0x400, 0x800, 0x1000};
    for (unsigned i = 0; i < 3; ++i) {
        k = (struct x6_keyboard){0};
        x6_keyboard_event(&k, codes[i], 1, 10);
        x6_keyboard_event(&k, 0x22, 1, 10);
        assert(x6_keyboard_read(&k, 10) == (bits[i] | 0x22));
        x6_keyboard_event(&k, codes[i], 0, 10);
        assert(x6_keyboard_read(&k, 10) == 0x22); /* Special releases stay immediate. */
        x6_keyboard_event(&k, 0x22, 0, 11);
        x6_keyboard_event(&k, codes[i], 1, 11);
        assert(x6_keyboard_read(&k, 13) == bits[i]);
    }
    k = (struct x6_keyboard){0};
    const uint32_t ignored[] = {0, 0x1d4, 0x1b2, 0x400, UINT32_MAX};
    for (unsigned i = 0; i < sizeof ignored / sizeof *ignored; ++i)
        x6_keyboard_event(&k, ignored[i], 1, 0);
    x6_keyboard_event(&k, 2, -1, 0);
    x6_keyboard_event(&k, 2, 3, 0);
    assert(x6_keyboard_read(&k, 0) == 0);
    puts("PASS keyboard: 48 direction/action transitions, releases, repeats, special keys and tick wrap");
    return 0;
}
