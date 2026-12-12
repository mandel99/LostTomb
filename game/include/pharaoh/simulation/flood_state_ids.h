#ifndef PHARAOH_SIMULATION_FLOOD_STATE_IDS_H
#define PHARAOH_SIMULATION_FLOOD_STATE_IDS_H
/* The flood world state (PharaohFloodWorld.state, 0x00D386D4). The season
   update 0x004BE770 sets 1 in the 28 cycles before a flood, 2 while the
   water rises, 3 at the crest, 4 while it recedes, 5 in the 28 cycles
   after it and 6 otherwise or without a floodplain; it floods the tile
   lists in state 2 and drains them in state 4. */
typedef enum PharaohFloodState {
    FloodStateImminent = 1,
    FloodStateRising = 2,
    FloodStateCrest = 3,
    FloodStateReceding = 4,
    FloodStateEnded = 5,
    FloodStateNone = 6
} PharaohFloodState;
#endif
