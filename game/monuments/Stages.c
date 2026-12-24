#include "monuments/Stages.h"
#include "walker/WalkerActionIds.h"
#include "walker/WalkerTypeIds.h"
#include "building/BuildingTypeIds.h"
#include "monuments/MonumentObjects.h"
#include "rendering/MonumentSceneData.h"

#include <stddef.h>
#include <string.h>
#include "building/BuildingStateIds.h"
#include "monuments/Definitions.h"
#include "building/BuildingRecord.h"

_Static_assert(offsetof(BuildingRecord, monumentRemainingBlocks)
    == 0xc8, "native signed remaining-block count");

/* Complete hot-C translation of native 0x004F6020. */
bool PyramidIsComplete(const BuildingRecord *buildings,
    int32_t buildingId, const PyramidCompletionOperations *operations)
{
    const BuildingRecord *part = &buildings[buildingId];
    if (part->buildingType != Pyramid) return false;
    const BuildingRecord *main =
        &buildings[(int32_t)((uint32_t)buildingId - (uint32_t)part->subtype)];
    const int32_t size = main->pyramidSizeVariant;
    if (main->monumentRemainingBlocks >= 1) return false;
    if (operations->hasComplexTemple(operations->userData, size))
        return operations->complexTempleFreeTile(operations->userData,
            main, size) == 0;
    return true;
}

_Static_assert(sizeof(PyramidWorkDescriptor) == 20,
    "native pyramid work descriptor must remain five DWORDs");
_Static_assert(sizeof(MonumentLayoutPair) == 8,
    "native monument layout pair must remain two DWORDs");
_Static_assert(sizeof(PyramidWorkSegment) == 16,
    "native pyramid work segment must remain four DWORDs");

/* Complete logical-byte one-callee C translation of Pharaoh.exe 0x004F28B0. */
uint8_t PyramidPartIsPairSecond(
    const BuildingRecord buildings[BuildingRecordCount],
    int32_t buildingId, uint32_t pyramidStyle,
    const MonumentLayoutPair *regularPairs,
    const MonumentLayoutPair *styleFivePairs,
    const int32_t *frontierParts, int32_t frontierCount)
{
    uint8_t secondSide = (uint8_t)buildingId;
    if (PyramidFindPairedWorkPiece(buildings, buildingId,
            pyramidStyle, regularPairs, styleFivePairs, frontierParts,
            frontierCount, &secondSide) < 1)
        return 0;
    return secondSide != 0;
}

/* Complete full-EAX one-callee C translation of Pharaoh.exe 0x004F28E0. */
int32_t PyramidPairWaitingMason(
    const BuildingRecord buildings[BuildingRecordCount],
    const WalkerRecord walkers[WalkerRecordCount],
    int32_t buildingId, uint32_t pyramidStyle,
    const MonumentLayoutPair *regularPairs,
    const MonumentLayoutPair *styleFivePairs,
    const int32_t *frontierParts, int32_t frontierCount)
{
    uint8_t secondSide = (uint8_t)buildingId;
    const int32_t pairedId = PyramidFindPairedWorkPiece(
        buildings, buildingId, pyramidStyle, regularPairs,
        styleFivePairs, frontierParts, frontierCount, &secondSide);
    int32_t walkerId;
    if (pairedId < 1) return -1;
    walkerId = buildings[pairedId].pyramidWorkerId; /* the native reads the part's pyramid worker word, not the walker slot */
    if (walkerId != 0) {
        if (walkers[walkerId].type == Bricklayer)
            return walkers[walkerId].actionState == BricklayerActionWaiting ? walkerId : 0;
        if (walkers[walkerId].type == StoneMason)
            return walkers[walkerId].actionState == StonemasonActionWaiting ? walkerId : 0; /* 0x004F2932: cmp 10 */
    }
    return 0;
}
_Static_assert(sizeof(PyramidSpecialStageEntry) == 8,
    "native pyramid special-stage entry must remain two DWORDs");

_Static_assert(offsetof(MonumentSpotAssignment, walkerId) == 0x12 &&
    offsetof(MonumentSpotAssignment, actionState) == 0x14,
    "native monument spot assignment layout");
_Static_assert(offsetof(ObeliskWorkSpot, walkerType) == 4 &&
    offsetof(ObeliskWorkSpot, assignment) == 8 &&
    sizeof(ObeliskWorkSpot) == 0x10,
    "native obelisk work spot layout");
_Static_assert(sizeof(MonumentMenuOption) == 16,
    "native monument menu option value layout");

enum {
    LibraryParts = 25, LibraryPrepared = 2, LibraryComplete = 21,
    LibraryWorkTicks = 100, CaesareumParts = 9,
    CaesareumComplete = 19, AbuSimbelParts = 16,
    AbuSimbelComplete = 56, LighthouseComplete = 9,
    PartKindWorked = 0, PartKindTower = 0, WorkComplete = 1,
     ActionLaborerIdle = 8,
    KeptFromEarlierMission = 0xFFFF, SpotsPerTable = 3,
    TombNeighbours = 6, TombOpensNeighbours = 3, TombDone = 4,
    TombStockFull = 400,
    ProgressComplete = 100, SmallTombParts = 167,
    MediumTombParts = 158, LargeTombParts = 437,
    GrandTombParts = 513, 
      };

