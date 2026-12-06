/* Boarding of queued passengers onto a ferry. */
#include "pharaoh/walker/ferry_boarding.h"

enum {
    WALKER_RECORDS = 2000,
    STATE_ACTIVE = 1,
    ACTION_WAITING = 7,
    ACTION_ON_BOARD = 6,
    TYPE_DONKEY = 0x15,
    TYPE_DELIVERY_BOY = 0x42,
    TYPE_TRAIN_56 = 0x56,
    TYPE_TRAIN_60 = 0x60
};

static void detach(PharaohFerryBoardingContext *c, int32_t walker_id)
{
    pharaoh_walker_detach_slot_link(c->walkers, c->slot_walkers, walker_id);
    pharaoh_walker_detach_from_tile(c->tile_chain, walker_id);
}

/* Followers (donkeys, delivery boys, trains) leave the map with their leader. */
static void detach_followers(PharaohFerryBoardingContext *c, int32_t leader)
{
    for (int32_t id = 1; id < WALKER_RECORDS; ++id) {
        int32_t found;
        switch (c->walkers[id].type) {
        case TYPE_DONKEY: found = pharaoh_caravan_leader_of_donkey(c->walkers, id); break;
        case TYPE_DELIVERY_BOY: found = pharaoh_delivery_boy_find_buyer(c->walkers, id); break;
        case TYPE_TRAIN_56: case TYPE_TRAIN_60: found = pharaoh_walker_train_leader(c->walkers, id); break;
        default: continue;
        }
        if (found == leader) {
            detach(c, id);
        }
    }
}

void pharaoh_ferry_board_passengers(PharaohFerryBoardingContext *c, int32_t ferry_walker_id,
    int32_t building_id, int32_t count)
{
    PharaohRingQueue *queue = &c->queues[c->buildings[building_id].runtime_value_ca].queue;
    const int32_t path = c->walkers[ferry_walker_id].formation_id;
    /* Passenger i is the DWORD after the active byte word: path * 11 + 1 + i. */
    int32_t *slots = (int32_t *)(void *)c->paths;

    if (pharaoh_ring_queue_size(queue) <= count) {
        count = pharaoh_ring_queue_size(queue);
    }
    for (int32_t i = 0; i < count; ++i) {
        const int32_t id = pharaoh_ring_queue_pop(queue);
        PharaohWalkerQueryRecord *w = &c->walkers[id];

        if (w->state != STATE_ACTIVE || w->action_state != ACTION_WAITING) {
            continue;
        }
        w->action_state = ACTION_ON_BOARD;
        w->image_id = 0;
        slots[path * 11 + 1 + i] = id;
        if (w->cart_image_id != 0) {
            w->cart_image_id = 0;
        }
        detach(c, id);
        detach_followers(c, id);
    }
}
