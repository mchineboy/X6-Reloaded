#ifndef X6_KEYBOARD_H
#define X6_KEYBOARD_H
#include <stdint.h>

/* LKeyBoardDev sends complete matrix combinations, not individual key edges.
 * A combination change can release the old code before pressing the new one.
 * Keep a released combination for two 10 ms system ticks so a frame between
 * those reports does not see a false direction release. New presses are immediate.
 * Only the keyboard callback writes this state; the frame loop takes snapshots. */
#define X6_KEYBOARD_SETTLE_TICKS 2u
#define X6_KEYBOARD_MATRIX 0x3ffu
#define X6_KEYBOARD_RELEASING 0x80000000u
struct x6_keyboard {
    volatile uint32_t matrix, released_at, special;
};

static inline void x6_keyboard_event(struct x6_keyboard *k, uint32_t code,
    int32_t value, uint32_t now)
{
    if (value < 0 || value > 2) return;
    uint32_t special = code == 0x2a1 ? 0x400u : code == 0x1f6 ? 0x800u :
        code == 0x1c3 ? 0x1000u : 0;
    if (special) {
        k->special = value ? k->special | special : k->special & ~special;
    } else if (code && code <= X6_KEYBOARD_MATRIX && code != 0x1d4 && code != 0x1b2) {
        if (value) k->matrix = code; /* A new complete snapshot replaces the old one. */
        else if (k->matrix == code) {
            k->released_at = now;
            k->matrix = code | X6_KEYBOARD_RELEASING;
        }
        /* Ignore a late release of a combination already replaced by a new one. */
    }
}

static inline uint32_t x6_keyboard_read(const struct x6_keyboard *k, uint32_t now)
{
    uint32_t matrix = k->matrix;
    if ((matrix & X6_KEYBOARD_RELEASING) &&
        (int32_t)(now - k->released_at) >= (int32_t)X6_KEYBOARD_SETTLE_TICKS) matrix = 0;
    return (matrix & X6_KEYBOARD_MATRIX) | k->special;
}
#endif