/* Complete C translation of Pharaoh.exe 0x004F08C0. */
void MonumentPartCoordinates(
    const BuildingRecord *buildings, int32_t buildingId,
    int32_t step,
    int32_t pyramidStyle, int32_t tilePixelWidth,
    int32_t tilePixelHeight, int32_t viewOrientation,
    const MonumentCoordinateTables *tables, int32_t *x, int32_t *y)
{
    const BuildingRecord *building = &buildings[buildingId];
    int32_t tier, height, index, orientation, rotation, slot;
    if (step < 1) {
        *x = 0;
        *y = 15;
        return;
    }
    tier = (step - 1) / 6;
    height = pyramidStyle == 1 ?
        tables->styleOneHeights[tier + building->pyramidSizeVariant * 6] :
        tier * 90;
    *x = tilePixelWidth + 1;
    *y = -(tilePixelHeight + height);

    if (pyramidStyle == 5) {
        index = building->subtype + building->pyramidSizeVariant * 36;
        orientation = tables->styleFiveOrientations[index * 2];
    } else {
        index = building->subtype + building->pyramidSizeVariant * 144;
        orientation = tables->regularOrientations[index * 2];
    }
    rotation = viewOrientation / 2;
    if (orientation < 4) {
        orientation += rotation;
        if (orientation >= 4) orientation -= 4;
    } else if (orientation < 8) {
        orientation += rotation;
        if (orientation >= 8) orientation -= 4;
    }
    if (orientation < 9) {
        if (building->pyramidWorkRow < building->pyramidTargetLayers) orientation = 8;
        slot = (step - 1) % 6 + orientation * 6;
        if (pyramidStyle == 3) {
            index = slot * 4;
            if (building->originX == 0) {
                *x += tables->styleThreeOffsets[index];
                height = tables->styleThreeOffsets[index + 1];
            } else {
                *x += tables->styleThreeOffsets[index + 2];
                height = tables->styleThreeOffsets[index + 3];
            }
            *y += height;
            *x += 5;
            *y += 8;
            *x += 1;
            *y += 19;
            return;
        }
        index = slot * 2;
        *x += tables->regularOffsets[index];
        *y += tables->regularOffsets[index + 1];
        if (building->originX != 0) {
            *x += tables->mainPartOffsets[orientation * 2];
            *y += tables->mainPartOffsets[orientation * 2 + 1];
        }
    }
    *x += 1;
    *y += 19;
}

/* Complete logical-byte C translation of Pharaoh.exe 0x0040CB40. */
uint8_t MonumentMenuOptionAllowed(
    uint32_t phase, MonumentMenuOption option)
{
    const uint16_t kind = (uint16_t)option.words[0];
    const uint16_t subtype = (uint16_t)(option.words[0] >> 16);
    if (phase == 0u) return 0;
    if (kind == MonumentKindMonument &&
        (subtype == MonumentSphinx || subtype == MonumentMausoleum ||
         subtype == MonumentObelisk || subtype == MonumentSunTemple))
        return 1;
    if (phase == 3u)
        return kind != MonumentKindPyramid &&
            (subtype == MonumentAlexandriaLibrary ||
             subtype == MonumentCaesareum ||
             subtype == MonumentPharosLighthouse);
    if (phase == 2u)
        return kind != MonumentKindPyramid &&
            (subtype == MonumentSmallRoyalTomb ||
             subtype == MonumentMediumRoyalTomb ||
             subtype == MonumentLargeRoyalTomb ||
             subtype == MonumentGrandRoyalTomb);
    if (phase == 4u)
        return kind != MonumentKindPyramid && subtype == MonumentAbuSimbel;
    if (phase == 1u && kind != MonumentKindPyramid) return 0;
    return 1;
}

/* Complete C translation of Pharaoh.exe 0x004F3360. */
int32_t PyramidLevelStageNext(int32_t stage)
{
    ++stage;
    return stage == 3 ? 4 : stage;
}

/* Complete C translation of Pharaoh.exe 0x0041F8B0. */
int32_t LibrarySpotTableVariant(int32_t animationCounter)
{
    return (animationCounter / 2) & 1;
}

/* Complete C translation of Pharaoh.exe 0x0041F8C0. */
void LibrarySpotTableSetVariant(int32_t buildingVariant,
    int32_t *activeVariant, uint32_t destination[888],
    const uint32_t standardSource[888],
    const uint32_t alternateSource[888])
{
    if (buildingVariant != 0 && buildingVariant != 4) {
        *activeVariant = 2;
        memcpy(destination, alternateSource, 888 * sizeof(uint32_t));
    } else {
        *activeVariant = 0;
        memcpy(destination, standardSource, 888 * sizeof(uint32_t));
    }
}

/* Complete C translation of Pharaoh.exe 0x0041FD80. */
void MonumentSpotAttachFigure(
    MonumentSpotAssignment *spot,
    const WalkerRecord *walkers, int32_t walkerId)
{
    spot->walkerId = (int16_t)walkerId;
    if (walkerId != 0)
        spot->actionState = (uint8_t)walkers[walkerId].actionState;
}

/* Body of Pharaoh.exe 0x004E6070 for a known building type. */
void ObeliskCountAssignedForType(int32_t walkerType,
    int32_t *count, int32_t buildingType,
    const ObeliskWorkSpot *smallSpots,
    const ObeliskWorkSpot *largeSpots)
{
    const int32_t smallObelisk = 0xcf;
    const int32_t spotCount = buildingType == smallObelisk ?
        10 : 18;
    const ObeliskWorkSpot *spots =
        buildingType == smallObelisk ? smallSpots : largeSpots;
    int32_t index;
    *count = 0;
    for (index = 0; index < spotCount; ++index) {
        if (spots[index].assignment->walkerId != 0 &&
            spots[index].walkerType == walkerType) {
            ++*count;
        }
    }
}

