#include "check.h"
#include "gopc/freecell.h"
#include <string.h>

int main(void)
{
    freecell_state s;
    s.base.rule = GOPC_RULE_FREECELL_STANDARD;
    memset(s.base.position, GOPC_POSITION_OUTSIDE, sizeof s.base.position);
    memset(s.base.position, 0xB0, 52);
    s.base.position[51] = 0;
    CHECK(!freecell_is_won(&s) && !freecell_is_lost(&s));
    CHECK(freecell_can_move_to_foundation(&s, 51));
    s = freecell_do_move_to_foundation(&s, 51);
    CHECK(freecell_is_won(&s) && !freecell_is_lost(&s));

    /* All exposed cards are black non-aces, with no free cells or columns. */
    uint8_t buried = 0;
    for (uint8_t id = 0; id < 52; ++id) {
        if (id >= 24 && id <= 46 && id % 2 == 0) {
            uint8_t n = (id - 24) / 2;
            s.base.position[id] = n < 8 ? 40 + n : 0xA0 + n - 8;
        } else {
            s.base.position[id] = buried++;
        }
    }
    CHECK(!freecell_is_won(&s) && freecell_is_lost(&s));
    /* Expose a red nine in a cell: it can move onto a black ten and back. */
    uint8_t pos = s.base.position[33];
    s.base.position[33] = s.base.position[40];
    s.base.position[40] = pos;
    CHECK(!freecell_is_lost(&s) && freecell_can_move_to_tableau(&s, 33, 6));
    freecell_state next = freecell_do_move_to_tableau(&s, 33, 6);
    CHECK(!freecell_is_lost(&next) && freecell_can_move_to_cell(&next, 33));
    next = freecell_do_move_to_cell(&next, 33);
    CHECK(memcmp(&s, &next, sizeof s) == 0);
    return 0;
}
