#pragma once

#include "walker/WalkerMotionIds.h"

/* Per-type walker action states (trade, enemy, sentry and later families). The shared states
   and the ship and soldier families are in WalkerMotionIds.h. */

/* Trade caravan leader (WalkerTypeTradeCaravan) action states, routine
   0x00491420. Its donkeys follow it and only read its state. */
typedef enum TradeCaravanAction {
    TradeCaravanActionWaiting = 8,  /* hidden; after 20 ticks picks a storage yard or leaves */
    TradeCaravanActionToYard = 9,
    TradeCaravanActionTrading = 10,
    TradeCaravanActionLeaving = 11
} TradeCaravanAction;

/* Trade ship (WalkerTypeTradeShip) action states, routine 0x00491A90. */
typedef enum TradeShipAction {
    TradeShipActionWaiting = 8,          /* after 20 ticks claims a dock or a waiting point */
    TradeShipActionToDock = 9,
    TradeShipActionDocked = 10,
    TradeShipActionToWaitingPoint = 11,
    TradeShipActionAtWaitingPoint = 12,  /* retries a dock every 40 ticks */
    TradeShipActionLeaving = 13
} TradeShipAction;

/* Native trader (WalkerTypeNativeTrader) action states, routine 0x0049A150. */
typedef enum NativeTraderAction {
    NativeTraderActionToYard = 8,
    NativeTraderActionReturning = 9,
    NativeTraderActionSearching = 10,
    NativeTraderActionTrading = 11
} NativeTraderAction;

/* Docker (WalkerTypeDocker) action states, routine 0x00494F70. */
typedef enum DockerAction {
    DockerActionIdle = 8,
    DockerActionWaitingToUnload = 9,
    DockerActionWaitingToLoad = 10,
    DockerActionToImportYard = 11,
    DockerActionToExportYard = 12,
    DockerActionToShip = 13,
    DockerActionReturning = 14,
    DockerActionUnloadingAtYard = 15,
    DockerActionLoadingAtYard = 16
} DockerAction;

/* Enemy soldier action states (WalkerTypeEnemyArcher through
   WalkerTypeEnemy53 and the other formation invaders), from the shared
   soldier tick 0x004991A0; other values fall back to 9. */
typedef enum EnemyAction {
    EnemyActionRetreating = 3,   /* walks to its source tile, removed on arrival */
    EnemyActionRegrouping = 9,   /* at the formation; every 50 ticks attacks (12) or marches (11);
                                    archers fire their volleys here */
    EnemyActionStanding = 10,
    EnemyActionMarching = 11,    /* to its formation destination; then 9 */
    EnemyActionAttacking = 12,   /* chases the nearest soldier while the formation fights */
    EnemyActionIdle = 13,
    EnemyActionHolding = 14
} EnemyAction;

/* Wall sentry (WalkerTypeSentry) action states, routine 0x00497450. */
typedef enum WallSentryAction {
    WallSentryActionPatrolling = 8,  /* every 40 ticks picks a wall tile to walk to */
    WallSentryActionWalking = 9,     /* then returns (11) */
    WallSentryActionShooting = 10,   /* throws javelins, then 8 */
    WallSentryActionReturning = 11,  /* to its source tile, then 8 */
    WallSentryActionClimbing = 12    /* from its tower onto the walls */
} WallSentryAction;

/* Indigenous native (WalkerTypeIndigenousNative) action states, routine
   0x00497010. */
typedef enum IndigenousNativeAction {
    IndigenousNativeActionGoingToPost = 8,   /* to a free tile at its post building; then 9 */
    IndigenousNativeActionReturning = 9,     /* to its source tile, removed on arrival */
    IndigenousNativeActionAtRest = 10,
    IndigenousNativeActionGoingToAlert = 11  /* while the natives are restless, to the alert point */
} IndigenousNativeAction;

/* Carpenter (WalkerTypeCarpenter) action states, routine 0x004A7600. The
   monument work and ramp helpers take 11 as the state when done. */
typedef enum CarpenterAction {
    CarpenterActionRoaming = 8,          /* looks for a monument job */
    CarpenterActionGoingToSite = 9,
    CarpenterActionWorking = 10,
    CarpenterActionHeadingHome = 11,
    CarpenterActionOnRamp = 12,
    CarpenterActionReturningToRoute = 13
} CarpenterAction;