/* Complete C translation of Pharaoh.exe 0x004E6070. */
void ObeliskCountAssignedWalkers(int32_t walkerType,
    int32_t *count,int32_t buildingId,const BuildingRecord *buildings,
    const ObeliskWorkSpot *smallSpots,const ObeliskWorkSpot *largeSpots)
{
    ObeliskCountAssignedForType(walkerType,count,buildings[buildingId].buildingType,smallSpots,largeSpots);
}

/* Complete C translation of Pharaoh.exe 0x00401AF0. */
uint8_t AbuSimbelEntranceTile(
    const BuildingRecord *buildings, int32_t buildingId,
    int32_t *x, int32_t *y)
{
    const BuildingRecord *root =
        &buildings[buildingId - buildings[buildingId].subtype];
    *x = root->x + 6;
    *y = root->y - 8;
    return 1;
}

/* Complete C translation of Pharaoh.exe 0x0040EB90. */
uint8_t LibraryWorkTile(
    const BuildingRecord *buildings,
    const LibraryEntranceDefinition *definitions,
    int32_t buildingId, int32_t *x, int32_t *y)
{
    const BuildingRecord *building = &buildings[buildingId];
    if (building->monumentStage < 3) {
        const int32_t half =
            definitions[building->subtype].width / 2;
        *x = building->x + half;
        *y = building->y + half;
    } else {
        building = &buildings[buildingId - building->subtype];
        *x = building->x + 3;
        *y = building->y + 11;
    }
    return 1;
}

/* Complete logical-byte translation of Pharaoh.exe 0x004E6AE0. */
uint8_t LighthouseWorkTile(
    const BuildingRecord *buildings,
    int32_t buildingId, int32_t *x, int32_t *y)
{
    *x = buildings[buildingId].x + 2;
    *y = buildings[buildingId].y + 6;
    return 1;
}

/* Complete C translation of Pharaoh.exe 0x00417490. */
uint8_t CaesareumWorkTile(
    const BuildingRecord *buildings,
    int32_t mapViewOrientation, int32_t buildingId,
    int32_t *x, int32_t *y)
{
    const BuildingRecord *root =
        &buildings[buildingId - buildings[buildingId].subtype];
    switch (mapViewOrientation / 2) {
    case 0: *x = root->x + 8;  *y = root->y + 15; break;
    case 1: *x = root->x - 1;  *y = root->y + 8;  break;
    case 2: *x = root->x + 6;  *y = root->y - 1;  break;
    case 3: *x = root->x + 15; *y = root->y + 6;  break;
    }
    return 1;
}

/* Complete C translation of Pharaoh.exe 0x004ECEA0. */


/* Complete full-EAX C translation of Pharaoh.exe 0x004F2720. */
int32_t MonumentFindLayoutPair(
    const BuildingRecord buildings[BuildingRecordCount],
    int32_t buildingId, uint32_t pyramidStyle,
    const MonumentLayoutPair *regularPairs,
    const MonumentLayoutPair *styleFivePairs)
{
    const BuildingRecord *building = &buildings[buildingId];
    const uint32_t variant = building->pyramidSizeVariant;
    const int32_t part = building->subtype;
    const int32_t root = buildingId - part;
    const MonumentLayoutPair *pair = pyramidStyle == 5u ?
        &styleFivePairs[variant * 20u] :
        &regularPairs[variant * 78u];
    while (pair->leftPart >= 0) {
        if (pair->rightPart == part) return root + pair->leftPart;
        if (pair->leftPart == part) return root + pair->rightPart;
        ++pair;
    }
    return -1;
}

/* Complete full-EAX C translation of Pharaoh.exe 0x004F2190. */
int32_t PyramidNextWorkPiece(
    const BuildingRecord buildings[BuildingRecordCount],
    int32_t buildingId, const PyramidWorkSegment segments[6])
{
    const int32_t part = buildings[buildingId].subtype;
    const int32_t root = buildingId - part;
    int32_t index;
    for (index = 0; index < 6; ++index) {
        const PyramidWorkSegment *segment = &segments[index];
        if (part < segment->low || part > segment->high) continue;
        if (part >= segment->low && part <= segment->descendingEnd) {
            if (part == segment->low)
                return root + segment->descendingEnd + 1;
            return buildingId - 1;
        }
        if (part >= segment->ascendingStart && part <= segment->high) {
            if (part == segment->high)
                return root + segment->ascendingStart - 1;
            return buildingId + 1;
        }
        return buildingId + ((part & 1) != 0 ? -2 : 2);
    }
    return buildingId;
}

/* Complete full-EAX C translation of Pharaoh.exe 0x004F27B0. */
int32_t PyramidFindPairedWorkPiece(
    const BuildingRecord buildings[BuildingRecordCount],
    int32_t buildingId, uint32_t pyramidStyle,
    const MonumentLayoutPair *regularPairs,
    const MonumentLayoutPair *styleFivePairs,
    const int32_t *frontierParts, int32_t frontierCount,
    uint8_t *secondSide)
{
    const BuildingRecord *building = &buildings[buildingId];
    const uint32_t variant = building->pyramidSizeVariant;
    const int32_t part = building->subtype;
    const MonumentLayoutPair *pair = pyramidStyle == 5u ?
        &styleFivePairs[variant * 20u] :
        &regularPairs[variant * 78u];
    int32_t target = 0;
    uint8_t side = 0;
    int32_t index;
    *secondSide = 0;
    while (pair->leftPart >= 0) {
        if (part == pair->rightPart) {
            target = pair->leftPart;
            side = 1;
            break;
        }
        if (part == pair->leftPart) {
            target = pair->rightPart;
            side = 0;
            break;
        }
        ++pair;
    }
    if (pair->leftPart < 0) return -1;
    for (index = 0; index < frontierCount; ++index) {
        const int32_t candidate = frontierParts[index];
        if (buildings[candidate].subtype == target) {
            *secondSide = side;
            return candidate;
        }
    }
    return -1;
}

