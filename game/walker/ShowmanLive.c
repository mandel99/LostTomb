#include "walker/PlagueCitizenLive.h"

void WalkerShowmanRetireLive(const ShowmanRetireLive *c)
{
    c->walkers[*c->currentWalker].state = 2;
}
