#include "monuments/MonumentObjects.h"
#include "building/BuildingTypeIds.h"

#include <stddef.h>
#include <string.h>

enum {
    GridStride = 0xe4,
    AbuSimbelPart = AbuSimbel,
    LibraryPart = AlexandriaLibrary,
    CaesareumPart = Caesareum
};

typedef struct PartSeed {
    int8_t dx, dy, size, kind;
} PartSeed;

/* Parts 0..10 are cliff pieces (cliff kinds 0..6), 11 the back of the
   middle cut, 12 its front, 13 the stairs and 14..15 the statue pairs. */
static const PartSeed abuSimbelSeeds[16] = {
    {1, 7, 3, 5}, {1, -11, 3, 6}, {-5, 4, 3, 0}, {-5, 1, 3, 0}, {-5, -2, 3, 0},
    {-5, -5, 3, 0}, {-5, -8, 3, 0}, {-2, 7, 3, 1}, {-2, -11, 3, 2}, {-5, 7, 3, 3},
    {-5, -11, 3, 4}, {-2, -2, 3, AbuSimbelMidcutBack},
    {1, -2, 3, AbuSimbelMidcutFront}, {4, -2, 3, AbuSimbelStairs},
    {-2, 1, 6, AbuSimbelStatuesFirst}, {-2, -8, 6, AbuSimbelStatuesSecond}
};

static const PartSeed librarySeeds[25] = {
    {-3, -4, 1, 23}, {2, -4, 1, 24}, {-3, -3, 6, 0}, {-2, 3, 4, 1}, {-2, -7, 4, 2},
    {-3, 3, 1, 7}, {2, 3, 1, 8}, {-4, -2, 1, 17}, {3, -2, 1, 18}, {-5, -1, 2, 13},
    {3, -1, 2, 14}, {-4, 1, 1, 10}, {3, 1, 1, 11}, {-5, 4, 3, 3}, {2, 4, 3, 4},
    {-5, -7, 3, 21}, {2, -7, 3, 22}, {3, 2, 2, 6}, {-5, 2, 2, 5}, {-5, -4, 2, 19},
    {3, -4, 2, 20}, {-5, 1, 1, 9}, {4, 1, 1, 12}, {-5, -2, 1, 15}, {4, -2, 1, 16}
};

static const PartSeed caesareumSeeds[9] = {
    {-7, -7, 5, 0}, {-7, -2, 5, 1}, {-7, 3, 5, 2}, {-2, -7, 5, 3}, {-2, -2, 5, 4},
    {-2, 3, 5, 5}, {3, -7, 5, 6}, {3, -2, 5, 7}, {3, 3, 5, 8}
};

/* Native vtable+0 per class and the "caesareumN" strings 0x005793DC..0x005792F8
   (twelve-byte steps downwards). */
static const uint32_t caesareumNames[20] = {
    0x005793dcu, 0x005793d0u, 0x005793c4u, 0x005793b8u, 0x005793acu,
    0x005793a0u, 0x00579394u, 0x00579388u, 0x0057937cu, 0x00579370u,
    0x00579364u, 0x00579358u, 0x0057934cu, 0x00579340u, 0x00579334u,
    0x00579328u, 0x0057931cu, 0x00579310u, 0x00579304u, 0x005792f8u
};

/* The vector constructor 0x00561441 runs element constructor 0x004E50F0 (all
   thirteen words zero); each part is then copied from a CRect-style temporary
   (0x004E5120 sets words 0..3, 0x004E5140 copies). Words 4..12 of that
   temporary are uninitialized native stack and are taken as zero here; the
   view-geometry member rewrites them before use. */
static void SeedParts(ProjectionRecord *parts, const PartSeed *seeds, int32_t count)
{
    memset(parts, 0, sizeof *parts * (size_t)count);
    for (int32_t i = 0; i < count; ++i) {
        parts[i].mapX = (uint32_t)(int32_t)seeds[i].dx;
        parts[i].mapY = (uint32_t)(int32_t)seeds[i].dy;
        parts[i].preservedWord2 = (uint32_t)(int32_t)seeds[i].size;
        parts[i].preservedWord3 = (uint32_t)(int32_t)seeds[i].kind;
    }
}