/* Bricklayer (WalkerTypeBricklayer) action states, routine 0x004A7EA0. The
   monument work, ramp and piece helpers take 9 as the state when done. */
typedef enum BricklayerAction {
    BricklayerActionRoaming = 8,         /* looks for a monument job */
    BricklayerActionGoingHome = 9,       /* removed on arrival */
    BricklayerActionGoingToSite = 10,
    BricklayerActionWaiting = 11,        /* until its pyramid slot is ready */
    BricklayerActionWorking = 12,
    BricklayerActionOnRamp = 13,
    BricklayerActionSelectingPiece = 14,
    BricklayerActionTravelling = 15      /* to the selected piece */
} BricklayerAction;

/* Stonemason (WalkerTypeStoneMason) action states, routine 0x004A8800. The
   monument work, ramp and piece helpers take 12 as the state when done. */
typedef enum StonemasonAction {
    StonemasonActionRoaming = 8,         /* looks for a monument job */
    StonemasonActionGoingToSite = 9,
    StonemasonActionWaiting = 10,
    StonemasonActionWorking = 11,
    StonemasonActionGoingHome = 12,
    StonemasonActionOnRamp = 13,
    StonemasonActionSelectingPiece = 14,
    StonemasonActionTravelling = 15,
    StonemasonActionArrivingAtPiece = 16
} StonemasonAction;

/* Laborer (WalkerTypeLaborer) action states, routine 0x004A98B0. The
   monument work helpers take 8 as the state when done. */
typedef enum LaborerAction {
    LaborerActionIdle = 8,                 /* leaves its work camp */
    LaborerActionLeavingCamp = 9,          /* cross country, then looks for work */
    LaborerActionGoingToFarm = 10,
    LaborerActionBackToIdle = 11,          /* becomes 8 */
    LaborerActionRoaming = 12,
    LaborerActionReturningHome = 13,       /* removed on arrival */
    LaborerActionBackToIdleAlt = 14,       /* becomes 8 */
    LaborerActionGoingToStorage = 15,
    LaborerActionAtStorage = 16,
    LaborerActionHaulingToPyramid = 17,
    LaborerActionWaitingForMason = 18,
    LaborerActionOnPyramidRamp = 19,
    LaborerActionTravellingOnPyramid = 20,
    LaborerActionCrossingToLevel = 21,
    LaborerActionWaitingOnLevel = 22,
    LaborerActionHaulingToSunTemple = 23,
    LaborerActionReturningToSunTemple = 24,
    LaborerActionWorkingSunTemple = 25,
    LaborerActionHaulingToMausoleum = 26,
    LaborerActionReturningToMausoleum = 27,
    LaborerActionWorkingMausoleum = 28,
    LaborerActionResting = 29,
    LaborerActionWaitingForTeam = 30,
    LaborerActionHaulingToLibrary = 31,
    LaborerActionReturningToLibrary = 32,
    LaborerActionWorkingLibrary = 33,
    LaborerActionHaulingToCaesareum = 34,
    LaborerActionHaulingToLighthouse = 35,
    LaborerActionHaulingToTomb = 36
} LaborerAction;

/* Tomb artisan (WalkerTypeTombArtisan) action states, routine 0x004B0760.
   The tomb work helper takes 13 as the state when done. */
typedef enum TombArtisanAction {
    TombArtisanActionRoaming = 8,        /* looks for a tomb job */
    TombArtisanActionGoingToTomb = 9,
    TombArtisanActionWorking = 12,
    TombArtisanActionReturning = 13      /* removed on arrival */
} TombArtisanAction;

/* Sled (WalkerTypeSled, 0x004AB980) and sled puller (WalkerTypeSledPuller,
   0x004AF2C0): both follow their leader in 8. */
typedef enum SledAction {
    SledActionFollowing = 8
} SledAction;

/* Animal action states shared by the bird (0x0049B750), herd (ostrich
   0x0049BD40, antelope 0x0049C750) and predator routines (crocodile
   0x0049D0F0 through asp 0x004A1130): each pair runs one handler. */
