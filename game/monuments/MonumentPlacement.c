/* Pyramid entry tile and mausoleum part chain placement. */
#include "monuments/MonumentPlacement.h"
#include "building/BuildingTypeIds.h"
#include "map/GridGeometry.h"

#include <stddef.h>
#include <string.h>

_Static_assert(offsetof(BuildingRecord, pyramidSizeVariant) == 0x54 &&
    offsetof(BuildingRecord, monumentStage) == 0x58 &&
    offsetof(BuildingRecord, monumentWorkerId) == 0x5c,
    "native monument record fields");

enum {
    
    PyramidEntry = PyramidEntryTile,
    MausoleumPart = Mausoleum,
    MausoleumParts = 116,
    Grid = MapGridWidth,
    PrepAllCorners = 0x0f /* one levelling bit per corner */
};

/* 0x004F5F10: the entry tile of a pyramid's root, relative to the map diamond. */
void PyramidCreateEntryTile(PyramidEntryContext *c, int32_t buildingId)
{
    PyramidConstructionContext *p = c->pyramid;
    BuildingRecord *buildings = p->summary->buildings;
    const int32_t size = *c->entrySize;
    int32_t root, tile, x, y, entry;

    if (buildings[buildingId].buildingType != Pyramid) {
        return;
    }
    root = buildingId - buildings[buildingId].subtype;
    tile = buildings[root].gridOffset + (*p->summary->style == PyramidStyleMastaba ?
        c->mastabaEntryOffsets[buildings[root].pyramidSizeVariant] :
        c->entryOffsets[buildings[root].pyramidSizeVariant]);
    x = tile % Grid - *c->diamondXMin;
    y = tile / Grid - *c->diamondYMin;
    entry = BuildingAllocate(p->allocation, *p->currentPlayer, PyramidEntry, x, y, 0, 0);
    MapBuildingUndoCapture(c->undo, entry);
    BuildingConstructionAddToMap(p->construction, *p->currentPlayer, PyramidEntry,
        entry, x, y, size, 0, 0);
    buildings[entry].subtype = (int16_t)root;
}

_Static_assert(offsetof(BuildingRecord, monumentRegistration) == 0x54 &&
    offsetof(BuildingRecord, monumentStage) == 0x58 &&
    offsetof(BuildingRecord, monumentWorkerId) == 0x5c &&
    offsetof(BuildingRecord, monumentIsRoot) == 0x60 &&
    offsetof(BuildingRecord, originX) == 0x68 &&
    offsetof(BuildingRecord, originY) == 0x6c &&
    offsetof(BuildingRecord, mausoleumOrientation) == 0x70,
    "monument part fields keep the native offsets");

/* Shared monument fields of a mausoleum part: registration, stage, worker,
   anchor and orientation (DWORDs +0x54..+0x70). */
static void InitPart(BuildingRecord *b, int32_t size, int32_t registration,
    int32_t rootFlag, int32_t x, int32_t y, uint32_t orientation)
{
    b->size = (uint8_t)size;
    b->monumentRegistration = registration;
    b->monumentStage = 0;
    b->monumentIsRoot = rootFlag;
    b->monumentWorkerId = 0;
    b->originX = x;
    b->originY = y;
    b->mausoleumOrientation = orientation;
}

/* 0x004DF9D0: the root and 115 linked parts (type 0xDE) of a mausoleum. A real
   placement registers the monument; a preview takes its rotation from the
   cursor state. */
void MausoleumPlace(MausoleumPlacementContext *c, int32_t x, int32_t y,
    int32_t buildingId, uint8_t preview)
{
    MausoleumPartDescriptor d;
    BuildingRecord *root = &c->buildings[buildingId];
    int32_t registration = 0;
    uint32_t orientation;
    int32_t previous = buildingId;

    if (preview == 0) {
        registration = ConstructionMonumentRegister(c->support, buildingId);
        orientation = (uint32_t)*c->viewOrientation;
    } else {
        orientation = (*c->previewRotation & 0xffffu) >> 13;
    }
    MausoleumPartDescribe(c->projection, &d, 0, *c->viewOrientation,
        (int32_t)orientation);
    root->x = (int16_t)(d.dx + x);
    root->y = (int16_t)(d.dy + y);
    root->gridOffset = *c->gridStart + (d.dy + y) * Grid + d.dx + x;
    root->subtype = 0;
    root->prevPartBuildingId = 0;
    InitPart(root, d.size, registration, 1, x, y, orientation);
    MausoleumUpdateMap(c->images, buildingId);
    MapBuildingUndoCapture(c->undo, buildingId);
    for (int32_t part = 1; part < MausoleumParts; ++part) {
        int32_t id;
        BuildingRecord *b;

        MausoleumPartDescribe(c->projection, &d, part, *c->viewOrientation,
            (int32_t)orientation);
        id = BuildingAllocate(c->allocation, *c->currentPlayer, MausoleumPart,
            d.dx + x, d.dy + y, 0, previous + 1);
        b = &c->buildings[id];
        b->prevPartBuildingId = (int16_t)previous;
        b->nextPartBuildingId = 0;
        c->buildings[previous].nextPartBuildingId = (int16_t)id;
        b->subtype = (int16_t)part;
        InitPart(b, d.size, registration, 0, x, y, orientation);
        MausoleumUpdateMap(c->images, id);
        MapBuildingUndoCapture(c->undo, id);
        previous = id;
    }
}

static int32_t LocalPyramidStyle(const PyramidPartsContext *c)
{
    return *c->entry->pyramid->summary->style;
}

/* 0x004F3C90: corner parts enter phase 3 and redraw; a complex temple's entry
   segment is refreshed in mode 2. */
