#pragma once

#include <stdint.h>

#include "building/Allocation.h"
#include "building/ConstructionSupport.h"
#include "building/TypeQueries.h"
#include "core/RecordGeometry.h"
#include "map/SurfaceTiles.h"
#include "runtime/CrtRuntimeLeaves.h"

/* Native monument object header built by 0x004E5210: vtable, mode word,
   pending flag, one base part record and three asset-name pointers. */
typedef struct MonumentObjectHeader {
    uint32_t vtable;                       /* +00 */
    int32_t mode;                          /* +04 */
    int32_t pending;                       /* +08 */
    ProjectionRecord basePart;     /* +0C */
    uint32_t assetNames[3];               /* +40 */
} MonumentObjectHeader;

/* Abu Simbel part kinds: the fourth seed word of the parts 0x00401030
   builds. 0x00401800 loads AbuSimbel.sg3 into library 26 (groups
   812..827) and draws each kind from these bitmaps of it. */
enum AbuSimbelPartKind {
    AbuSimbelCliffFirst = 0,    /* 0..6: abu-cliffs, groups 818..825 by view */
    AbuSimbelCliffLast = 6,
    AbuSimbelMidcutBack = 7,    /* midcut_back (815); backing (814) from behind */
    AbuSimbelMidcutFront = 8,   /* midcut_front (816) */
    AbuSimbelStairs = 9,         /* stairs (817) */
    AbuSimbelStatuesFirst = 10, /* 2statue (813); backing (812) from behind */
    AbuSimbelStatuesSecond = 11
};
typedef struct AbuSimbelObject {
    MonumentObjectHeader header;
    ProjectionRecord parts[16];     /* +4C */
} AbuSimbelObject;

typedef struct LibraryObject {
    MonumentObjectHeader header;
    ProjectionRecord parts[25];     /* +4C */
} LibraryObject;

/* Royal tomb object (base vtable 0x005701A0): the monument header, then
   one entry per part in each array. +0x4C is the material request that
   0x00452200 clears, +0x50 the shaft part (the part 0x00547DE0 places on
   clear terrain and the special preview 0x00545FC0 reads) and +0x54 the
   idle state 0x005468D0 stores and 0x00545760 reads. Construction copies
   each part's arrays into its building record. */
typedef struct RoyalTombObjectHead {
    MonumentObjectHeader header;    /* +00 */
    uint8_t materialRequest;              /* +4C */
    int32_t shaftPart;                    /* +50, index of the last (shaft) part */
    uint32_t idle;                         /* +54 */
} RoyalTombObjectHead;
/* Royal tomb part kinds (chamberKind). 0x004F46D5..0x004F474B load each
   size's SG3 into a fixed library: small TombThut (25, groups 791..811),
   medium TombTut (27, 828..850), large TombSeti (28, 851..879) and grand
   TombRam (29, 880..914). The mission byte 0x00E38EA8 selects TombThutFin
   for 0x27..0x29, TombTutFin for 0x28..0x29 and TombSetiFin for 0x29.
   The query images 00545760, 00558C00, 00555EA0 and 0054F490 draw each
   kind from these bitmaps of that file. */
enum RoyalTombChamberKind {
    TombChamberHallway1 = 0,      /* 0..2: hallwaysbmp */
    TombChamberHallway2 = 1,
    TombChamberHallway3 = 2,
    TombChamberRoom1_1 = 3,        /* 3..5: room1a_1b_1c */
    TombChamberRoom1_2 = 4,
    TombChamberRoom1_3 = 5,
    TombChamberRoom2_1 = 6,        /* 6..8: room2a_2b_2c */
    TombChamberRoom2_2 = 7,
    TombChamberRoom2_3 = 8,
    TombChamberRoom3_1 = 9,        /* 9..11: room3a_3b_3c */
    TombChamberRoom3_2 = 10,
    TombChamberRoom3_3 = 11,
    TombChamberRoom4_5_1 = 12,     /* 12..14: room4a_5a_5b */
    TombChamberRoom4_5_2 = 13,
    TombChamberRoom4_5_3 = 14,
    TombChamberThutmose1 = 15,    /* 15..16: thutmose */
    TombChamberThutmose2 = 16,
    TombChamberGround = 17,        /* tombground */
    TombChamberEntrance = 18,      /* Entrance(All) */
    TombChamberTutankamen1 = 19, /* 19..21: tutankamen */
    TombChamberTutankamen2 = 20,
    TombChamberTutankamen3 = 21,
    TombChamberSeti1 = 22,        /* 22..23: seti */
    TombChamberSeti2 = 23,
    TombChamberRamses1 = 24,      /* 24..26: ramses */
    TombChamberRamses2 = 25,
    TombChamberRamses3 = 26,
    TombChamberCliff1 = 27,       /* 27..28: tombcliff */
    TombChamberCliff2 = 28,
    TombChamberHallwayEnd = 29    /* hallwaysbmp2 */
};
/* completedImage: nonzero lets a finished part show its completed phase.
   closedImage: the tombground variant (0..4) the query images draw from
   TombThut group 805 while the part is unstarted. */
