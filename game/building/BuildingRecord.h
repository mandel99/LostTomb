#pragma once

#include <stdint.h>

enum { BuildingRecordSize = 0x108 };
enum { BuildingRecordCount = 4000 };
/* houseDiseaseState: 1 marks a plague house, 2 a house hit by frogs. */
enum HouseDiseaseState { HouseDiseaseNone = 0, HouseDiseasePlague = 1, HouseDiseaseFrogs = 2 };
/* problemOverlayFlags: bit i draws status icon i (0x00435E70), except
   ProblemNoLaborAccess, which reuses the ProblemNoWorkers icon. */
enum ProblemOverlayFlag {
    ProblemCollapseRisk = 0x1, ProblemFireRisk = 0x2, ProblemPlagueRisk = 0x4,
    ProblemEmptyHouse = 0x8, ProblemPlagueNearby = 0x10, ProblemPlague = 0x20,
    ProblemCrimeRisk = 0x40, ProblemHouseNeeds = 0x80, ProblemServiceIdle = 0x100,
    ProblemNoWorkers = 0x200, ProblemFewWorkers = 0x400,
    ProblemResourceRestricted = 0x800, /* 0x00459240 returned non-zero */
    ProblemNoLaborAccess = 0x1000, ProblemFrogs = 0x2000,
    ProblemFlagCount = 14, ProblemNoLaborAccessBit = 12, ProblemNoWorkersBit = 9
};

/* One building of the native array 0x007999D8. Members that share bytes are
   used by different building types. */