typedef enum AnimalAction {
    AnimalActionIdle = 8,         /* picks its next destination */
    AnimalActionMoving = 9,
    AnimalActionMovingAlt = 10,
    AnimalActionKilled = 12,      /* death animation; the corpse state 4 follows */
    AnimalActionAlert = 14,
    AnimalActionAlertAlt = 15,
    AnimalActionFleeing = 16,
    AnimalActionFleeingAlt = 17,
    AnimalActionResting = 18,     /* grazing for birds and herds */
    AnimalActionHidden = 24
} AnimalAction;

/* Herd animal second grazing state. */
typedef enum HerdAnimalAction {
    HerdAnimalActionGrazingAlt = 19
} HerdAnimalAction;

/* Predator-only action states (crocodile, hyena, hippo, scorpion, lion,
   asp). */
typedef enum PredatorAction {
    PredatorActionHuntMoving = 13,
    PredatorActionMovingAlt2 = 19,
    PredatorActionHunting = 20,
    PredatorActionFollowing = 21,
    PredatorActionWandering = 23,
    PredatorActionChasing = 25,
    PredatorActionYawning = 26
} PredatorAction;

/* Service roamer action states of the shared roaming update 0x00493610
   (priests, bazaar traders, nobles and the other road roamers); other
   values restart roaming. */
typedef enum ServiceRoamerAction {
    ServiceRoamerActionRoaming = 1,      /* until its roam length, then 2 */
    ServiceRoamerActionReturning = 2,    /* to the road next to home, removed on arrival */
    ServiceRoamerActionStarting = 8      /* the priest's first tick, then 1 */
} ServiceRoamerAction;

/* Tax collector (0x0048C2B0) and architect (0x0048C6A0) action states. */
typedef enum CrossCountryRoamerAction {
    CrossCountryRoamerActionAtHome = 8,    /* hidden until its wait ends */
    CrossCountryRoamerActionCrossing = 9,  /* cross country to its road tile, or home */
    CrossCountryRoamerActionRoaming = 10,
    CrossCountryRoamerActionReturning = 11 /* to the road next to home, then 9 */
} CrossCountryRoamerAction;

/* Entertainer action states (jugglers, musicians, dancers, senet players,
   zookeepers), routine 0x00490E00. Its 6 waits for the ferry queue and 7
   only stops the animation. */
typedef enum EntertainerAction {
    EntertainerActionWaitingForFerry = 6,  /* hidden; home again once out of the ferry queue */
    EntertainerActionStanding = 7,         /* only stops the animation */
    EntertainerActionAtHome = 8,
    EntertainerActionCrossing = 9,         /* cross country towards the venue */
    EntertainerActionGoingToVenue = 10,    /* updates the show days on arrival */
    EntertainerActionRoaming = 12,
    EntertainerActionReturning = 13
} EntertainerAction;

/* Fire marshal (WalkerTypeFireMarshal) action states, routine 0x0048DED0. */
typedef enum FiremanAction {
    FiremanActionAtHome = 8,
    FiremanActionLeaving = 9,
    FiremanActionRoaming = 10,
    FiremanActionReturning = 11,
    FiremanActionGoingToFire = 12,
    FiremanActionDousing = 13
} FiremanAction;

/* Cart pusher (WalkerTypeDeliveryMan) action states, routine 0x0048B620.
   The destination is chosen by building type: granaries, storage yards,
   recruiters, and any other building as a workshop. */
typedef enum CartPusherAction {
    CartPusherActionWaiting = 8,          /* at the producer until a destination is found */
    CartPusherActionToStorageYard = 9,
    CartPusherActionToGranary = 10,
    CartPusherActionToWorkshop = 11,
    CartPusherActionAtStorageYard = 12,   /* unloads into the yard */
    CartPusherActionAtGranary = 13,
    CartPusherActionAtWorkshop = 14,
    CartPusherActionReturning = 15,       /* back to the producer, then removed */
    CartPusherActionToRecruiter = 16,
    CartPusherActionAtRecruiter = 17
} CartPusherAction;

