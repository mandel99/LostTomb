#pragma once

#include <stdint.h>

/* One walker of the native array 0x00BCD5F8. Members that share bytes are used
   by different walker types. */
typedef struct WalkerRecord {
    /* a soldier blocked from its formation spot tries the next alternative point */
    uint8_t alternativeLocationIndex;
    uint8_t animationFrame;
    uint8_t kingdomService; /* ship on kingdom service (0x0040A600) */
    uint8_t skipNextMove; /* the sailing boat moves every other tick */
    int32_t imageId;
    int16_t nextWalkerIdOnSameTile;
    uint8_t type;
    uint8_t resourceId;
    uint8_t useCrossCountry;
    uint8_t isFriendly;
    uint8_t state;
    uint8_t owner;
    uint8_t actionStateBeforeWait;
    uint8_t direction;
    uint8_t previousDirection;
    uint8_t attackDirection;
    int16_t x;
    int16_t y;
    union { uint8_t reserved[4];
        struct { int16_t previousX,previousY; }; };
    uint8_t missileDamage;
    uint8_t damage;
    uint8_t reserved2[2];
    int32_t gridOffset;
    int16_t destinationX;
    int16_t destinationY;
    int32_t destinationGridOffset;
    int16_t sourceX;
    int16_t sourceY;
    union { struct { int16_t shipLandingX, shipLandingY; };
        /* a soldier's spot in its formation at rest (0x0048E9E0) */
        struct { int16_t formationPositionX, formationPositionY; }; };
    uint8_t reserved3[2];
    int16_t waitTicks;
    uint8_t actionState;
    int8_t progressOnTile;
    int16_t slotLinkId;
    int16_t routeProgress;
    int16_t routeLength;
    union { uint8_t reserved4,crossCountryTerrainTimer; };
    uint8_t isOnRoad;
    int16_t maxRoamLength;
    int16_t roamLength;
    uint8_t roamChoseDestination;
    uint8_t roamRandomCounter;
    uint8_t roamTurnDirection;
    uint8_t roamTicksUntilTurn;
    union { int16_t monumentFromBuilding, crossCountryX; };
    union { int16_t monumentFromPosition, crossCountryY; };
    union {
        struct {
            int16_t monumentToBuilding;
            int16_t monumentToPosition;
            int16_t monumentTravelProgress;
            int16_t monumentTravelLength;
            uint8_t reserved5[0x5a - 0x56];
        };
        struct {
            int16_t targetX, targetY, deltaX, deltaY, error;
            uint8_t axis, speedMultiplier;
        } crossCountrySetup;
    };
    union { int16_t buildingId, ownerWalkerId; };
    int16_t targetBuildingId;
    union { int16_t destinationBuildingId,entertainmentBuildingId,hunterPreyId,criminalTargetId,laborerSiteId; };
    union { int16_t herdTargetId, formationIndex; };
    union {
        uint8_t reserved6[0x65 - 0x62];
        struct { uint8_t displacedReserved[2], displacedPeople; };
        struct { uint8_t indexInFormation, formationAtRest; };
        struct { uint8_t animalRestUnits; /* an idle animal waits 5 ticks per unit */
            uint8_t animalReserved[2]; };
    };
    uint8_t isGhost;
    union { uint8_t serviceBytes[2];
        uint8_t serviceMetric; /* highest risk or need a service walker saw */
        uint8_t waitReason;    /* why a cart pusher stands still */
        uint8_t hasSail; };
    int16_t leadingWalkerId;
    union { uint8_t reserved7[2];
        /* a soldier's attack frame counter and its missile reload ticks */
        struct { union { uint8_t combatDelay, attackImageOffset; };
            union { uint8_t laborerCycle,attackTimer; }; }; };
    int8_t cartOffsetX;
    int8_t cartOffsetY;
    union { uint8_t reserved8[2];
        struct { uint8_t tradeCityId, tradeLoadsHeld; }; };
    int16_t nameId;
    uint8_t terrainUsage;
    uint8_t reserved9;
    union { uint16_t carriedAmount;
        int16_t tradeImportLoads; /* a trader buys no more above 7 */
        int16_t shipImportBalance; /* signed WORD of the import unloading 00445980 */ };
    union { uint8_t reserved10[0x7b - 0x76];
        struct { uint8_t isBoat, heightAdjustedTicks, currentHeight,
            targetHeight; union { uint8_t carrierStockIndex, searchIndex; }; };
    };
    uint8_t dockWaitTicks;
    union { uint8_t phraseBytes[3];
        struct { uint8_t phraseCounter, phraseId, phraseCityCounter; }; };
    uint8_t traderRecordId;
    uint8_t waitTicksNextTarget;
    uint8_t reserved11;
    int16_t targetWalkerId;
    int16_t targetedByWalkerId;
    int16_t createdSequence;
    int16_t targetWalkerCreatedSequence;
    union { uint8_t reserved12, tileChainOrdinal; };
    uint8_t attackerCount;
    int16_t firstAttackerId;
    int16_t secondAttackerId;
    int16_t opponentId;
    union { uint8_t reserved13[0x98 - 0x92];
        struct { uint8_t shipFormationId, reserved14[5]; };
        struct { uint8_t buyerReserved, buyerSourceCount; };
        struct { uint8_t fishingRestTicks; };
        uint8_t shipRerouteTicks;
        uint8_t alertTicks; };
    int32_t nameGroup;
    int32_t carriedGoods[4];
    int32_t buyerSources[4]; /* sources visited by a bazaar buyer */
    int32_t buyerAmounts[4];
    uint8_t reserved15[0x11c - 0xcc];
    union { int32_t formationId, ferryPathId, childGroupId; };
    union { int16_t monumentWalkMode, pyramidWalkMode; };
    uint8_t reserved16[2];
    int32_t unusedCombatCell;
    int32_t hitPoints;
    int32_t maximumHitPoints;
    uint8_t hasLegionAboard;
    uint8_t phraseGroup;
    int16_t requestEventId;
    union { uint8_t reserved17[0x13c - 0x134];
        /* tiles a soldier crossed since its legion was ordered to march */
        struct { int32_t marchTilesMoved;
            union { uint8_t paceTicks[4]; int32_t hunterBuildingId; }; }; };
    /* a marching soldier's last tile (0x004B6A40 seeds it) */
    union { int32_t movementSpeed, marchLastX; };
    union { uint8_t paceBytes[0x0c];
        struct { union { int32_t fastRunTileLimit, marchLastY; };
            int32_t framesPerImage;
            int32_t frameTick; }; };
    int16_t savedSourceX;
    int16_t savedSourceY;
    int32_t combatAttack; /* the type's attack, set by the combat init 00446650 */
    union { uint8_t movementPhase; /* ship pace: moving, stopping, waiting */
        uint8_t retryCount; };
    uint8_t reserved18[0x158 - 0x155];
    int32_t combatAttackBonus; /* the attack raised by 20 percent */
    union { int32_t shipOrder, dustIsSlow; };
    union { uint8_t reserved19[0x1c];
        uint8_t speedPhase;
        struct { uint8_t reserved20[4]; int32_t festivalWaitTicks; };
        struct { uint8_t shipReserved[4]; int32_t ramCooldownTicks; };
        /* Invasion ships: soldiers carried, invasion number, enemy kind, attack target. */
        struct { uint8_t reserved21[0x0c]; int32_t invasionSoldiers, invasionSequence,
            invasionNation, invasionFormationParam; }; };
    int32_t invasionEventId;  /* scenario event id of an invasion ship */
    int32_t cartImageId;
} WalkerRecord;
