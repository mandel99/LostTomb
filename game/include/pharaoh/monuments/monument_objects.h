#ifndef PHARAOH_MONUMENTS_MONUMENT_OBJECTS_H
#define PHARAOH_MONUMENTS_MONUMENT_OBJECTS_H

#include <stdint.h>

#include "pharaoh/building/allocation.h"
#include "pharaoh/building/construction_support.h"
#include "pharaoh/building/type_queries.h"
#include "pharaoh/core/record_geometry.h"
#include "pharaoh/map/surface_tiles.h"
#include "pharaoh/runtime/crt_runtime_leaves.h"

/* Native monument object header built by 0x004E5210: vtable, mode word,
   pending flag, one base part record and three asset-name pointers. */
typedef struct PharaohMonumentObjectHeader {
    uint32_t vtable;                       /* +00 */
    int32_t mode;                          /* +04 */
    int32_t pending;                       /* +08 */
    PharaohProjectionRecord base_part;     /* +0C */
    uint32_t asset_names[3];               /* +40 */
} PharaohMonumentObjectHeader;

/* Abu Simbel part kinds: the fourth seed word of the parts 0x00401030
   builds. 0x00401800 loads AbuSimbel.sg3 into library 26 (groups
   812..827) and draws each kind from these bitmaps of it. */
enum PharaohAbuSimbelPartKind {
    PHARAOH_ABU_SIMBEL_CLIFF_FIRST = 0,    /* 0..6: abu-cliffs, groups 818..825 by view */
    PHARAOH_ABU_SIMBEL_CLIFF_LAST = 6,
    PHARAOH_ABU_SIMBEL_MIDCUT_BACK = 7,    /* midcut_back (815); backing (814) from behind */
    PHARAOH_ABU_SIMBEL_MIDCUT_FRONT = 8,   /* midcut_front (816) */
    PHARAOH_ABU_SIMBEL_STAIRS = 9,         /* stairs (817) */
    PHARAOH_ABU_SIMBEL_STATUES_FIRST = 10, /* 2statue (813); backing (812) from behind */
    PHARAOH_ABU_SIMBEL_STATUES_SECOND = 11
};
typedef struct PharaohAbuSimbelObject {
    PharaohMonumentObjectHeader header;
    PharaohProjectionRecord parts[16];     /* +4C */
} PharaohAbuSimbelObject;

typedef struct PharaohLibraryObject {
    PharaohMonumentObjectHeader header;
    PharaohProjectionRecord parts[25];     /* +4C */
} PharaohLibraryObject;

/* Royal tomb object (base vtable 0x005701A0): the monument header, then
   one entry per part in each array. +0x4C is the material request that
   0x00452200 clears, +0x50 the shaft part (the part 0x00547DE0 places on
   clear terrain and the special preview 0x00545FC0 reads) and +0x54 the
   idle state 0x005468D0 stores and 0x00545760 reads. Construction copies
   each part's arrays into its building record. */
typedef struct PharaohRoyalTombObjectHead {
    PharaohMonumentObjectHeader header;    /* +00 */
    uint8_t material_request;              /* +4C */
    int32_t shaft_part;                    /* +50, index of the last (shaft) part */
    uint32_t idle;                         /* +54 */
} PharaohRoyalTombObjectHead;
/* Royal tomb part kinds (chamber_kind). 0x004F46D5..0x004F474B load each
   size's SG3 into a fixed library: small TombThut (25, groups 791..811),
   medium TombTut (27, 828..850), large TombSeti (28, 851..879) and grand
   TombRam (29, 880..914). The mission byte 0x00E38EA8 selects TombThutFin
   for 0x27..0x29, TombTutFin for 0x28..0x29 and TombSetiFin for 0x29.
   The query images 00545760, 00558C00, 00555EA0 and 0054F490 draw each
   kind from these bitmaps of that file. */
