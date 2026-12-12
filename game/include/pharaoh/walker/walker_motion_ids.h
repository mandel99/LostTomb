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
   tick. A walker crossing by ferry is hidden in 6 (the ferry's passenger
   check and the ship unload take it from there) and waits for the ferry in
   7 (dies when no longer queued). Other action values depend on the walker
   type. */
typedef enum PharaohWalkerAction {
    WalkerActionDying = 4,
    WalkerActionFighting = 5,
    WalkerActionOnFerry = 6,
    WalkerActionWaitingForFerry = 7
} PharaohWalkerAction;

/* Player soldier (WalkerTypeArcher, WalkerTypeInfantry,
   WalkerTypeCharioteer) action states, from the action routine 0x0048E9E0
   and the legion orders that set them. */
typedef enum PharaohSoldierAction {
    SoldierActionRetreating = 3,          /* low morale: back to the rest spot; held on a ship */
    SoldierActionAtRest = 8,
    SoldierActionReturningToRest = 9,     /* to its rest spot at the standard; then 8 */
    SoldierActionDismissed = 10,          /* back to its fort, removed on arrival */
    SoldierActionMarching = 11,           /* to its spot at the order tile; then 12 (20 in charge layout) */
    SoldierActionDeployed = 12,
    SoldierActionGoingToAcademy = 13,     /* a recruit; then 23 */
    SoldierActionMoppingUp = 14,          /* chases its target walker */
    SoldierActionLeavingForKingdom = 15,  /* to the kingdom exit for a request; then 17 */
    SoldierActionReturningFromKingdom = 16,
    SoldierActionAwayInKingdom = 17,      /* drawn as a ghost */
    SoldierActionOnShip = 18,             /* aboard its legion's transport ship, not drawn */
    SoldierActionCharging = 19,           /* double speed after 5 tiles; then 20, legion layout 15 */
    SoldierActionChargeEngaging = 20,
    SoldierActionAttacking = 21,          /* attacks the legion's target formation */
    SoldierActionJoiningLegion = 22,      /* a recruit without an academy */
    SoldierActionJoiningFromAcademy = 23
} PharaohSoldierAction;

/* Player transport ship (WalkerTypeTransport) action states, from the
   switch of its action routine 0x004A4FD0. Action 4 sinks the ship. */
typedef enum PharaohTransportShipAction {
    TransportShipActionWaitingAtBuilding = 8, /* no dock: waits at its shipwright */
    TransportShipActionMoving = 9,            /* sails to its destination; docked there, evades */
    TransportShipActionEvading = 10,          /* waits, then flees from approaching enemies */
    TransportShipActionSailingToDock = 11,    /* assigned dock, queued there on arrival */
    TransportShipActionSailingToLegion = 12,  /* boards the legion on arrival */
    TransportShipActionSailingToLanding = 13, /* lands the legion on arrival */
    TransportShipActionLanding = 14,
    TransportShipActionDocked = 15,
    TransportShipActionLeaving = 17,          /* sent away by a kingdom request */
    TransportShipActionLeft = 18,             /* at the map exit, drawn as a ghost */
    TransportShipActionRelanding = 19,        /* back from a kingdom request */
    TransportShipActionHoldingPosition = 20  /* sails to the chosen tile, faces the nearest enemy */
} PharaohTransportShipAction;

/* Player warship (WalkerTypeWarship) action states, from the switch of its
   action routine 0x004A7030. Action 4 sinks the ship. */
typedef enum PharaohWarshipAction {
    WarshipActionWaitingAtWharf = 8,     /* no dock: waits at its shipwright */
    WarshipActionMovingToAttack = 9,     /* rams the ships along its route */
    WarshipActionHunting = 10,           /* seeks enemy ships anywhere on the map */
    WarshipActionSailing = 11,
    WarshipActionEvading = 12,
    WarshipActionReturningToDock = 13,
    WarshipActionDocked = 15,
    WarshipActionLeaving = 17,           /* sent away by a kingdom request */
    WarshipActionLeft = 18,              /* at the map exit, drawn as a ghost */
    WarshipActionReturning = 19,         /* back from a kingdom request */
    WarshipActionHoldingPosition = 20,   /* sails to the chosen tile, fires and faces the enemy;
                                            enemy rams deal it less damage */
    WarshipActionPatrolling = 23,        /* guards its patrol point within 10 tiles */
    WarshipActionAttackingShip = 24      /* chases the selected enemy ship */
} PharaohWarshipAction;

/* Enemy and Egyptian transport ships (WalkerTypeEnemyTransport,
   WalkerTypeEgyptianTransport), routines 0x004ADF60 and 0x004AFC40. */
typedef enum PharaohInvaderTransportAction {
    InvaderTransportActionWaiting = 8,
    InvaderTransportActionMoving = 9,
    InvaderTransportActionEvading = 10,
    InvaderTransportActionIdle = 12,     /* the native calls the no-op 0x0051F780 */
    InvaderTransportActionLanding = 13,
    InvaderTransportActionLeaving = 17
} PharaohInvaderTransportAction;

/* Enemy and Egyptian warships (WalkerTypeEnemyWarship,
   WalkerTypeEgyptianWarship), routines 0x004AEE10 and 0x004AF970. */
typedef enum PharaohInvaderWarshipAction {
    InvaderWarshipActionWaiting = 8,
    InvaderWarshipActionRamming = 9,
    InvaderWarshipActionAttacking = 10,
    InvaderWarshipActionMoving = 11,
    InvaderWarshipActionEvading = 12,
    InvaderWarshipActionPatrolling = 17,
    InvaderWarshipActionLeaving = 18
} PharaohInvaderWarshipAction;

/* Ferry boat (WalkerTypeFerryBoat) action states, routine 0x004A3B70. */
typedef enum PharaohFerryAction {
    FerryActionIdle = 8,
    FerryActionToFarDock = 9,
    FerryActionToHomeDock = 10,
    FerryActionLoading = 11,
    FerryActionUnloadingHome = 12,
    FerryActionLoadingFar = 13,
    FerryActionUnloadingFar = 14
} PharaohFerryAction;

/* Fishing boat (WalkerTypeFishingBoat) action states, routine 0x004937A0. */
typedef enum PharaohFishingBoatAction {
    FishingBoatActionWaiting = 8,
    FishingBoatActionSailing = 9,        /* to its fishing point */
    FishingBoatActionFishing = 10,
    FishingBoatActionToWharf = 11,
    FishingBoatActionUnloading = 12,
    FishingBoatActionReturning = 13
} PharaohFishingBoatAction;

#endif