/* Complete full-EAX zero-callee C translation of Pharaoh.exe 0x004F3D70. */


/* Complete one-callee C translation of Pharaoh.exe 0x004F4420. */
int32_t PyramidTileStorageCapacity(
    const BuildingRecord buildings[BuildingRecordCount],
    const int16_t *buildingIdGrid, uint32_t cell, uint32_t pyramidStyle,
    const PyramidSpecialStageTable *regularTables,
    const PyramidSpecialStageTable *styleFiveTables)
{
    const int32_t stage = PyramidEffectiveTileStage(buildings,
        buildingIdGrid, cell, pyramidStyle, regularTables,
        styleFiveTables);
    return stage >= 2 && stage <= 12 ? 50 : 0;
}

/* Complete C translations of Pharaoh.exe 0x004F4A60 and 0x004F4A80. */
void CitySetMonumentBuildingId(
    int32_t *monumentBuildingIds, int32_t buildingId, int32_t slot)
{
    monumentBuildingIds[slot] = buildingId;
}

void CityClearMonumentBuildingId(
    int32_t *monumentBuildingIds, int32_t ignoredBuildingId, int32_t slot)
{
    (void)ignoredBuildingId;
    monumentBuildingIds[slot] = 0;
}

/* Complete zero-callee C translation of Pharaoh.exe 0x004F4AA0. */
int32_t CityFindMonumentSlot(
    const int32_t monumentBuildingIds[3], int32_t buildingId)
{
    for (int32_t slot = 0; slot < 3; ++slot) {
        if (monumentBuildingIds[slot] == buildingId) return slot;
    }
    return -1;
}

static bool AllPartsPrepared(const MonumentStageContext *c, int32_t main)
{
    int32_t id;
    for (id = main; id < main + LibraryParts; ++id)
        if (c->buildings[id].monumentStage < LibraryPrepared) return false;
    return true;
}

void CaesareumWalkerWorkTick(MonumentStageContext *c,
    void *object, int32_t building, int32_t walker, uint8_t done)
{
    (void)object;
    if (c->caesareumParts[c->buildings[building].subtype].kind == PartKindWorked)
        c->caesareumSpotTick(c->userData, building, walker, done);
}

void LibraryWalkerWorkTick(MonumentStageContext *c,
    void *object, int32_t building, int32_t walker, uint8_t done)
{
    BuildingRecord *b = &c->buildings[building];
    WalkerRecord *w = &c->walkers[walker];
    int32_t main = building - b->subtype;
    int32_t id;
    if (AllPartsPrepared(c, main)) {
        c->librarySpotTick(c->userData, building, walker, done); return;
    }
    if (w->type != Laborer || b->monumentStage >= LibraryPrepared) {
        w->actionState = done; return;
    }
    /* 0x0040F0D0 increments the signed WORD counter before its test. */
    if (++w->waitTicks <= LibraryWorkTicks) return;
    w->waitTicks = 0; w->actionState = ActionLaborerIdle; b->monumentStage++;
    c->updateImage(c->userData, object, building);
    main = building - b->subtype;
    if (!AllPartsPrepared(c, main)) return;
    LibraryAdvanceStage(c, object, main);
    for (id = main; id < main + LibraryParts; ++id) {
        int32_t x, y;
        c->getWorkTile(c->userData, object, id, &x, &y);
        c->buildings[id].roadAccessX = (int16_t)x;
        c->buildings[id].roadAccessY = (int16_t)y;
        c->updateImage(c->userData, object, id);
    }
}

void LighthouseWalkerWorkTick(MonumentStageContext *c,
    void *object, int32_t building, int32_t walker, uint8_t done)
{
    (void)object;
    if (c->lighthouseParts[c->buildings[building].subtype].kind == PartKindTower)
        c->lighthouseSpotTick(c->userData, building, walker, done);
}

void LibrarySetCompleted(MonumentStageContext *c,
    void *object, int32_t building)
{
    int32_t id;
    for (id = building; id < building + LibraryParts; ++id) {
        BuildingRecord *part = &c->buildings[id];
        part->monumentStage = LibraryComplete; part->monumentIsRoot = 1;
        part->complexCompletionShown = 1; part->serialNumber = KeptFromEarlierMission;
        c->updateImage(c->userData, object, id);
    }
}

void LighthouseCompleteInstant(MonumentStageContext *c,
    void *object, int32_t building)
{
    BuildingRecord *part = &c->buildings[building];
    part->monumentStage = LighthouseComplete; part->complexProgressFlags = WorkComplete;
    part->monumentIsRoot = 3; part->complexCompletionShown = 1;
    part->serialNumber = KeptFromEarlierMission;
    c->updateImage(c->userData, object, building);
}

void LibraryAdvanceStage(MonumentStageContext *c,
    void *object, int32_t building)
{
    int32_t main = MonumentStageMainPart(c, building);
    int32_t stage = c->buildings[main].monumentStage;
    int32_t id;
    if (stage >= LibraryComplete) return;
    /* 0x0040ECF0 re-reads the subtype for the loop bound after each image. */
    for (id = main; id < MonumentStageMainPart(c, building) +
            LibraryParts; ++id) {
        c->buildings[id].monumentStage = stage + 1;
        c->updateImage(c->userData, object, id);
    }
}

/* Complete one-callee C translation of Pharaoh.exe 0x00542DD0. */
void SunTempleAdvanceStage(MonumentStageContext *c,
    void *object, int32_t building)
{
    BuildingRecord *b = &c->buildings[building];
    if (b->monumentStage >= 13) return;
    ++b->monumentStage;
    if (b->monumentStage == 13) b->complexProgressFlags |= 1;
    c->updateImage(c->userData, object, building);
}