enum PharaohRoyalTombChamberKind {
    PHARAOH_TOMB_CHAMBER_HALLWAY_1 = 0,      /* 0..2: hallwaysbmp */
    PHARAOH_TOMB_CHAMBER_HALLWAY_2 = 1,
    PHARAOH_TOMB_CHAMBER_HALLWAY_3 = 2,
    PHARAOH_TOMB_CHAMBER_ROOM1_1 = 3,        /* 3..5: room1a_1b_1c */
    PHARAOH_TOMB_CHAMBER_ROOM1_2 = 4,
    PHARAOH_TOMB_CHAMBER_ROOM1_3 = 5,
    PHARAOH_TOMB_CHAMBER_ROOM2_1 = 6,        /* 6..8: room2a_2b_2c */
    PHARAOH_TOMB_CHAMBER_ROOM2_2 = 7,
    PHARAOH_TOMB_CHAMBER_ROOM2_3 = 8,
    PHARAOH_TOMB_CHAMBER_ROOM3_1 = 9,        /* 9..11: room3a_3b_3c */
    PHARAOH_TOMB_CHAMBER_ROOM3_2 = 10,
    PHARAOH_TOMB_CHAMBER_ROOM3_3 = 11,
    PHARAOH_TOMB_CHAMBER_ROOM4_5_1 = 12,     /* 12..14: room4a_5a_5b */
    PHARAOH_TOMB_CHAMBER_ROOM4_5_2 = 13,
    PHARAOH_TOMB_CHAMBER_ROOM4_5_3 = 14,
    PHARAOH_TOMB_CHAMBER_THUTMOSE_1 = 15,    /* 15..16: thutmose */
    PHARAOH_TOMB_CHAMBER_THUTMOSE_2 = 16,
    PHARAOH_TOMB_CHAMBER_GROUND = 17,        /* tombground */
    PHARAOH_TOMB_CHAMBER_ENTRANCE = 18,      /* Entrance(All) */
    PHARAOH_TOMB_CHAMBER_TUTANKHAMUN_1 = 19, /* 19..21: tutankamen */
    PHARAOH_TOMB_CHAMBER_TUTANKHAMUN_2 = 20,
    PHARAOH_TOMB_CHAMBER_TUTANKHAMUN_3 = 21,
    PHARAOH_TOMB_CHAMBER_SETI_1 = 22,        /* 22..23: seti */
    PHARAOH_TOMB_CHAMBER_SETI_2 = 23,
    PHARAOH_TOMB_CHAMBER_RAMSES_1 = 24,      /* 24..26: ramses */
    PHARAOH_TOMB_CHAMBER_RAMSES_2 = 25,
    PHARAOH_TOMB_CHAMBER_RAMSES_3 = 26,
    PHARAOH_TOMB_CHAMBER_CLIFF_1 = 27,       /* 27..28: tombcliff */
    PHARAOH_TOMB_CHAMBER_CLIFF_2 = 28,
    PHARAOH_TOMB_CHAMBER_HALLWAY_END = 29    /* hallwaysbmp2 */
};
/* completed_image: nonzero lets a finished part show its completed phase.
   closed_image: the tombground variant (0..4) the query images draw from
   TombThut group 805 while the part is unstarted. */
