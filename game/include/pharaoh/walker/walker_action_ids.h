#ifndef PHARAOH_WALKER_WALKER_ACTION_IDS_H
#define PHARAOH_WALKER_WALKER_ACTION_IDS_H

#include "pharaoh/walker/walker_motion_ids.h"

/* Per-type walker action states of the trade walkers. The shared states
   and the ship and soldier families are in walker_motion_ids.h. */

/* Trade caravan leader (WalkerTypeTradeCaravan) action states, routine
   0x00491420. Its donkeys follow it and only read its state. */
typedef enum PharaohTradeCaravanAction {
    TradeCaravanActionWaiting = 8,  /* hidden; after 20 ticks picks a storage yard or leaves */
    TradeCaravanActionToYard = 9,
    TradeCaravanActionTrading = 10,
    TradeCaravanActionLeaving = 11
} PharaohTradeCaravanAction;

/* Trade ship (WalkerTypeTradeShip) action states, routine 0x00491A90. */
typedef enum PharaohTradeShipAction {
    TradeShipActionWaiting = 8,          /* after 20 ticks claims a dock or a waiting point */
    TradeShipActionToDock = 9,
    TradeShipActionDocked = 10,
    TradeShipActionToWaitingPoint = 11,
    TradeShipActionAtWaitingPoint = 12,  /* retries a dock every 40 ticks */
    TradeShipActionLeaving = 13
} PharaohTradeShipAction;

/* Native trader (WalkerTypeNativeTrader) action states, routine 0x0049A150. */
typedef enum PharaohNativeTraderAction {
    NativeTraderActionToYard = 8,
    NativeTraderActionReturning = 9,
    NativeTraderActionSearching = 10,
    NativeTraderActionTrading = 11
} PharaohNativeTraderAction;

/* Docker (WalkerTypeDocker) action states, routine 0x00494F70. */
typedef enum PharaohDockerAction {
    DockerActionIdle = 8,
    DockerActionWaitingToUnload = 9,
    DockerActionWaitingToLoad = 10,
    DockerActionToImportYard = 11,
    DockerActionToExportYard = 12,
    DockerActionToShip = 13,
    DockerActionReturning = 14,
    DockerActionUnloadingAtYard = 15,
    DockerActionLoadingAtYard = 16
} PharaohDockerAction;

#endif