#define ROYAL_TOMB_OBJECT(Name, Parts) typedef struct Name { \
    RoyalTombObjectHead head; \
    uint32_t view[Parts]; \
    int32_t chamberKind[Parts]; \
    int32_t neighbourOffsets[Parts][6]; \
    int32_t remainingWork[Parts][3]; \
    uint8_t completedImage[Parts]; \
    uint8_t closedImage[Parts]; \
    ProjectionRecord parts[Parts]; \
} Name
ROYAL_TOMB_OBJECT(SmallRoyalTombObject, 0xa7);  /* Thutmose, TombThut; vtable 0x00570160, BuildingSmallRoyalTomb */
ROYAL_TOMB_OBJECT(MediumRoyalTombObject, 0x9e); /* Tutankamen, TombTut; vtable 0x00570268, BuildingMediumRoyalTomb */
ROYAL_TOMB_OBJECT(LargeRoyalTombObject, 0x1b5); /* Seti, TombSeti; vtable 0x00570228, BuildingLargeRoyalTomb */
ROYAL_TOMB_OBJECT(GrandRoyalTombObject, 0x201); /* Ramses, TombRam; vtable 0x005701E8, BuildingGrandRoyalTomb */
_Static_assert(sizeof(RoyalTombObjectHead) == 0x58 &&
    offsetof(RoyalTombObjectHead, materialRequest) == 0x4c &&
    offsetof(RoyalTombObjectHead, shaftPart) == 0x50 &&
    offsetof(RoyalTombObjectHead, idle) == 0x54 &&
    offsetof(SmallRoyalTombObject, chamberKind) == 0x2f4 &&
    offsetof(SmallRoyalTombObject, neighbourOffsets) == 0x590 &&
    offsetof(SmallRoyalTombObject, remainingWork) == 0x1538 &&
    offsetof(SmallRoyalTombObject, completedImage) == 0x1d0c &&
    offsetof(SmallRoyalTombObject, closedImage) == 0x1db3 &&
    offsetof(SmallRoyalTombObject, parts) == 0x1e5c &&
    sizeof(SmallRoyalTombObject) == 0x4048 &&
    offsetof(MediumRoyalTombObject, chamberKind) == 0x2d0 &&
    offsetof(MediumRoyalTombObject, neighbourOffsets) == 0x548 &&
    offsetof(MediumRoyalTombObject, remainingWork) == 0x1418 &&
    offsetof(MediumRoyalTombObject, completedImage) == 0x1b80 &&
    offsetof(MediumRoyalTombObject, closedImage) == 0x1c1e &&
    offsetof(MediumRoyalTombObject, parts) == 0x1cbc &&
    sizeof(MediumRoyalTombObject) == 0x3cd4 &&
    offsetof(LargeRoyalTombObject, chamberKind) == 0x72c &&
    offsetof(LargeRoyalTombObject, neighbourOffsets) == 0xe00 &&
    offsetof(LargeRoyalTombObject, remainingWork) == 0x36f8 &&
    offsetof(LargeRoyalTombObject, completedImage) == 0x4b74 &&
    offsetof(LargeRoyalTombObject, closedImage) == 0x4d29 &&
    offsetof(LargeRoyalTombObject, parts) == 0x4ee0 &&
    sizeof(LargeRoyalTombObject) == 0xa7a4 &&
    offsetof(GrandRoyalTombObject, chamberKind) == 0x85c &&
    offsetof(GrandRoyalTombObject, neighbourOffsets) == 0x1060 &&
    offsetof(GrandRoyalTombObject, remainingWork) == 0x4078 &&
    offsetof(GrandRoyalTombObject, completedImage) == 0x5884 &&
    offsetof(GrandRoyalTombObject, closedImage) == 0x5a85 &&
    offsetof(GrandRoyalTombObject, parts) == 0x5c88 &&
    sizeof(GrandRoyalTombObject) == 0xc4bc, "native royal tomb object layouts");