#define PHARAOH_ROYAL_TOMB_OBJECT(Name, Parts) typedef struct Name { \
    PharaohRoyalTombObjectHead head; \
    uint32_t view[Parts]; \
    int32_t chamber_kind[Parts]; \
    int32_t neighbour_offsets[Parts][6]; \
    int32_t remaining_work[Parts][3]; \
    uint8_t completed_image[Parts]; \
    uint8_t closed_image[Parts]; \
    PharaohProjectionRecord parts[Parts]; \
} Name
PHARAOH_ROYAL_TOMB_OBJECT(PharaohSmallRoyalTombObject, 0xa7);  /* Thutmose, TombThut; vtable 0x00570160, BuildingSmallRoyalTomb */
PHARAOH_ROYAL_TOMB_OBJECT(PharaohMediumRoyalTombObject, 0x9e); /* Tutankhamun, TombTut; vtable 0x00570268, BuildingMediumRoyalTomb */
PHARAOH_ROYAL_TOMB_OBJECT(PharaohLargeRoyalTombObject, 0x1b5); /* Seti, TombSeti; vtable 0x00570228, BuildingLargeRoyalTomb */
PHARAOH_ROYAL_TOMB_OBJECT(PharaohGrandRoyalTombObject, 0x201); /* Ramses, TombRam; vtable 0x005701E8, BuildingGrandRoyalTomb */
_Static_assert(sizeof(PharaohRoyalTombObjectHead) == 0x58 &&
    offsetof(PharaohRoyalTombObjectHead, material_request) == 0x4c &&
    offsetof(PharaohRoyalTombObjectHead, shaft_part) == 0x50 &&
    offsetof(PharaohRoyalTombObjectHead, idle) == 0x54 &&
    offsetof(PharaohSmallRoyalTombObject, chamber_kind) == 0x2f4 &&
    offsetof(PharaohSmallRoyalTombObject, neighbour_offsets) == 0x590 &&
    offsetof(PharaohSmallRoyalTombObject, remaining_work) == 0x1538 &&
    offsetof(PharaohSmallRoyalTombObject, completed_image) == 0x1d0c &&
    offsetof(PharaohSmallRoyalTombObject, closed_image) == 0x1db3 &&
    offsetof(PharaohSmallRoyalTombObject, parts) == 0x1e5c &&
    sizeof(PharaohSmallRoyalTombObject) == 0x4048 &&
    offsetof(PharaohMediumRoyalTombObject, chamber_kind) == 0x2d0 &&
    offsetof(PharaohMediumRoyalTombObject, neighbour_offsets) == 0x548 &&
    offsetof(PharaohMediumRoyalTombObject, remaining_work) == 0x1418 &&
    offsetof(PharaohMediumRoyalTombObject, completed_image) == 0x1b80 &&
    offsetof(PharaohMediumRoyalTombObject, closed_image) == 0x1c1e &&
    offsetof(PharaohMediumRoyalTombObject, parts) == 0x1cbc &&
    sizeof(PharaohMediumRoyalTombObject) == 0x3cd4 &&
    offsetof(PharaohLargeRoyalTombObject, chamber_kind) == 0x72c &&
    offsetof(PharaohLargeRoyalTombObject, neighbour_offsets) == 0xe00 &&
    offsetof(PharaohLargeRoyalTombObject, remaining_work) == 0x36f8 &&
    offsetof(PharaohLargeRoyalTombObject, completed_image) == 0x4b74 &&
    offsetof(PharaohLargeRoyalTombObject, closed_image) == 0x4d29 &&
    offsetof(PharaohLargeRoyalTombObject, parts) == 0x4ee0 &&
    sizeof(PharaohLargeRoyalTombObject) == 0xa7a4 &&
    offsetof(PharaohGrandRoyalTombObject, chamber_kind) == 0x85c &&
    offsetof(PharaohGrandRoyalTombObject, neighbour_offsets) == 0x1060 &&
    offsetof(PharaohGrandRoyalTombObject, remaining_work) == 0x4078 &&
    offsetof(PharaohGrandRoyalTombObject, completed_image) == 0x5884 &&
    offsetof(PharaohGrandRoyalTombObject, closed_image) == 0x5a85 &&
    offsetof(PharaohGrandRoyalTombObject, parts) == 0x5c88 &&
    sizeof(PharaohGrandRoyalTombObject) == 0xc4bc, "native royal tomb object layouts");
/* One part's arrays of a royal tomb object of any size. */
typedef struct PharaohRoyalTombArrays {
    PharaohRoyalTombObjectHead *head;
    uint32_t *view;
    int32_t *chamber_kind;
    int32_t (*neighbour_offsets)[6];
    int32_t (*remaining_work)[3];
    uint8_t *completed_image, *closed_image;
    PharaohProjectionRecord *parts;
    uint32_t part_count;
} PharaohRoyalTombArrays;
#define PHARAOH_ROYAL_TOMB_ARRAYS(o) ((PharaohRoyalTombArrays){&(o)->head, (o)->view, \
    (o)->chamber_kind, (o)->neighbour_offsets, (o)->remaining_work, (o)->completed_image, \
    (o)->closed_image, (o)->parts, (uint32_t)(sizeof((o)->view) / sizeof((o)->view[0]))})
/* The lighthouse placement object of vtable 0x0056F6E8: two parts. */
typedef struct PharaohLighthouseObject {
    PharaohMonumentObjectHeader header;
    PharaohProjectionRecord parts[2];      /* +4C */
} PharaohLighthouseObject;
typedef struct PharaohCaesareumObject {
    PharaohMonumentObjectHeader header;
    PharaohProjectionRecord parts[9];      /* +4C */
    uint32_t part_asset_names[20];         /* +220, "caesareum1".."caesareum20" */
} PharaohCaesareumObject;

