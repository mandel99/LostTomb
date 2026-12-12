#ifndef PHARAOH_WALKER_WALKER_TYPE_IDS_H
#define PHARAOH_WALKER_WALKER_TYPE_IDS_H

/* The game's walker (figure) type ids: the byte PharaohWalkerQueryRecord.type
   (walker record +0x0A) that indexes the figure model rows.
   Names follow Pharaoh_Text.eng group 64 (one figure name per type id) and
   the rows of Figure_model.txt; where the native code disagrees, the code
   wins: the fort construction gives the infantry fort walker 12 and the
   charioteer fort walker 13. Enemy ids 43-53 are named by the native code
   that uses them: the invasion formation groups (0x004AD4C0, parallel to
   the Egyptian 54-56), the ranged attack switch and the chariot draw test;
   an id without a role keeps its number. */
typedef enum PharaohWalkerTypeId {
    WalkerTypeNone = 0,
    WalkerTypeImmigrant = 1,
    WalkerTypeEmigrant = 2,
    WalkerTypeHomeless = 3,
    WalkerTypeDeliveryMan = 4,              /* model "Cart pusher" */
    WalkerTypeCitizen = 5,
    WalkerTypeExplosion = 6,
    WalkerTypeTaxCollector = 7,
    WalkerTypeArchitect = 8,                /* model "Engineer" */
    WalkerTypeWarehouseman = 9,
    WalkerTypeFireMarshal = 10,
    WalkerTypeArcher = 11,
    WalkerTypeInfantry = 12,                /* the fort infantry (type 45) spawns it; text 64 "Charioteer" */
    WalkerTypeCharioteer = 13,              /* the fort charioteers (type 40) spawn it; text 64 "Infantry" */
    WalkerTypeStandardBearer = 14,
    WalkerTypeJuggler = 15,
    WalkerTypeMusician = 16,
    WalkerTypeDancer = 17,
    WalkerTypeSenetPlayer = 18,
    WalkerTypeTradeCaravan = 19,            /* leads the caravan; text 64 "Caravan of merchants from" */
    WalkerTypeTradeShip = 20,
    WalkerTypeCaravanDonkey = 21,           /* follows the caravan leader */
    WalkerTypeProtester = 22,
    WalkerTypeCriminal = 23,
    WalkerTypeTombRobber = 24,
    WalkerTypeFishingBoat = 25,
    WalkerTypeBazaarTrader = 26,
    WalkerTypePriest = 27,
    WalkerTypeSchoolchild = 28,
    WalkerTypeTeacher = 29,
    WalkerTypeLibrarian = 30,
    WalkerTypeDentist = 31,
    WalkerTypePhysician = 32,
    WalkerTypeHerbalist = 33,
    WalkerTypeEmbalmer = 34,
    WalkerTypeWorker = 35,
    WalkerTypeMapFlag = 36,
    WalkerTypeFlotsam = 37,
    WalkerTypeDocker = 38,
    WalkerTypeBazaarBuyer = 39,
    WalkerTypeScribe = 40,
    WalkerTypeIndigenousNative = 41,        /* text 64 "Indigenous native (not used?)" */
    WalkerTypeSentry = 42,
    WalkerTypeEnemyArcher = 43,             /* invasion group 1, ranged */
    WalkerTypeEnemyInfantry = 44,           /* invasion group 0 */
    WalkerTypeEnemyChariot = 45,            /* invasion group 2, drawn as a chariot */
    WalkerTypeEnemyArcher46 = 46,           /* ranged */
    WalkerTypeEnemy47 = 47,
    WalkerTypeEnemy48 = 48,
    WalkerTypeEnemy49 = 49,
    WalkerTypeEnemyChariot50 = 50,          /* drawn as a chariot */
    WalkerTypeEnemyArcher51 = 51,           /* ranged */
    WalkerTypeEnemyArcher52 = 52,           /* ranged */
    WalkerTypeEnemy53 = 53,
    WalkerTypeEgyptianInfantry = 54,        /* model "Egyptian Infantry" */
    WalkerTypeEgyptianArcher = 55,          /* model "Egyptian Archers" */
    WalkerTypeEgyptianChariot = 56,         /* model "Egyptian Chariots" */
    WalkerTypeKingdomSoldier = 57,          /* drawn as a chariot */
    WalkerTypeNativeTrader = 58,            /* model "Native Trader"; text 64 "unused 2731" */
    WalkerTypeArrow = 59,
    WalkerTypeJavelin = 60,
    WalkerTypeBolt = 61,
    WalkerTypeBallista = 62,
    WalkerTypeCreature = 63,
    WalkerTypeMissionary = 64,
    WalkerTypeSeagulls = 65,
    WalkerTypeDeliveryBoy = 66,
    WalkerTypeShipwreck = 67,
    WalkerTypeBirds = 68,
    WalkerTypeOstrich = 69,
    WalkerTypeAntelope = 70,
    WalkerTypeSpear = 71,
    WalkerTypeChariotRacer = 72,
    WalkerTypeHunter = 73,
    WalkerTypeHunterSpear = 74,
    WalkerTypeLumberjack = 75,
    WalkerTypeFerryBoat = 76,
    WalkerTypeTransport = 77,
    WalkerTypeWarship = 78,
    WalkerTypeCarpenter = 79,
    WalkerTypeBricklayer = 80,
    WalkerTypeStoneMason = 81,
    WalkerTypeCrocodile = 82,
    WalkerTypeHyena = 83,
    WalkerTypeHippo = 84,
    WalkerTypeLaborer = 85,
    WalkerTypeSled = 86,
    WalkerTypeWaterCarrier = 87,
    WalkerTypeConstable = 88,               /* model "Policeman" */
    WalkerTypeMagistrate = 89,
    WalkerTypeReedGatherer = 90,
    WalkerTypeFestivalPriest = 91,
    WalkerTypeEnemyTransport = 92,
    WalkerTypeEnemyWarship = 93,
    WalkerTypeFuneralWalker = 94,
    WalkerTypeFish = 95,
    WalkerTypeSledPuller = 96,
    WalkerTypeShowman = 97,
    WalkerTypePlaguedCitizen = 98,
    WalkerTypeBedouinInfantry = 99,
    WalkerTypeEgyptianWarship = 100,
    WalkerTypeEgyptianTransport = 101,
    WalkerTypeAsp = 102,
    WalkerTypeLion = 103,
    WalkerTypeScorpion = 104,
    WalkerTypeZookeeper = 105,
    WalkerTypeFrog = 106,
    WalkerTypeLocust = 107,
    WalkerTypeTombArtisan = 108,
    WalkerTypeMummy = 109
} PharaohWalkerTypeId;

#endif
