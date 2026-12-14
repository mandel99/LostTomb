#pragma once

#include <stdint.h>
#include <stddef.h>

#include "military/FormationRecord.h"

typedef struct WalkerRecord WalkerRecord;
typedef struct BuildingRecord BuildingRecord;

enum { NativeLegionCount = 49 };


typedef struct FormationLayoutSpot {
    int32_t x;
    int32_t y;
} FormationLayoutSpot;

typedef struct LegionOrderFormation {
    int16_t kind;
    int16_t walkers[LegionWalkerCount];
    int16_t order;
    int16_t morale;
    int16_t hasMilitaryTraining;
    int16_t previousOrder;
    uint8_t orderMode;
    uint8_t subtype;
    uint8_t disabled;
    uint8_t alternateOrder;
    int16_t resumeOrder;
    int16_t moveOrderActive;
    int16_t availability;
    uint32_t task;
} LegionOrderFormation;

typedef struct LegionOrderWalker {
    uint8_t state;
    uint8_t animationFrame;
    int16_t x;
    int16_t y;
    uint8_t actionState;
    uint32_t route;
    int32_t targetX;
    int32_t targetY;
} LegionOrderWalker;

typedef struct LegionOrderState {
    LegionOrderFormation *formations;
    LegionOrderWalker *walkers;
    uint32_t selectedFormationId;
    uint32_t buttonParameter;
    uint32_t currentWalkerId;
    uint32_t activeFormationId;
    uint32_t secondaryButtonParameter;
    uint8_t commandLocked;
    uint8_t sidebarUpdateCode;
    uint8_t redrawRequested;
} LegionOrderState;

/* Borrowed fields for the one shared00406720 algorithm. Both the normalized
 * public model and the actual144/388-byte pools bind these concrete fields;
 * no formation/walker state is copied and no endpoint callbacks are used. */
typedef struct LegionOrderFormationFields {
    const volatile int16_t *kind,*walkers,*hasMilitaryTraining;
    volatile int16_t *order,*morale,*previousOrder,*resumeOrder;
    const volatile int16_t *moveOrderActive,*availability;
    const volatile uint8_t *orderMode,*subtype,*disabled,*alternateOrder;
    volatile uint32_t *task;
} LegionOrderFormationFields;

typedef struct LegionOrderWalkerFields {
    uint8_t *base;
    size_t stride,state,animationFrame,x,y,actionState,route,targetX,targetY;
} LegionOrderWalkerFields;

typedef struct LegionOrderBorrowedState {
    uint32_t formationId;
    LegionOrderFormationFields formation;
    LegionOrderWalkerFields walkers;
    const volatile uint32_t *buttonParameter,*currentWalkerId;
    volatile uint32_t *activeFormationId;
    const volatile uint8_t *commandLocked;
    volatile uint8_t *sidebarUpdateCode,*redrawRequested;
} LegionOrderBorrowedState;

void LegionOrderButtonBorrowed(const LegionOrderBorrowedState *state);

/* Concrete field references for the one407110 algorithm. chosenOrder and
 * alternateOrder belong to the selected formation; previousButton borrows
 * the formation identified by the actual entry BCB9C0 DWORD. It is required
 * only when secondaryButtonParameter is1. No formation/walker pool copies. */
typedef struct LegionToggleBorrowedState {
    uint32_t previousFormationId;
    const volatile uint8_t *commandLocked;
    volatile uint8_t *alternateOrder;
    const volatile int16_t *chosenOrder;
    volatile uint32_t *buttonParameter,*selectedFormationId;
    const volatile uint32_t *secondaryButtonParameter;
    const LegionOrderBorrowedState *previousButton;
} LegionToggleBorrowedState;

void LegionOrderToggleBorrowed(const LegionToggleBorrowedState *state);

/* Shared real Native layout provider004B7B50; logical model API retained. */
void FormationChangeMoraleNative(FormationRecord *formations,
    int32_t formationId,int16_t delta);

/* Complete C translations of Pharaoh.exe 0x004B7B50 and 0x00406720. */
void FormationChangeMorale(LegionOrderState *state,
    int32_t formationId, int16_t delta);
void LegionOrderButton(LegionOrderState *state);
void LegionOrderToggle(LegionOrderState *state);
void LegionsSetMaxWalkers(FormationRecord *legions);
/* 0x004B7C00 / 0x004B7C40: formations is the native pool 0x00BCB9C8 from record 0. */
void ActiveNonherdFormationsWithKindChangeMorale(
    FormationRecord *formations, int16_t delta);
void ActiveNonherdFormationsWithoutKindChangeMorale(
    FormationRecord *formations, int16_t delta);
/* 0x004B79F0 */
void FormationUpdateMonthlyMoraleDeployed(FormationRecord *formations);
void FormationLegionUpdate(
    FormationRecord legions[6],
    WalkerRecord *walkers, int16_t *slotWalkers,
    int32_t enemies, int32_t rioters, int32_t attackingNatives,
    int32_t enemyFormations);
/* Native cells read by 0x004B76B0, 0x004BA690 and 0x004BA7E0. */
typedef struct LegionNativeContext {
    const BuildingRecord *buildings;     /* 0x007999D8 */
    FormationRecord *formations;          /* 0x00BCB9C8 */
    WalkerRecord *walkers;              /* 0x00BCD5F8 */
    const int32_t *routingDistance;                /* 0x00EED760 */
    const uint32_t *terrain;                        /* 0x00AF598C */
    const int16_t *walkerGrid;                     /* 0x00B350DC */
    const int32_t *mapWidth;                       /* 0x00BCA2D0 */
    const int32_t *mapHeight;                      /* 0x00BCA2D4 */
    const int32_t *gridOrigin;                     /* 0x00BCA2D8 */
    const FormationLayoutSpot *layouts;      /* 0x005CD6F8, [layout][16] */
    int32_t *moveOffsets;                          /* 0x00BCA360, 16 grid offsets */
    int32_t *resultX;                              /* 0x00BCB9A8 */
    int32_t *resultY;                              /* 0x00BCB9A4 */
    int32_t *targetDistanceX;                     /* 0x00D3B4FC */
    int32_t *targetDistanceY;                     /* 0x00D3B4F8 */
    const uint32_t *currentPlayer;                 /* 0x00EAAC28 */
    const int32_t *playerMeetingX;                /* 0x00EA5E10, player stride 0x49D8 */
    const int32_t *playerMeetingY;                /* 0x00EA5E14 */
    void (*calculateFigures)(void *);                                  /* 0x004B7C80 */
    void (*buildRouting)(void *, int32_t x, int32_t y, int32_t a,
        int32_t b);                                                     /* 0x0051B040 */
    void (*routeLand)(void *, int32_t x, int32_t y, int32_t a, int32_t b,
        int32_t flags, int32_t maxTiles);                              /* 0x0051A420 */
    void *userData;
} LegionNativeContext;

/* 0x004B76B0 */
void FormationUpdateRecruitType(const LegionNativeContext *context,
    int32_t buildingId);
/* 0x004BA690 */
void FormationSetEnemyDestination(const LegionNativeContext *context,
    int32_t formationId);
/* 0x004BA7E0 */
int32_t FormationEnemyMoveTo(const LegionNativeContext *context,
    int32_t formationId, int32_t x, int32_t y);