_Static_assert(sizeof(PharaohMonumentObjectHeader) == 0x4c, "monument header");
_Static_assert(sizeof(PharaohAbuSimbelObject) == 0x38c, "abu simbel object");
_Static_assert(sizeof(PharaohLibraryObject) == 0x560, "library object");
_Static_assert(sizeof(PharaohCaesareumObject) == 0x270, "caesareum object");
_Static_assert(offsetof(PharaohLighthouseObject, parts) == 0x4c, "lighthouse parts");

/* Host-bound members that belong to other groups: the base constructor
   0x004E5210 and the base view-geometry method 0x004E5490. */
typedef struct PharaohMonumentObjectOperations {
    void *user_data;
    void (*construct_base)(void *user_data, PharaohMonumentObjectHeader *object); /* 0x004E5210 */
    void (*update_part_views)(void *user_data, PharaohMonumentObjectHeader *object,
        PharaohProjectionRecord *parts, int32_t count);         /* 0x004E5490 */
} PharaohMonumentObjectOperations;

/* Virtual members used by the place methods: vtable+0x20 road access and
   vtable+0x18 image update of the receiving monument class. */
typedef struct PharaohMonumentVirtuals {
    void *user_data;
    void (*road_access)(void *user_data, void *object, int32_t building,
        int32_t *x, int32_t *y);
    void (*update_images)(void *user_data, void *object, int32_t building);
} PharaohMonumentVirtuals;

typedef struct PharaohMonumentObjectPlaceContext {
    PharaohBuildingTypeRecord *buildings;            /* 0x007999D8, stride 0x108 */
    PharaohBuildingAllocationContext *allocation;    /* 0x0046A400 */
    PharaohConstructionSupportContext *support;      /* 0x004F4F80 */
    PharaohMapBuildingUndo *undo;                    /* 0x00485100 */
    PharaohMapSurfaceContext *surface;               /* 0x004DEA50 */
    const uint32_t *current_player;                  /* 0x00EAAC28 */
    const int32_t *grid_start;                       /* 0x00BCA2D8 */
    const PharaohMonumentVirtuals *virtuals;
} PharaohMonumentObjectPlaceContext;

/* Constructors (thiscall, return this). */
PharaohAbuSimbelObject *pharaoh_abu_simbel_object_construct(
    const PharaohMonumentObjectOperations *ops, PharaohAbuSimbelObject *self);  /* 0x00401030 */
PharaohLibraryObject *pharaoh_library_object_construct(
    const PharaohMonumentObjectOperations *ops, PharaohLibraryObject *self);    /* 0x0040D280 */
PharaohCaesareumObject *pharaoh_caesareum_object_construct(
    const PharaohMonumentObjectOperations *ops, PharaohCaesareumObject *self);  /* 0x00416C20 */

/* View-geometry members: forward self+0x4C and the part count. */
void pharaoh_abu_simbel_update_part_views(const PharaohMonumentObjectOperations *ops,
    PharaohAbuSimbelObject *self);                                              /* 0x00401420 */
void pharaoh_library_update_part_views(const PharaohMonumentObjectOperations *ops,
    PharaohLibraryObject *self);                                                /* 0x0040D870 */
void pharaoh_caesareum_update_part_views(const PharaohMonumentObjectOperations *ops,
    PharaohCaesareumObject *self);                                              /* 0x00416F90 */

/* Place members: create the root and linked parts. A nonzero `preview`
   skips the monument registration (native byte argument). */
void pharaoh_abu_simbel_place(const PharaohMonumentObjectPlaceContext *c,
    PharaohAbuSimbelObject *self, int32_t x, int32_t y, int32_t building, uint8_t preview); /* 0x004015A0 */
void pharaoh_library_place(const PharaohMonumentObjectPlaceContext *c,
    PharaohLibraryObject *self, int32_t x, int32_t y, int32_t building, uint8_t preview);   /* 0x0040DA90 */
