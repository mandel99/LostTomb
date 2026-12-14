#pragma once
#include <stddef.h>
#include <stdint.h>
#include "walker/WalkerTypeIds.h"

enum {
    ShipGridStride = 228,
    ShipRerouteTicks = 100,
    RamSoundFirst = 11,  /* sound effects 11..15 by ram divisor 1..5 */
    RamDivisorMaximum = 5
};

/* Native walker record (0x00BCD5F8, stride 0x184) as the ship and invasion
   code reads it. */
typedef struct NavalWalker {
    uint8_t alternativeLocationIndex; /* 0x00 */
    uint8_t animationFrame;            /* 0x01 */
    uint8_t reserved002[2];
    int32_t imageId;                   /* 0x04 */
    int16_t nextWalkerOnTile;        /* 0x08 */
    uint8_t type;                       /* 0x0A */
    uint8_t reserved00b[2];
    uint8_t invaderFlag00d;           /* 0x0D, cleared on landed invaders */
    uint8_t state;                      /* 0x0E */
    uint8_t reserved00f;
    uint8_t actionBeforeAttack;       /* 0x10 */
    int8_t direction;                   /* 0x11 */
    int8_t previousDirection;          /* 0x12 */
    uint8_t reserved013;
    int16_t x, y;                       /* 0x14 */
    int16_t previousX, previousY;     /* 0x18 */
    uint8_t reserved01c[4];
    int32_t gridOffset;                /* 0x20 */
    int16_t destinationX, destinationY; /* 0x24 */
    uint8_t reserved028[8];
    int16_t landingX, landingY;       /* 0x30 */
    uint8_t reserved034[2];
    int16_t waitTicks;                 /* 0x36 */
    uint8_t actionState;               /* 0x38 */
    uint8_t reserved039[0x4a - 0x39];
    int16_t crossCountryX, crossCountryY; /* 0x4A */
    uint8_t reserved04e[0x5e - 0x4e];
    int16_t dockBuildingId;           /* 0x5E */
    int16_t formationId;               /* 0x60 */
    uint8_t reserved062[3];
    uint8_t isGhost;                   /* 0x65 */
    uint8_t reserved066[4];
    uint8_t missileFired;              /* 0x6A */
    uint8_t missileTicks;              /* 0x6B */
    uint8_t reserved06c[0x76 - 0x6c];
    uint8_t isBoat;                    /* 0x76 */
    uint8_t reserved077[0x80 - 0x77];
    uint8_t leaveMonth;                /* 0x80 */
    uint8_t reserved081;
    int16_t targetId;                  /* 0x82 */
    uint8_t reserved084[0x92 - 0x84];
    union { uint8_t rerouteTicks, shipFormationId; }; /* 0x92 */
    uint8_t reserved093[0x128 - 0x93];
    int32_t hitPoints;                 /* 0x128 */
    int32_t maxHitPoints;             /* 0x12C */
    uint8_t troopsOnBoard;            /* 0x130 */
    uint8_t reserved131[3];
    int32_t straightRunTiles;         /* 0x134 */
    uint8_t reserved138[0x14c - 0x138];
    int16_t patrolX, patrolY;         /* 0x14C */
    int32_t ramDamageLongRun;        /* 0x150 */
    uint8_t moveMode;                  /* 0x154 */
    uint8_t reserved155[3];
    int32_t ramDamageShortRun;       /* 0x158 */
    int32_t secondaryAction;           /* 0x15C */
    uint8_t reserved160[4];
    int32_t ramCooldown;               /* 0x164 */
    uint8_t reserved168[4];
    int32_t invasionSoldiers;          /* 0x16C */
    uint8_t reserved170[4];
    int32_t invasionNation;            /* 0x174 */
    int32_t invasionFormationParam;   /* 0x178 */
    int32_t invasionEventId;          /* 0x17C */
    uint8_t reserved180[4];
} NavalWalker;
_Static_assert(sizeof(NavalWalker) == 0x184 &&
    offsetof(NavalWalker, actionState) == 0x38 &&
    offsetof(NavalWalker, formationId) == 0x60 &&
    offsetof(NavalWalker, missileFired) == 0x6a &&
    offsetof(NavalWalker, targetId) == 0x82 &&
    offsetof(NavalWalker, rerouteTicks) == 0x92 &&
    offsetof(NavalWalker, hitPoints) == 0x128 &&
    offsetof(NavalWalker, patrolX) == 0x14c &&
    offsetof(NavalWalker, secondaryAction) == 0x15c &&
    offsetof(NavalWalker, ramCooldown) == 0x164 &&
    offsetof(NavalWalker, invasionNation) == 0x174,
    "naval walker view must keep the native offsets");

typedef struct EnemyShipContext {
    NavalWalker *walkers;          /* 0x00BCD5F8 */
    const int16_t *walkerGrid;           /* 0x00B350DC, first walker per tile */
    const int32_t *gridOrigin;           /* 0x00BCA2D8 */
    const int32_t *currentWalkerId;     /* 0x00D056F8 */
    const int32_t *landingX;             /* 0x00784DC4, three landing points */
    const int32_t *landingY;             /* 0x00784DD0 */
    int32_t (*warshipFindTargetAt)(void *, int32_t gridOffset,
        int32_t walkerId);                                          /* 0x004A5A20 */
    int32_t (*waterFarthestOnLine)(void *, int32_t x, int32_t y,
        int32_t toX, int32_t toY, int32_t *outX, int32_t *outY); /* 0x0040C180 */
    void (*waterFindFreeTile)(void *, int32_t *x, int32_t *y);    /* 0x004467A0 */
    void (*playSound)(void *, int32_t sound);                       /* 0x0053B090 */
    void (*removeRoute)(void *, int32_t walkerId);                 /* 0x004B3250 */
    void *userData;
} EnemyShipContext;

/* 0x004A4850: the farthest water point of three probe lines from the ship. */
void EnemyShipPickEscapePoint(const EnemyShipContext *c,
    int32_t *x, int32_t *y, int32_t dx0, int32_t dy0, int32_t dx1, int32_t dy1,
    int32_t dx2, int32_t dy2, int32_t walkerId);
/* 0x004A5880 */
void EnemyShipPlayRamSound(const EnemyShipContext *c, int32_t divisor);
/* 0x004A59C0 */
int32_t EnemyShipFindShipAt(const EnemyShipContext *c,
    int32_t gridOffset, int32_t excluded);
/* 0x004A5C10 */
int32_t EnemyShipFindRamTarget(const EnemyShipContext *c, int32_t walkerId);
/* 0x004A5560 */
int32_t ShipFindClosest(const EnemyShipContext *c,
    int32_t walkerId, int32_t size, int32_t any);
/* 0x004AECE0: the current ship drops its route every 100 ticks. */
void EnemyShipRerouteTick(const EnemyShipContext *c);
/* 0x004AEAB0 */
uint8_t EnemyShipLandingWaterTile(const EnemyShipContext *c,
    int32_t *x, int32_t *y);
