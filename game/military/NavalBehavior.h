#pragma once

#include <stddef.h>
#include <stdint.h>

#include "core/CrtRandom.h"
#include "military/EnemyShipQueries.h"
#include "walker/RecordQueries.h"
#include "walker/WalkerRecord.h"

/* Native formation record (0x00BCB9C8, stride 0x90) as an invasion landing
   fills it. */
typedef struct NavalFormation {
    uint8_t reserved[0x44];
    int16_t invasionParam;             /* 0x44 */
    uint8_t reserved2[0x6a - 0x46];
    uint8_t invasionNation;            /* 0x6A */
    uint8_t reserved3[0x71 - 0x6b];
    uint8_t orientation;                /* 0x71 */
    uint8_t reserved4[0x78 - 0x72];
    int16_t invasionEventId;          /* 0x78 */
    uint8_t reserved5[0x88 - 0x7a];
    int16_t invasionSequence;          /* 0x88 */
    uint8_t reserved6[0x90 - 0x8a];
} NavalFormation;
_Static_assert(sizeof(NavalFormation) == 0x90 &&
    offsetof(NavalFormation, invasionNation) == 0x6a &&
    offsetof(NavalFormation, invasionSequence) == 0x88,
    "naval formation view must keep the native offsets");

typedef struct NavalContext {
    WalkerRecord *walkers;                    /* 0x00BCD5F8 */
    NavalFormation *formations;              /* 0x00BCB9C8 */
    const WalkerTypeProperties *properties;  /* 0x007090CC, stride 0x38 */
    const int32_t *currentWalkerId;               /* 0x00D056F8 */
    const uint32_t *currentPlayer;                 /* 0x00EAAC28 */
    int32_t *enemyShipTicks;                      /* 0x00EA5EA4, player stride 0x49D8 */
    const int32_t *gameMonth;                      /* 0x0078D7C0 */
    const int32_t *randomValue;                    /* 0x00D3B374 */
    CrtRandom *crtRandom;                   /* 0x00604950 */
    int16_t *invasionSequence;                     /* 0x00775900 */
    const int16_t *riverEntry;                     /* 0x00784C8C, x then y */
    const int16_t *riverExit;                      /* 0x00784C90, x then y */
    const uint32_t *terrain;                        /* 0x00AF598C */
    const int32_t *gridOrigin;                     /* 0x00BCA2D8 */
    const int32_t *viewOrientation;                /* 0x00BCA2E0 */
    int32_t *imageDirection;                       /* 0x00E94E00 */
    const uint8_t *ramDivisors;                    /* 0x005DC24C, [target][ship] */
    int32_t *targetDistanceX;                     /* 0x00D3B4FC */
    int32_t *targetDistanceY;                     /* 0x00D3B4F8 */
    const int32_t *sinkingImage;                   /* 0x00F56E14 */
    const int32_t *enemyTransportMovingImage;    /* 0x00F563D4 */
    const int32_t *enemyTransportCorpseImage;    /* 0x00F563DC */
    const int32_t *enemyTransportIdleImage;      /* 0x00F563E4 */
    const int32_t *enemyWarshipMovingImage;      /* 0x00F563EC */
    const int32_t *enemyWarshipCorpseImage;      /* 0x00F563F4 */
    const int32_t *enemyWarshipIdleImage;        /* 0x00F563FC */
    const int32_t *egyptianWarshipMovingImage;   /* 0x00F56FC4 */
    const int32_t *egyptianWarshipCorpseImage;   /* 0x00F56FCC */
    const int32_t *egyptianWarshipIdleImage;     /* 0x00F56FD4 */
    const int32_t *egyptianTransportMovingImage; /* 0x00F56FE4 */
    const int32_t *egyptianTransportCorpseImage; /* 0x00F56FEC */
    const int32_t *egyptianTransportIdleImage;   /* 0x00F56FF4 */
    void (*moveTicks)(void *, int32_t walkerId, int32_t speed);           /* 0x004A5DA0 */
    void (*removeRoute)(void *, int32_t walkerId);                        /* 0x004B3250 */
    void (*nearestFreeLand)(void *, int32_t *x, int32_t *y);              /* 0x004AD880 */
    void (*collapseCell)(void *, int32_t x, int32_t y, int32_t grid);      /* 0x00469140 */
    void (*invasionWarning)(void *, int32_t eventId, int32_t grid);       /* 0x004463C0 */
    int32_t (*adjustByPercentage)(void *, int32_t value, int32_t percent); /* 0x004CDE40 */
    int32_t (*percentOf)(void *, int32_t value, int32_t total);           /* 0x004CDE60 */
    int32_t (*allocateFormation)(void *, int32_t type, int32_t layout,
        int32_t legion, int32_t x, int32_t y);                              /* 0x004B6FF0 */
    int32_t (*createWalker)(void *, int32_t zero, int32_t type, int32_t x,
        int32_t y, int32_t direction);                                      /* 0x004B4800 */
    void (*nameWalker)(void *, int32_t walkerId);                         /* 0x004B5AF0 */
    void (*moveShip)(void *, int32_t walkerId, int32_t cautious);         /* 0x004A5680 */
    int32_t (*warshipFindRamTarget)(void *, int32_t walkerId);          /* 0x004A5A80 */
    int32_t (*enemyFindRamTarget)(void *, int32_t walkerId);            /* 0x004A5C10 */
    void (*playRamSound)(void *, int32_t divisor);                        /* 0x004A5880 */
    void (*spawnDust)(void *, int32_t x, int32_t y, int32_t a, int32_t b); /* 0x0048C0E0 */
    uint8_t (*shipIsDocked)(void *, int32_t walkerId);                   /* 0x004A4300 */
    int32_t (*findEnemy)(void *, int32_t walkerId, int32_t range);        /* 0x004BCAE0 */
    void (*createProjectile)(void *, int32_t walkerId, int32_t x, int32_t y,
        int32_t targetX, int32_t targetY, int32_t kind);                  /* 0x004B45C0 */
    int32_t (*findClosestShip)(void *, int32_t walkerId, int32_t size,
        int32_t any);                                                       /* 0x004A5560 */
    uint8_t (*generalDirection)(void *, int32_t x, int32_t y,
        int32_t toX, int32_t toY);                                        /* 0x0051CBA0 */
    void (*pickEscape)(void *, int32_t *x, int32_t *y, int32_t dx0, int32_t dy0,
        int32_t dx1, int32_t dy1, int32_t dx2, int32_t dy2, int32_t walkerId); /* 0x004A4850 */
    uint8_t (*landingWaterTile)(void *, int32_t *x, int32_t *y);          /* 0x004AEAB0 */
    void (*rerouteTick)(void *);                                           /* 0x004AECE0 */
    void (*sink)(void *, int32_t walkerId);                                /* 0x004AD340 */
    void (*transportWait)(void *, int32_t walkerId, int32_t *moving);     /* 0x004AD350 */
    void (*transportMove)(void *, int32_t walkerId, int32_t *moving);     /* 0x004AD450 */
    void (*warshipWait)(void *, int32_t walkerId, int32_t *moving);       /* 0x004AE1F0 */
    void (*warshipMove)(void *, int32_t walkerId, int32_t *moving);       /* 0x004AE270 */
    void (*warshipAttack)(void *, int32_t walkerId, int32_t *moving);     /* 0x004AE650 */
    void (*warshipLeave)(void *, int32_t walkerId, int32_t *moving);      /* 0x004AEC80 */
    void (*warshipShoot)(void *, int32_t walkerId);                       /* 0x004AED10 */
    void *userData;
} NavalContext;

void EnemyTransportUnload(const NavalContext *, int32_t walkerId, int32_t x, int32_t y);
void EnemyTransportGoToLanding(const NavalContext *, int32_t walkerId, int32_t *moving);
void EnemyTransportGoAway(const NavalContext *, int32_t walkerId);
void EnemyTransportEvade(const NavalContext *, int32_t walkerId, int32_t *moving);
void EnemyTransportAction(const NavalContext *);
void EgyptianTransportAction(const NavalContext *);
void EnemyWarshipRam(const NavalContext *, int32_t walkerId, int32_t *moving);
void EnemyWarshipEvade(const NavalContext *, int32_t walkerId, int32_t *moving);
void EnemyWarshipPatrol(const NavalContext *, int32_t walkerId, int32_t *moving);
void EnemyWarshipAction(const NavalContext *);
void EgyptianWarshipAction(const NavalContext *);
void WarshipMoveToAttack(const NavalContext *, int32_t walkerId, int32_t *moving);
void WarshipSailToDestination(const NavalContext *, int32_t walkerId, int32_t *moving);
void WarshipEvade(const NavalContext *, int32_t walkerId, int32_t *moving);
void WarshipAttackShip(const NavalContext *, int32_t walkerId, int32_t *moving);
