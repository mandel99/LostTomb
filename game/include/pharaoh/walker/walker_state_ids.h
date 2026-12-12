#ifndef PHARAOH_WALKER_WALKER_STATE_IDS_H
#define PHARAOH_WALKER_WALKER_STATE_IDS_H
/* The walker record state byte (PharaohWalkerQueryRecord.state). The
   walker creation routine 0x004B4800 takes a record whose state is 0 and
   sets 1; 0x004BD250 sets 2, and the walker update cycle 0x00489B70
   deletes the current walker when its state is 2. */
typedef enum PharaohWalkerState {
    WalkerStateUnused = 0,
    WalkerStateAlive = 1,
    WalkerStateDead = 2
} PharaohWalkerState;
#endif
