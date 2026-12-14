#pragma once

/* The game's walker (figure) type ids: the byte WalkerRecord.type
   (walker record +0x0A) that indexes the figure model rows.
   Names follow Pharaoh_Text.eng group 64 (one figure name per type id) and
   the rows of Figure_model.txt; where the native code disagrees, the code
   wins: the fort construction gives the infantry fort walker 12 and the
   charioteer fort walker 13. Enemy ids 43-53 are named by the native code
   that uses them: the invasion formation groups (0x004AD4C0, parallel to
   the Egyptian 54-56), the ranged attack switch and the chariot draw test;
   an id without a role keeps its number. */
typedef enum WalkerTypeId {
    WalkerNone = 0,
    Immigrant = 1,
    Emigrant = 2,
    Homeless = 3,
    DeliveryMan = 4,              /* model "Cart pusher" */
    Citizen = 5,
    Explosion = 6,
    TaxCollectorWalker = 7,
    Architect = 8,                /* model "Engineer" */
    Warehouseman = 9,
    Fireman = 10,
    Archer = 11,
    Infantry = 12,                /* the fort infantry (type 45) spawns it; text 64 "Charioteer" */
    Charioteer = 13,              /* the fort charioteers (type 40) spawn it; text 64 "Infantry" */
    StandardBearer = 14,
    Juggler = 15,
    Musician = 16,
    Dancer = 17,
    SenetPlayer = 18,
    TradeCaravan = 19,            /* leads the caravan; text 64 "Caravan of merchants from" */
    TradeShip = 20,
    CaravanDonkey = 21,           /* follows the caravan leader */
    Protester = 22,
    Criminal = 23,
    TombRobber = 24,
    FishingBoat = 25,
    BazaarTrader = 26,
    Priest = 27,
    Schoolchild = 28,
    Teacher = 29,
    Librarian = 30,
    DentistWalker = 31,
    PhysicianWalker = 32,
    Herbalist = 33,
    Embalmer = 34,
    Worker = 35,
    MapFlag = 36,
    Flotsam = 37,
    Docker = 38,
    BazaarBuyer = 39,
    Scribe = 40,
    IndigenousNative = 41,        /* text 64 "Indigenous native (not used?)" */
    Sentry = 42,
    EnemyArcher = 43,             /* invasion group 1, ranged */
    EnemyInfantry = 44,           /* invasion group 0 */
    EnemyChariot = 45,            /* invasion group 2, drawn as a chariot */
    EnemySkirmisher = 46,           /* ranged */
    EnemyHeavyArcher = 47,
    EnemyHeavyInfantry = 48,
    BarbarianInfantry = 49,
    BarbarianChariot = 50,          /* drawn as a chariot */
    BarbarianArcher = 51,           /* ranged */
    BarbarianHeavyArcher = 52,           /* ranged */
    EnemyEliteInfantry = 53,
    EgyptianInfantry = 54,        /* model "Egyptian Infantry" */
    EgyptianArcher = 55,          /* model "Egyptian Archers" */
    EgyptianChariot = 56,         /* model "Egyptian Chariots" */
    KingdomSoldier = 57,          /* drawn as a chariot */
    NativeTrader = 58,            /* model "Native Trader"; text 64 "unused 2731" */
    Arrow = 59,
    Javelin = 60,
    Bolt = 61,
    Ballista = 62,
    Creature = 63,
    Missionary = 64,
    Seagulls = 65,
    DeliveryBoy = 66,
    Shipwreck = 67,
    Birds = 68,
    Ostrich = 69,
    Antelope = 70,
    Spear = 71,
    ChariotRacer = 72,
    Hunter = 73,
    HunterSpear = 74,
    Lumberjack = 75,
    FerryBoat = 76,
    Transport = 77,
    Warship = 78,
    Carpenter = 79,
    Bricklayer = 80,
    StoneMason = 81,
    Crocodile = 82,
    Hyena = 83,
    Hippo = 84,
    Laborer = 85,
    Sled = 86,
    WaterCarrier = 87,
    Constable = 88,               /* model "Policeman" */
    Magistrate = 89,
    ReedGathererWalker = 90,
    FestivalPriest = 91,
    EnemyTransport = 92,
    EnemyWarship = 93,
    FuneralWalker = 94,
    FishWalker = 95,
    SledPuller = 96,
    Showman = 97,
    PlaguedCitizen = 98,
    BedouinInfantry = 99,
    EgyptianWarship = 100,
    EgyptianTransport = 101,
    Asp = 102,
    Lion = 103,
    Scorpion = 104,
    Zookeeper = 105,
    Frog = 106,
    Locust = 107,
    TombArtisan = 108,
    Mummy = 109
} WalkerTypeId;