void pharaoh_caesareum_place(const PharaohMonumentObjectPlaceContext *c,
    PharaohCaesareumObject *self, int32_t x, int32_t y, int32_t building, uint8_t preview); /* 0x00417180 */

/* Static construction of a global monument object (`mov ecx, object; jmp ctor`). */
/* Each initializer loads its static object into ECX and jumps to the
   object's constructor (a thiscall). */
typedef struct PharaohStaticObjectInitContext {
    void *object;
    void (*construct)(void *object);
} PharaohStaticObjectInitContext;

void pharaoh_static_init_library(const PharaohStaticObjectInitContext *init);          /* 0x00413C80, 0x006FD5D8 */
void pharaoh_static_init_caesareum(const PharaohStaticObjectInitContext *init);        /* 0x00413CC0, 0x006FD368 */
void pharaoh_static_init_small_royal_tomb(const PharaohStaticObjectInitContext *init); /* 0x00413D00, 0x006F9320 */
void pharaoh_static_init_medium_royal_tomb(const PharaohStaticObjectInitContext *init);  /* 0x00413D40, 0x006F5648 */
void pharaoh_static_init_grand_royal_tomb(const PharaohStaticObjectInitContext *init);  /* 0x00413D80, 0x006E9188 */
void pharaoh_static_init_large_royal_tomb(const PharaohStaticObjectInitContext *init);  /* 0x00413DC0, 0x006DE9E0 */
void pharaoh_static_init_abu_simbel(const PharaohStaticObjectInitContext *init);       /* 0x00413E00, 0x006DE650 */
void pharaoh_static_init_lighthouse(const PharaohStaticObjectInitContext *init);       /* 0x00413E40, 0x006DE548 */

/* atexit registration of the native destructor stub (label address). Each
   returns the registration result discarded by the native caller. */
enum {
    PHARAOH_EXIT_STUB_FILE_LIST = 0x00402390, /* 0x006057C8 -> 0x0041C710 */
    PHARAOH_EXIT_STUB_LIBRARY = 0x00413CA0, /* library   -> 0x0040D780 */
    PHARAOH_EXIT_STUB_CAESAREUM = 0x00413CE0, /* caesareum -> 0x00416F00 */
    PHARAOH_EXIT_STUB_SMALL_ROYAL_TOMB = 0x00413D20, /* 0x006F9320 -> 0x00545630 */
    PHARAOH_EXIT_STUB_MEDIUM_ROYAL_TOMB = 0x00413D60, /* 0x006F5648 -> 0x00558AD0 */
    PHARAOH_EXIT_STUB_GRAND_ROYAL_TOMB = 0x00413DA0, /* 0x006E9188 -> 0x0054F360 */
    PHARAOH_EXIT_STUB_LARGE_ROYAL_TOMB = 0x00413DE0, /* 0x006DE9E0 -> 0x00555D70 */
    PHARAOH_EXIT_STUB_ABU_SIMBEL = 0x00413E20, /* abu simbel -> 0x00401390 */
    PHARAOH_EXIT_STUB_LIGHTHOUSE = 0x00413E60  /* lighthouse -> 0x004E6530 */
};

void pharaoh_static_exit_file_list(PharaohCrtExitRegistry *registry);  /* 0x00402380 */
void pharaoh_static_exit_library(PharaohCrtExitRegistry *registry);  /* 0x00413C90 */
void pharaoh_static_exit_caesareum(PharaohCrtExitRegistry *registry);  /* 0x00413CD0 */
void pharaoh_static_exit_small_royal_tomb(PharaohCrtExitRegistry *registry);  /* 0x00413D10 */
void pharaoh_static_exit_medium_royal_tomb(PharaohCrtExitRegistry *registry);  /* 0x00413D50 */
void pharaoh_static_exit_grand_royal_tomb(PharaohCrtExitRegistry *registry);  /* 0x00413D90 */
void pharaoh_static_exit_large_royal_tomb(PharaohCrtExitRegistry *registry);  /* 0x00413DD0 */
void pharaoh_static_exit_abu_simbel(PharaohCrtExitRegistry *registry);  /* 0x00413E10 */
void pharaoh_static_exit_lighthouse(PharaohCrtExitRegistry *registry);  /* 0x00413E50 */

#endif
