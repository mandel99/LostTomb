#include "pharaoh/walker/plague_citizen_live.h"

void pharaoh_walker_showman_retire_live(const PharaohShowmanRetireLive *c)
{
    c->walkers[*c->current_walker].state = 2;
}
