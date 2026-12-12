#ifndef PHARAOH_WALKER_WALKER_MOTION_IDS_H
#define PHARAOH_WALKER_WALKER_MOTION_IDS_H

/* Walker record direction values. 0-7 follow the neighbour offset table
   (-228, -227, 1, 229, 228, 227, -1, -229: one row up is the top). The
   movement code sets 8 when the walker reached its destination, 9 when a
   blocked tile forces a new route (the walker detaches its route) and 10
   when no route exists (the walker dies). */
typedef enum PharaohWalkerDirection {
    WalkerDirectionTop = 0,
    WalkerDirectionTopRight = 1,
    WalkerDirectionRight = 2,
    WalkerDirectionBottomRight = 3,
    WalkerDirectionBottom = 4,
    WalkerDirectionBottomLeft = 5,
    WalkerDirectionLeft = 6,
    WalkerDirectionTopLeft = 7,
    WalkerDirectionArrived = 8,
    WalkerDirectionReroute = 9,
    WalkerDirectionLost = 10
} PharaohWalkerDirection;

/* Walker action states shared by every walker type: 4 counts the corpse
   ticks (pharaoh_walker_wait_tick, dead after 127) and 5 runs the melee
   tick. Other action values depend on the walker type. */
typedef enum PharaohWalkerAction {
    WalkerActionDying = 4,
    WalkerActionFighting = 5
} PharaohWalkerAction;

#endif
