#pragma once
#include <stdbool.h>
#include <stdint.h>
typedef struct ShipPanelRules {
    int32_t ferryNoLanding, ferryNoRoad, ferryNoWorkers;
    int32_t fishingOut, fishingActive, fishingBack, fishingCatch;
    int32_t fishingResting, fishingPolluted, fishingNoGround;
    int32_t shipwrightNoDemand, shipwrightNeedsWood, shipwrightBuilding;
    int32_t shipwrightRepairNeedsWood, shipwrightRepairing;
    int32_t orderKindMask, orderForCity, orderRepair, orderTypeMask;
    int32_t fishingBoatType, woodPerBoat, progressMax;
    int32_t dockStaffFew, dockStaffMost;
    int32_t orderNone, orderKindForCity, orderKindRepair;
    int32_t fishingWaitingForBoat, fishingHalted;
    int32_t fishingActionOut, fishingActionFishing, fishingActionBack;
    int32_t fishingActionReturning, fishingActionDocked;
} ShipPanelRules;
typedef struct ShipPanelState {
    int32_t linkedBuildingId, linkedWorkers;
    bool linkedBuildingHasRoad;
    int32_t fishingAction, sweepCountdown;
    bool fishMothballed;
    int32_t boatOrder, boatOrderType, neededBoatType;
    bool boatNeeded;
    int32_t timberStored, shipyardProgress;
    int32_t dockShipId, workerPercentage;
} ShipPanelState;
int32_t ShipFerryStatus(const ShipPanelState *,const ShipPanelRules *);
int32_t ShipFishingStatus(const ShipPanelState *,const ShipPanelRules *);
int32_t ShipwrightStatus(const ShipPanelState *,const ShipPanelRules *);
int32_t DockStaffStep(const ShipPanelState *,const ShipPanelRules *);
int32_t ShipDockStatus(const ShipPanelState *,const ShipPanelRules *);

enum ShipPanelCommandKind {
    ShipPanelStart, ShipPanelTitle, ShipPanelIcon,
    ShipPanelLine, ShipPanelAmount, ShipPanelText,
    ShipPanelNoRoad, ShipPanelWorkers,
    ShipPanelOrderImage, ShipPanelOrders,
    ShipPanelCompany
};
typedef struct ShipPanelCommand {
    enum ShipPanelCommandKind kind;
    int32_t group, text, value, x, y;
} ShipPanelCommand;
typedef struct ShipPanelShip {
    int32_t id, type, hitPoints, maxHitPoints, movementPhase;
    int32_t formationId;
    uint8_t troopsOnBoard, docked;
} ShipPanelShip;
typedef struct ShipPanelDrawContext {
    ShipPanelState state;
    const ShipPanelRules *rules;
    const ShipPanelShip *ship;
    int32_t help, group, descriptionText, titleText, resourceIcon;
    int32_t hullLabel, crewLabel, hullY, crewY;
    int32_t orderCount, returnOrder, thirdOrder;
    int32_t orderImageBase, dockedReturnImage, embarkedImage;
    int32_t (*hullText)(void *, const ShipPanelShip *, int32_t);
    int32_t (*crewText)(void *, const ShipPanelShip *);
    void (*emit)(void *, const ShipPanelCommand *);
    void *userData;
} ShipPanelDrawContext;
void ShipPanelDrawShipwright(ShipPanelDrawContext *);
void ShipPanelDrawDock(ShipPanelDrawContext *);
void ShipPanelDrawFishingWharf(ShipPanelDrawContext *);
void ShipPanelDrawTransportWharf(ShipPanelDrawContext *);
void ShipPanelDrawWarshipWharf(ShipPanelDrawContext *);
void ShipPanelDrawFerry(ShipPanelDrawContext *);
void ShipPanelDrawBoat(ShipPanelDrawContext *);
void ShipPanelDrawShip(ShipPanelDrawContext *);
