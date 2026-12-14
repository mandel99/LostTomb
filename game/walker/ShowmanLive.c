#include "walker/PlagueCitizenLive.h"
#include "walker/WalkerStateIds.h"

void WalkerShowmanRetireLive(const ShowmanRetireLive *c)
{
    c->walkers[*c->currentWalker].state = WalkerStateDead;
}