void AbuSimbelAdvanceStage(MonumentStageContext *c,
    void *object, int32_t building)
{
    int32_t main = MonumentStageMainPart(c, building);
    BuildingRecord *b = &c->buildings[main];
    int32_t stage = b->abuSimbelStage, id, part = main;
    const uint8_t *entry;
    if (stage >= AbuSimbelComplete) return;
    entry = c->abuSimbelStageTable + stage * 4;
    if (entry[1] == 0) b->abuSimbelBuiltParts[entry[3] - 1] = entry[0] == 3;
    else {
        static const int8_t offsets[6] = { 0, 14, 11, 13, 15, 12 };
        if (entry[2] <= 5) part = main + offsets[entry[2]];
        c->buildings[part].monumentStage = entry[3];
    }
    for (id = main; id < main + AbuSimbelParts; ++id) {
        c->buildings[id].abuSimbelStage = stage + 1;
        c->updateImage(c->userData, object, id);
    }
}

void CaesareumAdvanceStage(MonumentStageContext *c,
    void *object, int32_t building)
{
    int32_t main = MonumentStageMainPart(c, building), i;
    BuildingRecord *b = &c->buildings[main];
    if (b->monumentStage >= CaesareumComplete) return;
    if (++b->monumentStage == CaesareumComplete) b->complexProgressFlags |= WorkComplete;
    for (i = 0; i < CaesareumParts; ++i)
        c->updateImage(c->userData, object, main + i);
}

void LighthouseAdvanceStage(MonumentStageContext *c,
    void *object, int32_t building)
{
    BuildingRecord *b = &c->buildings[building];
    if (b->monumentStage >= LighthouseComplete) return;
    if (++b->monumentStage == LighthouseComplete) b->complexProgressFlags |= WorkComplete;
    c->updateImage(c->userData, object, building);
}

static void TombAdvanceForType(MonumentStageContext *c, int32_t building)
{
    switch (c->buildings[building].buildingType) {
    case SmallRoyalTomb:
        SmallRoyalTombPartAdvance(c, c->smallTombObject, building);
        break;
    case MediumRoyalTomb:
        MediumRoyalTombPartAdvance(c, c->mediumTombObject, building);
        break;
    case LargeRoyalTomb:
        LargeRoyalTombPartAdvance(c, c->largeTombObject, building);
        break;
    case GrandRoyalTomb:
        GrandRoyalTombPartAdvance(c, c->grandTombObject, building);
        break;
    default:
        break;
    }
}

/* Complete C translation of Pharaoh.exe 0x004223F0: the part's stage is
 * done once no row of its chamber table still has work for that stage. */
void RoyalTombPartCheckStageDone(
    MonumentStageContext *c, int32_t building)
{
    BuildingRecord *b = &c->buildings[building];
    int32_t stage = b->royalTombProgress;
    int32_t table = RoyalTombSpotTable(b->royalTombChamberKind), s;
    if (table >= 0) for (s = 0; s < SpotsPerTable; ++s)
        if (c->tombWorkEntries[table * SpotsPerTable + s].stage == stage &&
            b->royalTombRemainingWork[stage - 1] > 0) return;
    TombAdvanceForType(c, building);
}

/* Shared body of the 25 native table callbacks (0x004233F0 for table 0):
 * the walker keeps its own row while the stage holds, otherwise it takes a
 * free row of its type that still has work for the part's stage. */
void RoyalTombWorkTableTick(MonumentStageContext *c,
    int32_t table, int32_t building, int32_t walker, uint8_t next)
{
    WalkerRecord *w = &c->walkers[walker];
    BuildingRecord *b = &c->buildings[building];
    MonumentWorkEntry *rows = &c->tombWorkEntries[table * SpotsPerTable];
    MonumentWorkEntry *entry = NULL;
    int32_t s, stage = b->royalTombProgress;
    w->isGhost = 1;
    for (s = 0; s < SpotsPerTable; ++s)
        if (rows[s].spot->walkerId == walker) { entry = &rows[s]; break; }
    if (entry != NULL) {
        if (entry->stage != stage) { w->actionState = next; return; }
    } else {
        for (s = 0; s < SpotsPerTable; ++s)
            if (rows[s].spot->walkerId == 0 && rows[s].stage == stage &&
                rows[s].walkerType == (int32_t)w->type &&
                b->royalTombRemainingWork[stage - 1] >= 1) {
                entry = &rows[s]; break;
            }
        if (entry == NULL) { w->actionState = next; return; }
    }
    if (entry->spot->walkerId == 0) {
        MonumentSpotAttachFigure(
            (MonumentSpotAssignment *)(void *)entry->spot,
            c->walkers, walker);
        MonumentSpotStart(entry->spot, 0, c->scripts,
            c->scriptCount, c->random);
    }
    if (--b->royalTombRemainingWork[stage - 1] > 0) return;
    b->monumentWorkerId = 0;
    RoyalTombPartCheckStageDone(c, building);
    w->actionState = next;
}

/* Complete shared C owners for the 25 native royal-tomb work callbacks at
 * 0x004233F0..0x004251F0. Their non-linear descriptor-table order is native. */
#define DEFINE_TOMB_WORK_TICK(suffix, table) \
    void RoyalTombWorkTable##suffix##Tick( \
        MonumentStageContext *c, int32_t building, \
        int32_t walker, uint8_t next) \
    { RoyalTombWorkTableTick(c, table, building, walker, next); }