/* One part's arrays of a royal tomb object of any size. */
typedef struct RoyalTombArrays {
    RoyalTombObjectHead *head;
    uint32_t *view;
    int32_t *chamberKind;
    int32_t (*neighbourOffsets)[6];
    int32_t (*remainingWork)[3];
    uint8_t *completedImage, *closedImage;
    ProjectionRecord *parts;
    uint32_t partCount;
} RoyalTombArrays;
#define ROYAL_TOMB_ARRAYS(o) ((RoyalTombArrays){&(o)->head, (o)->view, \
    (o)->chamberKind, (o)->neighbourOffsets, (o)->remainingWork, (o)->completedImage, \
    (o)->closedImage, (o)->parts, (uint32_t)(sizeof((o)->view) / sizeof((o)->view[0]))})
/* The lighthouse placement object of vtable 0x0056F6E8: two parts. */
typedef struct LighthouseObject {
    MonumentObjectHeader header;
    ProjectionRecord parts[2];      /* +4C */
} LighthouseObject;
typedef struct CaesareumObject {
    MonumentObjectHeader header;
    ProjectionRecord parts[9];      /* +4C */
    uint32_t partAssetNames[20];         /* +220, "caesareum1".."caesareum20" */
} CaesareumObject;

_Static_assert(sizeof(MonumentObjectHeader) == 0x4c, "monument header");
_Static_assert(sizeof(AbuSimbelObject) == 0x38c, "abu simbel object");
_Static_assert(sizeof(LibraryObject) == 0x560, "library object");
_Static_assert(sizeof(CaesareumObject) == 0x270, "caesareum object");
_Static_assert(offsetof(LighthouseObject, parts) == 0x4c, "lighthouse parts");

/* Host-bound members that belong to other groups: the base constructor
   0x004E5210 and the base view-geometry method 0x004E5490. */
typedef struct MonumentObjectOperations {
    void *userData;
    void (*constructBase)(void *userData, MonumentObjectHeader *object); /* 0x004E5210 */
    void (*updatePartViews)(void *userData, MonumentObjectHeader *object,
        ProjectionRecord *parts, int32_t count);         /* 0x004E5490 */
} MonumentObjectOperations;

/* Virtual members used by the place methods: vtable+0x20 road access and
   vtable+0x18 image update of the receiving monument class. */
typedef struct MonumentVirtuals {
    void *userData;
    void (*roadAccess)(void *userData, void *object, int32_t building,
        int32_t *x, int32_t *y);
    void (*updateImages)(void *userData, void *object, int32_t building);
} MonumentVirtuals;

typedef struct MonumentObjectPlaceContext {
    BuildingTypeRecord *buildings;            /* 0x007999D8, stride 0x108 */
    BuildingAllocationContext *allocation;    /* 0x0046A400 */
    ConstructionSupportContext *support;      /* 0x004F4F80 */
    MapBuildingUndo *undo;                    /* 0x00485100 */
    MapSurfaceContext *surface;               /* 0x004DEA50 */
    const uint32_t *currentPlayer;                  /* 0x00EAAC28 */
    const int32_t *gridStart;                       /* 0x00BCA2D8 */
    const MonumentVirtuals *virtuals;
} MonumentObjectPlaceContext;

/* Constructors (thiscall, return this). */
AbuSimbelObject *AbuSimbelObjectConstruct(
    const MonumentObjectOperations *ops, AbuSimbelObject *self);  /* 0x00401030 */
LibraryObject *LibraryObjectConstruct(
    const MonumentObjectOperations *ops, LibraryObject *self);    /* 0x0040D280 */
CaesareumObject *CaesareumObjectConstruct(
    const MonumentObjectOperations *ops, CaesareumObject *self);  /* 0x00416C20 */

/* View-geometry members: forward self+0x4C and the part count. */
void AbuSimbelUpdatePartViews(const MonumentObjectOperations *ops,
    AbuSimbelObject *self);                                              /* 0x00401420 */