AbuSimbelObject *AbuSimbelObjectConstruct(
    const MonumentObjectOperations *ops, AbuSimbelObject *self)
{
    ops->constructBase(ops->userData, &self->header);
    self->header.vtable = 0x0056f438u;
    SeedParts(self->parts, abuSimbelSeeds, 16);
    self->header.mode = 0;
    return self;
}

LibraryObject *LibraryObjectConstruct(
    const MonumentObjectOperations *ops, LibraryObject *self)
{
    ops->constructBase(ops->userData, &self->header);
    self->header.vtable = 0x0056f48cu;
    SeedParts(self->parts, librarySeeds, 25);
    self->header.mode = 2;
    return self;
}

CaesareumObject *CaesareumObjectConstruct(
    const MonumentObjectOperations *ops, CaesareumObject *self)
{
    ops->constructBase(ops->userData, &self->header);
    self->header.vtable = 0x0056f4dcu;
    memcpy(self->partAssetNames, caesareumNames, sizeof caesareumNames);
    SeedParts(self->parts, caesareumSeeds, 9);
    self->header.mode = 2;
    return self;
}

void AbuSimbelUpdatePartViews(const MonumentObjectOperations *ops,
    AbuSimbelObject *self)
{
    ops->updatePartViews(ops->userData, &self->header, self->parts, 16);
}

void LibraryUpdatePartViews(const MonumentObjectOperations *ops,
    LibraryObject *self)
{
    ops->updatePartViews(ops->userData, &self->header, self->parts, 25);
}

void CaesareumUpdatePartViews(const MonumentObjectOperations *ops,
    CaesareumObject *self)
{
    ops->updatePartViews(ops->userData, &self->header, self->parts, 9);
}


typedef enum PlaceStyle {
    StyleAbuSimbel,   /* no registration stored, built parts cleared, refresh */
    StyleLibrary,      /* registration, stage 1 and root, road access */
    StyleCaesareum     /* registration and root, no road access */
} PlaceStyle;

static void InitMonumentFields(BuildingTypeRecord *b, PlaceStyle style,
    int32_t registration)
{
    if (style == StyleAbuSimbel) {
        b->monumentRegistration = 0;
        b->monumentWorkerId = 0;
        b->monumentStage = 0;
    } else {
        b->monumentRegistration = registration;
        b->monumentStage = style == StyleLibrary ? 1 : 0;
        b->monumentIsRoot = 1;
        b->monumentWorkerId = 0;
    }
}

static void FinishPart(const MonumentObjectPlaceContext *c, void *self,
    BuildingTypeRecord *b, int32_t id, PlaceStyle style,
    const ProjectionRecord *part)
{
    if (style != StyleCaesareum) {
        int32_t ax = (int32_t)part->mapX, ay = (int32_t)part->mapY;

        c->virtuals->roadAccess(c->virtuals->userData, self, id, &ax, &ay);
        b->roadAccessX = (int16_t)ax;
        b->roadAccessY = (int16_t)ay;
    }
    if (style == StyleAbuSimbel)
        memset(b->abuSimbelBuiltParts, 0, sizeof b->abuSimbelBuiltParts);
    c->virtuals->updateImages(c->virtuals->userData, self, id);
    MapBuildingUndoCapture(c->undo, id);
}

static void PlaceParts(const MonumentObjectPlaceContext *c,
    MonumentObjectHeader *self, const ProjectionRecord *parts, int32_t count,
    uint32_t partType, PlaceStyle style, int32_t x, int32_t y, int32_t building,
    uint8_t preview)
{
    BuildingTypeRecord *root = &c->buildings[building];
    int32_t registration = 0;
    int32_t previous = building;
    int32_t dx = (int32_t)parts[0].mapX, dy = (int32_t)parts[0].mapY;

    if (preview == 0) {
        int32_t r = ConstructionMonumentRegister(c->support, building);

        if (style != StyleAbuSimbel)
            registration = r;
    }
    root->x = (int16_t)(x + dx);
    root->y = (int16_t)(y + dy);
    root->gridOffset = *c->gridStart + (dy + y) * GridStride + dx + x;
    root->subtype = 0;
    root->size = (uint8_t)parts[0].preservedWord2;
    root->prevPartBuildingId = 0;
    InitMonumentFields(root, style, registration);
    FinishPart(c, self, root, building, style, &parts[0]);
    self->pending = 0;
    for (int32_t i = 1; i < count; ++i) {
        const ProjectionRecord *part = &parts[i];
        int32_t id = BuildingAllocate(c->allocation, *c->currentPlayer, partType,
            x + (int32_t)part->mapX, y + (int32_t)part->mapY, 0, previous + 1);
        BuildingTypeRecord *b = &c->buildings[id];

        b->prevPartBuildingId = (int16_t)previous;
        c->buildings[previous].nextPartBuildingId = (int16_t)id;
        b->nextPartBuildingId = 0;
        b->subtype = (int16_t)i;
        b->size = (uint8_t)part->preservedWord2;
        InitMonumentFields(b, style, registration);
        FinishPart(c, self, b, id, style, part);
        previous = id;
    }
    if (style == StyleAbuSimbel)
        MapRefreshAllTiles(c->surface);
}