/* Hunter action states, routine 0x004A2430. */
typedef enum HunterAction {
    HunterActionSearching = 8,            /* for the nearest prey */
    HunterActionChasing = 9,
    HunterActionPacking = 10,             /* the shot carcass */
    HunterActionToCarcass = 11,
    HunterActionReturning = 12,           /* home with the meat */
    HunterActionGoingHome = 13,
    HunterActionResting = 14,
    HunterActionShooting = 15
} HunterAction;

/* Wood cutter action states, routine 0x004A3070. */
typedef enum LumberjackAction {
    LumberjackActionHidden = 6,
    LumberjackActionResting = 7,
    LumberjackActionLookingForTree = 8,
    LumberjackActionGoingToTree = 9,
    LumberjackActionCutting = 10,
    LumberjackActionReturningHome = 11
} LumberjackAction;

/* Reed gatherer action states, routine 0x004AC9F0; the same values as the
   wood cutter. */
typedef enum ReedGathererAction {
    ReedGathererActionHidden = 6,
    ReedGathererActionResting = 7,
    ReedGathererActionLookingForReeds = 8,
    ReedGathererActionGoingToReeds = 9,
    ReedGathererActionGathering = 10,
    ReedGathererActionReturningHome = 11
} ReedGathererAction;

/* Bazaar buyer action states, routine 0x00496140. */
typedef enum MarketBuyerAction {
    MarketBuyerActionToSource = 8,        /* to the granary or storage yard */
    MarketBuyerActionReturnHome = 9
} MarketBuyerAction;

/* Warehouseman action states, routine 0x0048CE30. */
typedef enum WarehousemanAction {
    WarehousemanActionIdle = 8,
    WarehousemanActionDeliver = 9,
    WarehousemanActionUnloading = 10,
    WarehousemanActionLeave = 11,
    WarehousemanActionToGetterSource = 12,
    WarehousemanActionTakeFood = 13,
    WarehousemanActionReturnFood = 14,
    WarehousemanActionToYardSource = 15,
    WarehousemanActionLoadAtYard = 16,
    WarehousemanActionReturnGoods = 17,
    WarehousemanActionToGranarySource = 18,
    WarehousemanActionLoadAtGranary = 19,
    WarehousemanActionToYardForGranary = 20,
    WarehousemanActionLoadAtYardForGranary = 21
} WarehousemanAction;

/* Thief (WalkerTypeCriminal) action states, routine 0x00492770. */
typedef enum CriminalAction {
    CriminalActionLurking = 8,
    CriminalActionGoingToTarget = 9,
    CriminalActionUnseenTheft = 10        /* makes off with the loot */
} CriminalAction;

/* Tomb robber action states, routine 0x004930B0. */
typedef enum TombRobberAction {
    TombRobberActionLurking = 8,
    TombRobberActionGoingToTarget = 9
} TombRobberAction;

/* Immigrant, emigrant and homeless action states, routines 0x00489CA0,
   0x0048A260 and 0x0048A720. */
typedef enum MigrantAction {
    MigrantActionStart = 8,
    MigrantActionWalking = 9,
    MigrantActionEntering = 10,
    MigrantActionLeaving = 11
} MigrantAction;

/* Constable and magistrate action states, routines 0x004ABE40 and
   0x004AC450. */
typedef enum LawWalkerAction {
    LawWalkerActionCreated = 8,
    LawWalkerActionEnterExit = 9,
    LawWalkerActionRoaming = 10,
    LawWalkerActionReturning = 11,
    LawWalkerActionChasing = 14           /* the closest enemy within 30 tiles */
} LawWalkerAction;

/* Festival priest (celebrant) action states, routine 0x004ACEB0. */
typedef enum FestivalPriestAction {
    FestivalPriestActionCreated = 8,
    FestivalPriestActionGoingToSquare = 9,
    FestivalPriestActionMoving = 10,
    FestivalPriestActionDancing = 11
} FestivalPriestAction;

/* Locust swarm action states, routine 0x004B03B0. */
typedef enum LocustAction {
    LocustActionApproach = 8,
    LocustActionTravel = 9,
    LocustActionEat = 10,
    LocustActionLeave = 11
} LocustAction;

/* Mummy action states, routine 0x004B0EC0. */
typedef enum MummyAction {
    MummyActionRoaming = 9
} MummyAction;