void LibraryUpdatePartViews(const MonumentObjectOperations *ops,
    LibraryObject *self);                                                /* 0x0040D870 */
void CaesareumUpdatePartViews(const MonumentObjectOperations *ops,
    CaesareumObject *self);                                              /* 0x00416F90 */

/* Place members: create the root and linked parts. A nonzero `preview`
   skips the monument registration (native byte argument). */
void AbuSimbelPlace(const MonumentObjectPlaceContext *c,
    AbuSimbelObject *self, int32_t x, int32_t y, int32_t building, uint8_t preview); /* 0x004015A0 */
void LibraryPlace(const MonumentObjectPlaceContext *c,
    LibraryObject *self, int32_t x, int32_t y, int32_t building, uint8_t preview);   /* 0x0040DA90 */
void CaesareumPlace(const MonumentObjectPlaceContext *c,
    CaesareumObject *self, int32_t x, int32_t y, int32_t building, uint8_t preview); /* 0x00417180 */

/* Static construction of a global monument object (`mov ecx, object; jmp ctor`). */
/* Each initializer loads its static object into ECX and jumps to the
   object's constructor (a thiscall). */
typedef struct StaticObjectInitContext {
    void *object;
    void (*construct)(void *object);
} StaticObjectInitContext;

void StaticInitLibrary(const StaticObjectInitContext *init);          /* 0x00413C80, 0x006FD5D8 */
void StaticInitCaesareum(const StaticObjectInitContext *init);        /* 0x00413CC0, 0x006FD368 */
void StaticInitSmallRoyalTomb(const StaticObjectInitContext *init); /* 0x00413D00, 0x006F9320 */
void StaticInitMediumRoyalTomb(const StaticObjectInitContext *init);  /* 0x00413D40, 0x006F5648 */
void StaticInitGrandRoyalTomb(const StaticObjectInitContext *init);  /* 0x00413D80, 0x006E9188 */
void StaticInitLargeRoyalTomb(const StaticObjectInitContext *init);  /* 0x00413DC0, 0x006DE9E0 */
void StaticInitAbuSimbel(const StaticObjectInitContext *init);       /* 0x00413E00, 0x006DE650 */
void StaticInitLighthouse(const StaticObjectInitContext *init);       /* 0x00413E40, 0x006DE548 */

/* atexit registration of the native destructor stub (label address). Each
   returns the registration result discarded by the native caller. */
enum {
    ExitStubFileList = 0x00402390, /* 0x006057C8 -> 0x0041C710 */
    ExitStubLibrary = 0x00413CA0, /* library   -> 0x0040D780 */
    ExitStubCaesareum = 0x00413CE0, /* caesareum -> 0x00416F00 */
    ExitStubSmallRoyalTomb = 0x00413D20, /* 0x006F9320 -> 0x00545630 */
    ExitStubMediumRoyalTomb = 0x00413D60, /* 0x006F5648 -> 0x00558AD0 */
    ExitStubGrandRoyalTomb = 0x00413DA0, /* 0x006E9188 -> 0x0054F360 */
    ExitStubLargeRoyalTomb = 0x00413DE0, /* 0x006DE9E0 -> 0x00555D70 */
    ExitStubAbuSimbel = 0x00413E20, /* abu simbel -> 0x00401390 */
    ExitStubLighthouse = 0x00413E60  /* lighthouse -> 0x004E6530 */
};

void StaticExitFileList(CrtExitRegistry *registry);  /* 0x00402380 */
void StaticExitLibrary(CrtExitRegistry *registry);  /* 0x00413C90 */
void StaticExitCaesareum(CrtExitRegistry *registry);  /* 0x00413CD0 */
void StaticExitSmallRoyalTomb(CrtExitRegistry *registry);  /* 0x00413D10 */
void StaticExitMediumRoyalTomb(CrtExitRegistry *registry);  /* 0x00413D50 */
void StaticExitGrandRoyalTomb(CrtExitRegistry *registry);  /* 0x00413D90 */
void StaticExitLargeRoyalTomb(CrtExitRegistry *registry);  /* 0x00413DD0 */
void StaticExitAbuSimbel(CrtExitRegistry *registry);  /* 0x00413E10 */
void StaticExitLighthouse(CrtExitRegistry *registry);  /* 0x00413E50 */