DEFINE_TOMB_WORK_TICK(00, 0)
DEFINE_TOMB_WORK_TICK(01, 1)
DEFINE_TOMB_WORK_TICK(02, 2)
DEFINE_TOMB_WORK_TICK(12, 12)
DEFINE_TOMB_WORK_TICK(13, 13)
DEFINE_TOMB_WORK_TICK(03, 3)
DEFINE_TOMB_WORK_TICK(04, 4)
DEFINE_TOMB_WORK_TICK(05, 5)
DEFINE_TOMB_WORK_TICK(06, 6)
DEFINE_TOMB_WORK_TICK(14, 14)
DEFINE_TOMB_WORK_TICK(15, 15)
DEFINE_TOMB_WORK_TICK(07, 7)
DEFINE_TOMB_WORK_TICK(08, 8)
DEFINE_TOMB_WORK_TICK(19, 19)
DEFINE_TOMB_WORK_TICK(16, 16)
DEFINE_TOMB_WORK_TICK(20, 20)
DEFINE_TOMB_WORK_TICK(21, 21)
DEFINE_TOMB_WORK_TICK(09, 9)
DEFINE_TOMB_WORK_TICK(10, 10)
DEFINE_TOMB_WORK_TICK(11, 11)
DEFINE_TOMB_WORK_TICK(17, 17)
DEFINE_TOMB_WORK_TICK(18, 18)
DEFINE_TOMB_WORK_TICK(22, 22)
DEFINE_TOMB_WORK_TICK(23, 23)
DEFINE_TOMB_WORK_TICK(24, 24)
#undef DEFINE_TOMB_WORK_TICK

/* Complete C translation of Pharaoh.exe 0x00547E20 (the royal tomb virtual
 * walker work tick; its receiver is unused). */
void RoyalTombWalkerWorkTick(MonumentStageContext *c,
    void *object, int32_t building, int32_t walker, uint8_t next)
{
    int32_t table;
    (void)object;
    table = RoyalTombSpotTable(c->buildings[building].royalTombChamberKind);
    if (table >= 0)
        RoyalTombWorkTableTick(c, table, building, walker, next);
}

/* Complete C translation of Pharaoh.exe 0x00547870. */
void RoyalTombPartAdvanceStage(MonumentStageContext *c,
    void *object, int32_t building, int32_t partCount)
{
    BuildingRecord *b = &c->buildings[building];
    int32_t main = building - b->subtype, i;
    void *tomb;
    TombProgressFunction progress;
    if (b->royalTombProgress < TombDone) {
        b->royalTombProgress++;
        if (b->royalTombProgress == TombOpensNeighbours) {
            for (i = 0; i < TombNeighbours; ++i) {
                int32_t offset = b->royalTombNeighbourOffsets[i];
                if (offset > -1) {
                    c->buildings[main + offset].royalTombProgress++;
                    c->buildings[main + offset].tombCanTakeWorkers = 1;
                }
            }
        }
        if (b->royalTombProgress == TombDone) b->tombCanTakeWorkers = 0;
        for (i = 0; i < partCount; ++i)
            c->updateImage(c->userData, object, main + i);
    }
    if (b->tombCanTakeWorkers != 0 ||
        !c->victoryGoalsReached(c->userData)) return;
    main = building - b->subtype;
    switch (c->buildings[main].buildingType) {
    case SmallRoyalTomb:
        tomb = c->smallTombObject; progress = c->smallTombProgress; break;
    case MediumRoyalTomb:
        tomb = c->mediumTombObject; progress = c->mediumTombProgress; break;
    case LargeRoyalTomb:
        tomb = c->largeTombObject; progress = c->largeTombProgress; break;
    case GrandRoyalTomb:
        tomb = c->grandTombObject; progress = c->grandTombProgress; break;
    default:
        return;
    }
    if (progress(c->userData, tomb, main, 0) == ProgressComplete) {
        c->buildings[main].monumentStage = 1;
        /* The native calls the tomb image update 0x005468D0 directly. */
        c->updateImage(c->userData, tomb, main);
    }
}

void RoyalTombSetCompleted(MonumentStageContext *c,
    void *object, int32_t building)
{
    int32_t main = MonumentStageMainPart(c, building);
    int32_t end = main + c->objectPartCount(c->userData, object), id;
    c->buildings[main].royalTombStock = TombStockFull;
    c->buildings[main].monumentStage = 1;
    for (id = main; id < end; ++id) {
        BuildingRecord *b = &c->buildings[id];
        if (b->royalTombChamberKind != TombChamberGround) b->royalTombProgress = TombDone;
        b->serialNumber = KeptFromEarlierMission;
        b->royalTombCompletionShown = 1;
    }
    for (id = main; id < end; ++id) c->updateImage(c->userData, object, id);
}

void RoyalTombUpdatePartImages(MonumentStageContext *c,
    void *object, int32_t building)
{
    int32_t main = MonumentStageMainPart(c, building);
    int32_t end = main + c->objectChamberCount(c->userData, object), id;
    for (id = main; id < end; ++id) c->updateImage(c->userData, object, id);
}

void SmallRoyalTombPartAdvance(MonumentStageContext *c,
    void *object, int32_t building)
{ RoyalTombPartAdvanceStage(c, object, building, SmallTombParts); }
void MediumRoyalTombPartAdvance(MonumentStageContext *c,
    void *object, int32_t building)
{ RoyalTombPartAdvanceStage(c, object, building, MediumTombParts); }
void LargeRoyalTombPartAdvance(MonumentStageContext *c,
    void *object, int32_t building)
{ RoyalTombPartAdvanceStage(c, object, building, LargeTombParts); }
void GrandRoyalTombPartAdvance(MonumentStageContext *c,
    void *object, int32_t building)
{ RoyalTombPartAdvanceStage(c, object, building, GrandTombParts); }

