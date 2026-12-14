/* Boarding of queued passengers onto a ferry. */
#include "walker/FerryBoarding.h"

enum {
    WalkerRecords = 2000,
    StateActive = 1,
    ActionWaiting = 7,
    ActionOnBoard = 6,
    TypeDonkey = 0x15,
    TypeDeliveryBoy = 0x42,
    TypeTrain56 = 0x56,
    TypeTrain60 = 0x60
};

static void Detach(FerryBoardingContext *c, int32_t walkerId)
{
    WalkerDetachSlotLink(c->walkers, c->slotWalkers, walkerId);
    WalkerDetachFromTile(c->tileChain, walkerId);
}

/* Followers (donkeys, delivery boys, trains) leave the map with their leader. */
static void DetachFollowers(FerryBoardingContext *c, int32_t leader)
{
    for (int32_t id = 1; id < WalkerRecords; ++id) {
        int32_t found;
        switch (c->walkers[id].type) {
        case TypeDonkey: found = CaravanLeaderOfDonkey(c->walkers, id); break;
        case TypeDeliveryBoy: found = DeliveryBoyFindBuyer(c->walkers, id); break;
        case TypeTrain56: case TypeTrain60: found = WalkerTrainLeader(c->walkers, id); break;
        default: continue;
        }
        if (found == leader) {
            Detach(c, id);
        }
    }
}

void FerryBoardPassengers(FerryBoardingContext *c, int32_t ferryWalkerId,
    int32_t buildingId, int32_t count)
{
    RingQueue *queue = &c->queues[c->buildings[buildingId].ferryQueueId].queue;
    const int32_t path = c->walkers[ferryWalkerId].formationId;
    /* Passenger i is the DWORD after the active byte word: path * 11 + 1 + i. */
    int32_t *slots = (int32_t *)(void *)c->paths;

    if (RingQueueSize(queue) <= count) {
        count = RingQueueSize(queue);
    }
    for (int32_t i = 0; i < count; ++i) {
        const int32_t id = RingQueuePop(queue);
        WalkerQueryRecord *w = &c->walkers[id];

        if (w->state != StateActive || w->actionState != ActionWaiting) {
            continue;
        }
        w->actionState = ActionOnBoard;
        w->imageId = 0;
        slots[path * 11 + 1 + i] = id;
        if (w->cartImageId != 0) {
            w->cartImageId = 0;
        }
        Detach(c, id);
        DetachFollowers(c, id);
    }
}