void PyramidMarkCorners(PyramidPartsContext *c, int32_t root)
{
    PyramidConstructionContext *p = c->entry->pyramid;
    BuildingRecord *buildings = p->summary->buildings;
    const uint8_t variant = buildings[root].pyramidSizeVariant;
    const int32_t rotation = *p->viewOrientation / 2;
    const PyramidCornerList *list = &(LocalPyramidStyle(c) != PyramidStyleMastaba ?
        c->cornerLists : c->mastabaCornerLists)[variant];

    for (int32_t i = 0; i < list->count; ++i) {
        const int32_t part = list->entries[i][0] + root;
        buildings[part].pyramidWorkPhase = 3;
        buildings[part].pyramidPrepMask = 0;
        PyramidUpdatePieceImage(p->images, part, rotation, variant);
    }
    if (PyramidHasComplexTemple(LocalPyramidStyle(c), p->complexTempleByVariant, variant)) {
        const int32_t tile = (p->variantEntryOffsets[variant] + buildings[root].gridOffset) -
            *p->gridStart;
        PyramidMapSegmentUpdate(p->surface, tile % Grid, tile / Grid, 2, 0);
    }
}

/* Native 0x004EE7D4/0x004EE7DF read the entry's second DWORD (+4), its layers. */
static uint8_t LayoutLayers(const PyramidPartsContext *c, int32_t variant, int32_t part)
{
    const PyramidSummaryContext *s = c->entry->pyramid->summary;
    return (uint8_t)(LocalPyramidStyle(c) == PyramidStyleMastaba ? s->mastabaLayout[variant][part].layers :
        s->pyramidLayout[variant][part].layers);
}

/* Work state shared by every new pyramid part (+0x54..+0x68). */
static void InitPyramidPart(PyramidPartsContext *c, BuildingRecord *b, int32_t part)
{
    const int32_t variant = *c->variant;

    b->pyramidSizeVariant = (uint8_t)variant;
    b->pyramidWorkPhase = 2;
    b->pyramidWorkColumn = 0;
    b->pyramidWorkerId = 0;
    b->pyramidWorkRow = 0;
    b->pyramidTargetLayers = LayoutLayers(c, variant, part);
    b->pyramidRamp1Height = 0;
    b->pyramidRamp2Height = 0;
    b->pyramidPrepMask = PrepAllCorners;
    b->pyramidWorkerXA = 0;
    b->pyramidWorkerYA = 0;
    b->pyramidWorkerXB = 0;
    b->pyramidWorkerYB = 0;
    b->pyramidWorkerImage = 0;
}

static int32_t BlockTotal(const PyramidPartsContext *c, int32_t variant)
{
    const PyramidSummaryContext *s = c->entry->pyramid->summary;
    switch (LocalPyramidStyle(c)) {
    case PyramidStyleBent: return s->bentBlockTotals[variant];
    case PyramidStyleMudbrick: case PyramidStylePyramid: return s->blockTotals[variant];
    case PyramidStyleStepped: return s->steppedBlockTotals[variant];
    case PyramidStyleMastaba: return s->mastabaBlockTotals[variant];
    default: return 0;
    }
}

static void Stamp(PyramidPartsContext *c, int32_t id)
{
    const PyramidConstructionContext *p = c->entry->pyramid;
    PyramidStampFootprint(p->summary->buildings, id, *p->mapWidth, *p->mapHeight,
        *p->gridStart,
        (const MapTileAreaOffset (*)[6])(const void *)c->farmDisplayTileOffsets,
        c->terrain, c->buildingIds, c->markCursor);
}

/* 0x004EE780: initialise the root, register it, allocate the remaining parts
   of the selected size variant as a linked chain, then mark the corners and
   create the entry tile. */
void PyramidCreateParts(PyramidPartsContext *c, uint32_t owner, int32_t x,
    int32_t y, int32_t unused, int32_t root)
{
    PyramidConstructionContext *p = c->entry->pyramid;
    BuildingRecord *buildings = p->summary->buildings;
    BuildingRecord *r = &buildings[root];
    int32_t previous = root;

    (void)unused;
    r->prevPartBuildingId = 0;
    InitPyramidPart(c, r, 0);
    /* The native WORD store keeps the low half of the DWORD total. */
    r->monumentRemainingBlocks = (int16_t)BlockTotal(c, *c->variant);
    r->subtype = 0;
    r->size = 2;
    Stamp(c, root);
    ConstructionMonumentRegister(c->support, root);
    for (int32_t part = 1;; ++part) {
        const int32_t count = LocalPyramidStyle(c) == PyramidStyleMastaba ?
            p->summary->mastabaPartCounts[*c->variant] : p->summary->partCounts[*c->variant];
        const int32_t (*offsets)[2];
        int32_t id;
        BuildingRecord *b;

        if (part >= count) {
            break;
        }
        offsets = LocalPyramidStyle(c) == PyramidStyleMastaba ? c->mastabaPartOffsets : c->partOffsets;
        id = BuildingAllocate(p->allocation, owner, Pyramid, offsets[part - 1][0] + x,
            offsets[part - 1][1] + y, 0, previous + 1);
        MapBuildingUndoCapture(c->entry->undo, id);
        b = &buildings[id];
        b->prevPartBuildingId = (int16_t)previous;
        buildings[previous].nextPartBuildingId = (int16_t)id;
        b->nextPartBuildingId = 0;
        b->subtype = (int16_t)part;
        b->size = 2;
        InitPyramidPart(c, b, part);
        Stamp(c, id);
        previous = id;
    }
    previous -= buildings[previous].subtype;
    PyramidMarkCorners(c, previous);
    PyramidCreateEntryTile(c->entry, previous);
}