typedef struct BuildingRecord {
    uint8_t state;
    uint8_t player;
    uint8_t reservedId;
    uint8_t size;
    uint8_t houseIsMerged;
    uint8_t houseSize;
    int16_t x;
    int16_t y;
    uint8_t reserved[2];
    int32_t gridOffset;
    int16_t buildingType;
    int16_t subtype;
    uint8_t roadNetworkId;
    uint8_t roadNetworkPad;
    int16_t serialNumber;
    int16_t housesCovered;
    int16_t laborShare; /* workers the labor pass assigns; below 1 the overlay flags no labor */
    int16_t housePopulation;
    int16_t housePopulationRoom;
    int16_t distanceFromEntry;
    union {
        uint8_t reserved2[0x26 - 0x22];
        struct { int16_t houseHighestPopulation; uint16_t accessFailureTicks; };
    };
    int16_t roadAccessX;
    int16_t roadAccessY;
    int16_t walkerId;
    int16_t walkerId2;
    int16_t immigrantWalkerId;
    int16_t walkerId4;
    uint8_t walkerSpawnDelay; /* cleared when a guild may spawn a walker */
    uint8_t reserved3;
    uint8_t walkerRoamDirection; /* random first direction: 0, 2, 4 or 6 */
    union { uint8_t farmWaterAccess;
        uint8_t waterAccessState; /* lifts: 2 source found, 1 propagated; wells: 1 */ };
    uint8_t waterDependency;
    uint8_t reserved4;
    int16_t prevPartBuildingId;
    union { int16_t nextStorageBuildingId, nextPartBuildingId; };
    union { /* the raw material or the goods of a storage yard part */
        int16_t storedAmount;
        int16_t loadsStored; /* 0x0040F2C0, 0x0045B700, 0x0045FE20 read +0x3C */
    };
    uint8_t reserved5;
    uint8_t hasWellAccess; /* set by the well coverage pass */
    int16_t numWorkers;
    uint8_t laborCategory;
    uint8_t resourceId;
    union {
        uint8_t reserved6[0x4e - 0x44];
        struct {
            uint8_t hasRoadAccess;
            uint8_t reserved7[0x4e - 0x45];
        };
        /* Signed WORDs reduced by the nearby service walkers and the burning
           ruin timer that a fireman resets to 32. */
        struct {
            uint8_t riskReserved[2];
            int16_t damageRisk, fireRisk, ruinTimer;
            uint8_t isFireProof;
            uint8_t spawnWaitRandom; /* low nibble + 10 is a new criminal's wait */
        };
        /* Temples: a nonzero WORD at +0x4A makes the priest (0x00494030) die. */
        struct { uint8_t templeReserved[6]; int16_t templePriestBlocked; };
    };
    uint8_t taxCollectorService;
    uint8_t reserved8;
    int16_t formationId;
    int16_t houseStockBeforeInventory; /* slot -1 of the house food lookup */
    union {
        int16_t houseFood[8];
        int16_t houseInventory[12]; /* the house stock slots merged and split with it */
        struct { int16_t houseFoodSlots[8]; int16_t houseBeer, housePottery, houseLinen, houseJewelry; };
        int16_t marketStock[13]; /* the first WORD belongs to no resource */
        int16_t guildMaterialStock; /* construction guilds; gates 004612C0 at 400 */
        struct { int16_t foodReserved; int16_t granaryFood[9]; };
        /* Stock WORDs from +0x56: granary food by resource id, bazaar supplies
           by market slot; slot -1 reads the WORD before them. */
        struct { int16_t stockSlotNone; int16_t stockSlots[36]; };
        int32_t abuSimbelStage;
        int32_t sunTempleVariant; /* native DWORD54 */
        int32_t monumentRegistration; /* the monument a placed part belongs to */
        /* 0x00401F70 draws each Abu Simbel part whose byte at +0x61 is set. */
        /* The bazaar's luxury supplies (pottery, jewelry, linen, beer) as one array. */
        /* Completion message flags by monument kind (0x0046F200 sets, 0x004D3DA0 clears). */
        struct { uint8_t monumentReserved[0x60 - 0x54]; uint8_t abuSimbelCompletionShown;
            uint8_t monumentReserved2[0x68 - 0x61]; uint8_t complexCompletionShown;
            uint8_t monumentReserved3[0x74 - 0x69]; uint8_t mausoleumCompletionShown;
            uint8_t monumentReserved4[0x80 - 0x75]; uint8_t pyramidCompletionShown;
            uint8_t monumentReserved5[0x9d - 0x81]; uint8_t royalTombCompletionShown; };
        struct { uint8_t bazaarReserved[0x9e - 0x54]; union { int16_t bazaarSupply[4]; int16_t entertainerWalkerIds[3]; /* from Juggler */ int16_t aqueductLinks[4]; };
            uint8_t bazaarReserved2[0xac - 0xa6];
            uint8_t bazaarFetchSlot; /* market slot the bazaar buyer fetches */ };
        struct { uint8_t abuSimbelReserved[0x61 - 0x54];
            uint8_t abuSimbelBuiltParts[12]; };
        struct {
        uint8_t pyramidSizeVariant;
        uint8_t pyramidWorkPhase;
        union { struct { uint8_t pyramidWorkColumn,pyramidWorkRow; }; uint16_t granaryFreeSpace; };
        union {
            int32_t monumentStage;
            struct {
                uint8_t pyramidTargetLayers;
                uint8_t pyramidRamp1Height, pyramidRamp2Height;
                uint8_t pyramidPrepMask;
            };
        };
        union { int32_t monumentWorkerId;
            int32_t guildActiveTask; /* cleared when a tomb artisan dies */
            struct { int16_t pyramidWorkerXA, pyramidWorkerYA; }; };
        union { uint8_t reserved9[4]; int32_t royalTombProgress;
            int32_t monumentIsRoot; /* 1 on the part that anchors the monument */
            struct { int16_t pyramidWorkerXB, pyramidWorkerYB; }; };
        union {
            struct { union { int16_t pyramidWorkerId;
                int16_t wharfCatches; /* catches waiting to be unloaded */ };
                uint8_t reserved10[2]; };
            uint32_t complexProgressFlags;
                int32_t tombCanTakeWorkers;
        };
        union { int32_t originX, royalTombChamberKind;
            uint32_t pyramidWorkerImage; };
        /* Royal tomb parts: 0x00545C30, 0x0054FBA0, 0x00556480 and 0x00559130
           copy six neighbour offsets to +0x6C and three remaining-work counts
           to +0x84 from the tomb object. 0x00547870 opens the neighbours; the
           work ticks from 0x004233F0 and 0x004223F0 read the remaining work
           of stage s at +0x80 + 4*s. */
        union { struct { int32_t royalTombNeighbourOffsets[6];
                int32_t royalTombRemainingWork[3]; };
        struct {
        union { int32_t originY; uint32_t pyramidTransientImage;
            uint32_t pyramidRampLinkBuildingId; /* 0x004EF550: the part whose ramps this part draws */
            /* House access levels the service overlays and tooltips read. */
            struct { uint8_t houseBoothAccess, houseBandstandAccess, housePhysicianAccess,
                housePavilionAccess; }; };
        union {
            uint8_t reserved11[0x84 - 0x70];
            /* Screen and tile origin a linked pyramid part draws its ramps at. */
            struct { int32_t pyramidRampLinkDrawX, pyramidRampLinkDrawY,
                pyramidRampLinkX, pyramidRampLinkY; };
            struct { uint32_t mausoleumOrientation; uint8_t mausoleumReserved[0x10]; };
            /* House service coverage the overlays 0x00433ED0 and 0x00434400 read. */
            struct { uint8_t houseCourthouseAccess, houseSenetAccess, houseSchoolAccess,
                    houseLibraryAccess, houseReserved, houseDentistAccess, /* housePhysicianAccess is the other health input */
                    houseApothecaryAccess;
                uint8_t houseWaterService; /* water coverage the tooltip grades at 80/16/0 */
                uint8_t houseMortuaryAccess;
                uint8_t houseGodAccess[5]; /* temple access per god */
                uint8_t houseNoSpaceToExpand;
                uint8_t houseFoodVariety; /* food types eaten this month */ int8_t houseEntertainment;
                uint8_t houseEducationLevel; /* 1..3 */ uint8_t houseHealthLevel; int8_t houseGodCount; };
        };
        union { int16_t houseEvolveWord; /* house evolve WORD; the boat id is boatWalkerId */
            struct { uint8_t houseDevolveDelay; uint8_t houseEvolveText; /* set by the evolve text update */ }; };
        union { uint8_t reserved12[0x8c - 0x86]; struct { uint8_t houseZooAccess; uint8_t houseDiseaseState, houseTaxBonus, houseReserved2[3]; }; };
        int32_t houseTaxIncome;
        }; };
        union {
            uint8_t reserved13[8];
            struct { uint32_t royalTombView; uint8_t royalTombCompletedImage,royalReserved[3]; };
        };
        int32_t royalTombStock;
        union { uint8_t reserved14[2]; struct { uint8_t royalTombClosedImage,royalReserved2; }; };
        int16_t bazaarPotterySupply;
        int16_t bazaarJewelrySupply;
        int16_t bazaarLinenSupply;
        int16_t bazaarBeerSupply;
        union { uint8_t assignedWalkerCount; uint8_t activeShowCount; };
        union { uint8_t jugglerShowDays; uint8_t farmLaborDays; uint8_t dockBusyTicks; };
        union { uint8_t musicianShowDays; uint8_t monumentLaborDays; };
        union { uint8_t templeUpgrade;
            uint8_t industryPauseDays; /* counted down by the production update */
            uint8_t bazaarLinenBuyerEnabled; /* lets a bazaar send its linen buyer */
            uint8_t dancerShowDays; /* 32 after a walker of type 0x11 performs */ };
        union { uint8_t orientation;
            uint8_t statueOrientation; /* 0..3, upgrade 004D4180 rotates it */
            struct { uint8_t industryOrientation, industryReserved[2];
                uint8_t industryCurseDays; /* blocks production while nonzero */ };
        };
        int16_t dockWalkerIds[3];
        union { int16_t boatWalkerId; int16_t farmLaborerId; int16_t traderWalkerId;
            int16_t boatOrder; /* shipwright: boat type with the order bits */ };
        int16_t shipwrightBoatId;
        };
        struct {
            uint8_t granaryReserved[2];
            union { int16_t granaryResourceStored[36];
                int16_t resourceStock[36]; /* per resource in a granary or bazaar */ };
            uint8_t granaryReserved2[0xb6 - 0x9e];
            int16_t thirdStorageWalkerId; /* third warehouseman of a yard or granary */
        };
        struct {
            union { int16_t farmProgress;
                int16_t nativeCropsVariant; /* native crops: tile variant bit */
                int16_t industryProgress; /* production progress, capped at 200 or 400 */ };
            uint8_t farmReserved[0xb8 - 0x56];
        };
    };
    uint32_t moneyValue;
    uint8_t houseHungerMonths; /* months without food, up to 3 */
    uint8_t ruinHasPlague;
    union { uint8_t reserved15[0xc1 - 0xbe];
        struct { union { uint8_t houseDesirabilityByte; int8_t houseDesirability; }; uint8_t demolitionMarked, hasWaterNearby; };
    };
    uint8_t storageId;
    union { uint8_t reserved16[2];
        struct { union { int8_t houseSentiment; /* signed BYTE, 50 when allocated */
                uint8_t nativeAnger; /* native huts; a missionary clears it */ }; uint8_t problemFlag; }; };
    int32_t linkedFerryBuildingId;
    int16_t monumentRemainingBlocks;
    uint8_t ferryQueueId;
    uint8_t repairQueueId;
    int16_t secondaryInputStock;
    int16_t secondaryResourceModel;
    union {
        uint8_t reserved17[0x0c];
        struct { uint32_t venueGridOffset; int32_t venueOrientation, venueHasPlaza; };
    };
    int32_t ordersView;
    union { uint8_t reserved18[0xfc - 0xe0];
        struct { int32_t firstResourceRow; int32_t houseCrimeRisk; int32_t houseMalariaRisk,housePlagueDistance,houseDiseaseCountdown,waterDistance,marshDistance; };
    };
    int32_t housePlagueRisk;
    int32_t problemOverlayFlags; /* bits the problems overlay draws as status icons */
    int16_t destinationWalkerCount;
    int16_t destinationPayloadTotal;
} BuildingRecord;