_Static_assert(offsetof(MonumentWorkSpot, workRemaining) == 0x0c &&
    offsetof(MonumentWorkSpot, walkerId) == 0x12, "native work spot fields");

static const MonumentWorkSpot *SpotOf(const uint8_t *rowPointer)
{
    return (const MonumentWorkSpot *)(const void *)rowPointer;
}

/* Complete C translation of Pharaoh.exe 0x004204D0. */
void SphinxCountAssigned(
    const SphinxAssignment assignments[22], int32_t workerType,
    int32_t *count)
{
    int32_t index;
    *count = 0;
    for (index = 0; index < 22; ++index)
        if (SpotOf(assignments[index].building)->walkerId != 0 &&
            assignments[index].workerType == workerType) ++*count;
}

/* Complete logical-byte translation of Pharaoh.exe 0x00420550. */
uint8_t SphinxHasFreeSpotForType(
    const SphinxAssignment assignments[22],
    int32_t currentMonumentId, int32_t workerType)
{
    int32_t index;
    for (index = 0; index < 22; ++index) {
        const SphinxAssignment *a = &assignments[index];
        if (SpotOf(a->building)->walkerId == 0 &&
            a->monumentId == currentMonumentId &&
            a->workerType == workerType &&
            SpotOf(a->building)->workRemaining > 0) return 1;
    }
    return 0;
}

static uint8_t MonumentHasFreeSpotForType(
    const MonumentWorkAssignment *assignments, int32_t count,
    int32_t currentMonumentId, int32_t workerType)
{
    int32_t index;
    for (index = 0; index < count; ++index) {
        const MonumentWorkAssignment *a = &assignments[index];
        if (SpotOf(a->building)->walkerId == 0 &&
            a->monumentId == currentMonumentId &&
            a->workerType == workerType &&
            SpotOf(a->building)->workRemaining > 0) return 1;
    }
    return 0;
}

/* Complete logical-byte translations of Pharaoh.exe 0x004205B0,
 * 0x00420990, 0x00420CC0, 0x00420FC0 and 0x004212A0. */
uint8_t SunTempleHasFreeSpotForType(
    const MonumentWorkAssignment assignments[13],
    int32_t currentMonumentId, int32_t workerType)
{
    return MonumentHasFreeSpotForType(
        assignments, 13, currentMonumentId, workerType);
}

uint8_t LibraryHasFreeSpotForType(
    const MonumentWorkAssignment assignments[27],
    int32_t currentMonumentId, int32_t workerType)
{
    return MonumentHasFreeSpotForType(
        assignments, 27, currentMonumentId, workerType);
}

uint8_t AbuSimbelHasFreeSpotForType(
    const MonumentWorkAssignment assignments[56],
    int32_t currentMonumentId, int32_t workerType)
{
    return MonumentHasFreeSpotForType(
        assignments, 56, currentMonumentId, workerType);
}

uint8_t CaesareumHasFreeSpotForType(
    const MonumentWorkAssignment assignments[27],
    int32_t currentMonumentId, int32_t workerType)
{
    return MonumentHasFreeSpotForType(
        assignments, 27, currentMonumentId, workerType);
}

uint8_t LighthouseHasFreeSpotForType(
    const MonumentWorkAssignment assignments[15],
    int32_t currentMonumentId, int32_t workerType)
{
    return MonumentHasFreeSpotForType(
        assignments, 15, currentMonumentId, workerType);
}

static int32_t MonumentFindWorkForWalker(
    const MonumentWorkAssignment *assignments, int32_t count,
    int32_t phase, const WalkerRecord *walkers, int32_t buildingId,
    int32_t walkerId)
{
    for (int32_t index = 0; index < count; ++index) {
        const MonumentWorkAssignment *a = &assignments[index];
        const MonumentWorkSpot *spot = SpotOf(a->building);
        if (spot->walkerId != 0 ||
            a->monumentId != phase) continue;
        /* Native reads the actor BYTE only after both descriptor gates. */
        const uint8_t workerType =
            *(const volatile uint8_t *)&walkers[walkerId].type;
        if (a->workerType != workerType) continue;
        if (spot->workRemaining > 0) return buildingId;
    }
    return 0;
}

/* Complete C translations of Pharaoh.exe 0x00420430, 0x00420910,
 * 0x00420C40, 0x00420F50 and 0x00421230. The sun temple, Caesareum and
 * lighthouse read monumentStage of the asked part; the library reads it of
 * the root record (part id minus subtype) and Abu Simbel reads its own
 * abuSimbelStage of the root. The asked part id is returned. */
int32_t SunTempleFindWorkForWalker(
    const MonumentWorkAssignment assignments[13],
    const BuildingRecord *buildings,
    const WalkerRecord *walkers, int32_t buildingId,
    int32_t walkerId)
{
    return MonumentFindWorkForWalker(
        assignments, 13, buildings[buildingId].monumentStage, walkers, buildingId, walkerId);
}

int32_t LibraryFindWorkForWalker(
    const MonumentWorkAssignment assignments[27],
    const BuildingRecord *buildings,
    const WalkerRecord *walkers, int32_t buildingId,
    int32_t walkerId)
{
    return MonumentFindWorkForWalker(
        assignments, 27, buildings[buildingId - buildings[buildingId].subtype].monumentStage, walkers, buildingId, walkerId);
}

int32_t AbuSimbelFindWorkForWalker(
    const MonumentWorkAssignment assignments[56],
    const BuildingRecord *buildings,
    const WalkerRecord *walkers, int32_t buildingId,
    int32_t walkerId)
{
    return MonumentFindWorkForWalker(
        assignments, 56, buildings[buildingId - buildings[buildingId].subtype].abuSimbelStage, walkers, buildingId, walkerId);
}