void AbuSimbelPlace(const MonumentObjectPlaceContext *c,
    AbuSimbelObject *self, int32_t x, int32_t y, int32_t building, uint8_t preview)
{
    PlaceParts(c, &self->header, self->parts, 16, AbuSimbelPart, StyleAbuSimbel,
        x, y, building, preview);
}

void LibraryPlace(const MonumentObjectPlaceContext *c,
    LibraryObject *self, int32_t x, int32_t y, int32_t building, uint8_t preview)
{
    PlaceParts(c, &self->header, self->parts, 25, LibraryPart, StyleLibrary,
        x, y, building, preview);
}

void CaesareumPlace(const MonumentObjectPlaceContext *c,
    CaesareumObject *self, int32_t x, int32_t y, int32_t building, uint8_t preview)
{
    PlaceParts(c, &self->header, self->parts, 9, CaesareumPart, StyleCaesareum,
        x, y, building, preview);
}

static void RunStaticInit(const StaticObjectInitContext *init)
{
    init->construct(init->object);
}

void StaticInitLibrary(const StaticObjectInitContext *init) { RunStaticInit(init); }
void StaticInitCaesareum(const StaticObjectInitContext *init) { RunStaticInit(init); }
void StaticInitSmallRoyalTomb(const StaticObjectInitContext *init) { RunStaticInit(init); }
void StaticInitMediumRoyalTomb(const StaticObjectInitContext *init) { RunStaticInit(init); }
void StaticInitGrandRoyalTomb(const StaticObjectInitContext *init) { RunStaticInit(init); }
void StaticInitLargeRoyalTomb(const StaticObjectInitContext *init) { RunStaticInit(init); }
void StaticInitAbuSimbel(const StaticObjectInitContext *init) { RunStaticInit(init); }
void StaticInitLighthouse(const StaticObjectInitContext *init) { RunStaticInit(init); }

void StaticExitFileList(CrtExitRegistry *registry)
{ (void)CrtRegisterExitCallback(registry, ExitStubFileList); }
void StaticExitLibrary(CrtExitRegistry *registry)
{ (void)CrtRegisterExitCallback(registry, ExitStubLibrary); }
void StaticExitCaesareum(CrtExitRegistry *registry)
{ (void)CrtRegisterExitCallback(registry, ExitStubCaesareum); }
void StaticExitSmallRoyalTomb(CrtExitRegistry *registry)
{ (void)CrtRegisterExitCallback(registry, ExitStubSmallRoyalTomb); }
void StaticExitMediumRoyalTomb(CrtExitRegistry *registry)
{ (void)CrtRegisterExitCallback(registry, ExitStubMediumRoyalTomb); }
void StaticExitGrandRoyalTomb(CrtExitRegistry *registry)
{ (void)CrtRegisterExitCallback(registry, ExitStubGrandRoyalTomb); }
void StaticExitLargeRoyalTomb(CrtExitRegistry *registry)
{ (void)CrtRegisterExitCallback(registry, ExitStubLargeRoyalTomb); }
void StaticExitAbuSimbel(CrtExitRegistry *registry)
{ (void)CrtRegisterExitCallback(registry, ExitStubAbuSimbel); }
void StaticExitLighthouse(CrtExitRegistry *registry)
{ (void)CrtRegisterExitCallback(registry, ExitStubLighthouse); }
