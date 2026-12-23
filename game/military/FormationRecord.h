#pragma once

#include <stdint.h>
#include <string.h>

enum { LegionWalkerCount = 16 };

/* One formation of the native array 0x00BCB9C8: a legion of the player, an
   enemy company or a herd of animals. */
typedef struct FormationRecord {
    uint8_t state;
    uint8_t owner;
    uint8_t legionId;              /* standard image and name */
    uint8_t isAtFort;              /* every living member stands at its fort */
    int16_t walkerType;
    int16_t buildingId;            /* the fort */
    int16_t memberIds[LegionWalkerCount];
    uint8_t memberCount;
    uint8_t maximumWalkers;
    int16_t layout;
    int16_t morale;
    int16_t x, y;
    int16_t orderX, orderY;        /* the standard's ordered tile */
    int16_t homeX, homeY;
    int16_t destinationX, destinationY;
    int16_t destinationBuildingId;
    int16_t standardWalkerId;
    uint8_t isLegion;
    uint8_t reserved;
    int16_t attackType;            /* building group the enemies go for */
    int16_t recruitType;
    int16_t hasMilitaryTraining;   /* raises the morale cap (0x004B7B50) */
    int16_t damageTotal;
    int16_t hitPointsTotal;        /* both summed by 0x004B7C80 */
    union {
        int16_t waitTicks;
        uint16_t alertTicks;       /* a herd flees a new construction */
    };
    int16_t recentFight;
    int16_t durationAdvance;
    union { int16_t durationRegroup, herdMoveTicks; };
    int16_t durationHalt;
    int16_t enemyLegionIndex;
    int16_t allMembersInPlace;     /* every member reached its spot */
    int16_t missileFired;
    int16_t missileAttackTimeout;
    int16_t missileAttackFormationId;
    int16_t previousLayout;
    int16_t cursedBySeth;
    uint8_t monthsLowMorale;
    uint8_t empireService;
    uint8_t ticksWithoutTarget;
    uint8_t herdKind;
    uint8_t enemyType;
    uint8_t direction;             /* facing set by the melee step */
    int16_t previousX, previousY;
    /* Countdown of the direction update 0x004B8130. Nothing sets it; the soldier
       image 0x0048E9E0 still reads it as a standing facing below 8. */
    uint8_t directionDelay;
    uint8_t orientation;
    uint8_t monthsFromHome;
    uint8_t monthsVeryLowMorale;
    uint8_t herdAction;
    uint8_t herdSpawnTicks;
    uint8_t herdMoveDirection;
    uint8_t layoutToggled;         /* chooses the turned line layouts */
    int16_t invasionEventId;
    int16_t strength;
    int16_t resumeLayout;          /* charioteers: the layout before the column */
    int16_t moveOrderActive;       /* set by the move order 0x004B6A40 */
    int16_t moveOrderTicks;        /* clears the order after 2000 ticks */
    int16_t requestEventId;        /* kingdom request it serves, -1 without one */
    int32_t shipWalkerId;          /* transport ship carrying the legion */
    int16_t invasionSequence;
    uint8_t reserved2[2];
    int32_t targetFormationId;
} FormationRecord;

/* Member slot `index` of a roster walk. Native loops run to the BYTE
   memberCount without the 16-slot clamp, so higher indexes read on past
   memberIds at its WORD stride. */
static inline int16_t FormationMemberAt(const FormationRecord *formation,
    int32_t index)
{
    int16_t walker;
    memcpy(&walker, (const uint8_t *)formation->memberIds +
        (size_t)index * sizeof(walker), sizeof(walker));
    return walker;
}