int32_t CaesareumFindWorkForWalker(
    const MonumentWorkAssignment assignments[27],
    const BuildingRecord *buildings,
    const WalkerRecord *walkers, int32_t buildingId,
    int32_t walkerId)
{
    return MonumentFindWorkForWalker(
        assignments, 27, buildings[buildingId].monumentStage, walkers, buildingId, walkerId);
}

int32_t LighthouseFindWorkForWalker(
    const MonumentWorkAssignment assignments[15],
    const BuildingRecord *buildings,
    const WalkerRecord *walkers, int32_t buildingId,
    int32_t walkerId)
{
    return MonumentFindWorkForWalker(
        assignments, 15, buildings[buildingId].monumentStage, walkers, buildingId, walkerId);
}

static int32_t MonumentFindBuildingForWalker(
    void *object,
    const BuildingRecord buildings[BuildingRecordCount],
    int32_t buildingType, int32_t walkerId,
    MonumentCheckBuildingWork checkWork)
{
    int32_t buildingId;
    for (buildingId = 1; buildingId < BuildingRecordCount;
         ++buildingId) {
        const BuildingRecord *building = &buildings[buildingId];
        if (building->state == BuildingStateInUse && building->buildingType == buildingType &&
            checkWork(object, buildingId, walkerId, 1)) {
            return buildingId;
        }
    }
    return 0;
}

/* Complete typed translations of Pharaoh.exe 0x0040F070, 0x004178E0 and
 * 0x004E6E10. The native x/y arguments are intentionally unused. */
int32_t LibraryFindBuildingForWalker(
    void *object,
    const BuildingRecord buildings[BuildingRecordCount],
    int32_t x, int32_t y, int32_t walkerId,
    MonumentCheckBuildingWork checkWork)
{
    (void)x;
    (void)y;
    return MonumentFindBuildingForWalker(
        object, buildings, AlexandriaLibrary, walkerId, checkWork);
}

int32_t CaesareumFindBuildingForWalker(
    void *object,
    const BuildingRecord buildings[BuildingRecordCount],
    int32_t x, int32_t y, int32_t walkerId,
    MonumentCheckBuildingWork checkWork)
{
    (void)x;
    (void)y;
    return MonumentFindBuildingForWalker(
        object, buildings, Caesareum, walkerId, checkWork);
}

int32_t LighthouseFindBuildingForWalker(
    void *object,
    const BuildingRecord buildings[BuildingRecordCount],
    int32_t x, int32_t y, int32_t walkerId,
    MonumentCheckBuildingWork checkWork)
{
    (void)x;
    (void)y;
    return MonumentFindBuildingForWalker(
        object, buildings, Lighthouse, walkerId, checkWork);
}

/* Complete typed translation of Pharaoh.exe 0x004E5790. */
uint8_t MonumentObjectHasIncomplete(
    void *object,
    const BuildingRecord buildings[BuildingRecordCount],
    int32_t buildingType, int32_t buildingCount,
    MonumentExistingProgress progress)
{
    int32_t buildingId;
    for (buildingId = 1; buildingId < buildingCount; ++buildingId) {
        const BuildingRecord *building = &buildings[buildingId];
        if (building->state == BuildingStateInUse && building->buildingType == buildingType)
            return progress(object, buildingId, 0) < 100;
    }
    return 0;
}

/* Complete logical-byte translation of Pharaoh.exe 0x00547BA0: the native
   writes only AL and its caller 0x005468FD masks the result to a byte. */
uint8_t RoyalTombIsIdle(
    void *object,
    const BuildingRecord buildings[BuildingRecordCount],
    int32_t buildingId, RoyalTombChamberCount chamberCount,
    RoyalTombHasWorker hasWorker)
{
    const int32_t mainId = buildingId - buildings[buildingId].subtype;
    int32_t count;
    int32_t index;
    if (buildings[mainId].royalTombStock > 0) return 0;
    count = chamberCount(object);
    for (index = 0; index < count; ++index) {
        if (hasWorker(object, buildingId + index) != 0) return 0;
    }
    return 1;
}

/* Complete logical-byte translation of Pharaoh.exe 0x004F5770. */
uint8_t MonumentResourceUnavailable(
    const int32_t *availableAmounts, const int32_t *blockedResources,
    int32_t resource, int32_t requiredAmount)
{
    if (requiredAmount <= availableAmounts[resource] &&
        (requiredAmount < 1 || blockedResources[resource] == 0)) return 0;
    return 1;
}

/* Complete logical-byte zero-callee C translation of Pharaoh.exe 0x004EA930. */
uint8_t MonumentResourcesComplete(
    const int32_t *storedAmounts, const int32_t *requiredAmounts)
{
    static const uint8_t resources[15] = {
        Grain, GameMeat, Weapons, Pottery, Beer, Linen, Gems, LuxuryGoods, Wood, Papyrus, PlainStone, Limestone, Granite, Chariots, Sandstone
    };
    uint32_t index;
    for (index = 0; index < 15u; ++index) {
        const uint32_t resource = resources[index];
        if (storedAmounts[resource] < requiredAmounts[resource]) return 0;
    }
    return 1;
}

/* Complete C owner of the native jump thunk at Pharaoh.exe 0x00545FB0,
 * whose sole target is 0x004EA930. */
uint8_t MonumentResourcesCompleteThunk(
    const int32_t *storedAmounts, const int32_t *requiredAmounts)
{
    return MonumentResourcesComplete(
        storedAmounts, requiredAmounts);
}
