#include "rendering/OverlayTiles.h"
#include "walker/WalkerActionIds.h"
#include "map/TerrainFlags.h"
#include "map/EdgeFlags.h"
#include "assets/ImageGroups.h"
#include "walker/WalkerTypeIds.h"
#include "building/BuildingTypeIds.h"
#include "building/ModelTypes.h"
#include "building/TypeQueries.h"
#include "walker/RecordQueries.h"

#include <stddef.h>
#include <string.h>
#include "building/BuildingStateIds.h"
#include "building/BuildMenuIds.h"
#include "map/OrientationIds.h"
#include "rendering/OverlayIds.h"

/* Native 0x005D0050: the part offsets of footprints 2..6 (4, 9, 16, 25 and 36). */
const TileOffset overlayTileOffsets[90]={
    {30,-15},{0,0},{60,0},{30,15},{60,-30},{30,-15},{90,-15},{0,0},{60,0},
    {120,0},{30,15},{90,15},{60,30},{90,-45},{60,-30},{120,-30},{30,-15},{90,-15},
    {150,-15},{0,0},{60,0},{120,0},{180,0},{30,15},{90,15},{150,15},{60,30},
    {120,30},{90,45},{120,-60},{90,-45},{150,-45},{60,-30},{120,-30},{180,-30},{30,-15},
    {90,-15},{150,-15},{210,-15},{0,0},{60,0},{120,0},{180,0},{240,0},{30,15},
    {90,15},{150,15},{210,15},{60,30},{120,30},{180,30},{90,45},{150,45},{120,60},
    {150,-75},{120,-60},{180,-60},{90,-45},{150,-45},{210,-45},{60,-30},{120,-30},{180,-30},
    {240,-30},{30,-15},{90,-15},{150,-15},{210,-15},{270,-15},{0,0},{60,0},{120,0},
    {180,0},{240,0},{300,0},{30,15},{90,15},{150,15},{210,15},{270,15},{60,30},
    {120,30},{180,30},{240,30},{90,45},{150,45},{210,45},{120,60},{180,60},{150,75}};
/* Native 0x005D267C: the edge kind of each of those parts. */
const int32_t overlayEdgeKinds[90]={
    0,1,2,3,0,1,2,1,3,2,3,3,3,0,1,2,1,3,2,1,3,3,2,3,3,3,3,3,3,0,
    1,2,1,3,2,1,3,3,2,1,3,3,3,2,3,3,3,3,3,3,3,3,3,3,0,1,2,1,3,2,
    1,3,3,2,1,3,3,3,2,1,3,3,3,3,2,1,3,3,3,2,3,3,3,3,3,3,3,3,3,3};
/* Native 0x005D1FF8: the part origin offset by view orientation / 2. */
const int32_t overlayPartOffsets[4][2]={{0,-2},{4,2},{2,4},{-2,0}};
/* Native 0x005D25AC: per overlay the zero-terminated building types shown. */
static const int32_t overlayTypes4[]={SubmenuShrines,FestivalSquare,Oracle,ShrineOsiris,ShrineRa,ShrinePtah,ShrineSeth,ShrineBast,TempleOsiris,TempleRa,TemplePtah,TempleSeth,TempleBast,TempleComplexOsiris,TempleComplexRa,TempleComplexPtah,TempleComplexSeth,TempleComplexBast,Sphinx,BuildingNone};
static const int32_t overlayTypes8[]={Firehouse,BuildingNone};
static const int32_t overlayTypes9[]={ArchitectPost,BuildingNone};
static const int32_t overlayTypes10[]={PoliceStation,Courthouse,FortCharioteers,FortArchers,FortInfantry,Fort,BuildingNone};
static const int32_t overlayTypes11[]={Booth,JugglerSchool,Bandstand,Conservatory,Pavilion,DanceSchool,SenetHouse,FestivalSquare,Zoo,BuildingNone};
static const int32_t overlayTypes12[]={Booth,JugglerSchool,BuildingNone};
static const int32_t overlayTypes13[]={Bandstand,Conservatory,BuildingNone};
static const int32_t overlayTypes14[]={Pavilion,DanceSchool,BuildingNone};
static const int32_t overlayTypes15[]={SenetHouse,BuildingNone};
static const int32_t overlayTypes16[]={Zoo,BuildingNone};
static const int32_t overlayTypes17[]={ScribalSchool,Library,BuildingNone};
static const int32_t overlayTypes18[]={ScribalSchool,BuildingNone};
static const int32_t overlayTypes19[]={Library,BuildingNone};
static const int32_t overlayTypes21[]={Dentist,BuildingNone};
static const int32_t overlayTypes22[]={Physician,BuildingNone};
static const int32_t overlayTypes23[]={Apothecary,BuildingNone};
static const int32_t overlayTypes24[]={Mortuary,BuildingNone};
static const int32_t overlayTypes25[]={TaxCollector,TaxCollectorUp,VillagePalaceUp,TownPalaceUp,CityPalace,BuildingNone};
static const int32_t overlayTypes26[]={Bazaar,BazaarUp,Granary,GranaryUp,StorageYard,StorageYardUp,StorageRoom,BuildingNone};
static const int32_t overlayTypes43[]={Physician,BuildingNone};
static const int32_t overlayTypes45[]={Well,WaterSupply,BuildingNone};
static const int32_t overlayTypes48[]={Apothecary,BuildingNone};
static const int32_t overlayTypes49[]={FortCharioteers,FortArchers,FortInfantry,FortGround,PoliceStation,TriumphalArch,Fort,MudGatehouse,MudTower,BrickTower,Tower,BrickWall,Wall,BrickGatehouse,Gatehouse,MudGatehouseUp,BrickGatehouseUp,GatehouseUp,MilitaryAcademy,MilitaryAcademy2,MilitaryAcademy3,Recruiter,TransportWharf,WarshipWharf,BuildingNone};
static const int32_t overlayTypes50[]={Courthouse,BuildingNone};
const int32_t *const overlayBuildingTypes[52]={
    NULL,NULL,NULL,NULL,overlayTypes4,NULL,
    NULL,NULL,overlayTypes8,overlayTypes9,overlayTypes10,overlayTypes11,
    overlayTypes12,overlayTypes13,overlayTypes14,overlayTypes15,overlayTypes16,overlayTypes17,
    overlayTypes18,overlayTypes19,NULL,overlayTypes21,overlayTypes22,overlayTypes23,
    overlayTypes24,overlayTypes25,overlayTypes26,NULL,NULL,NULL,
    NULL,NULL,NULL,NULL,NULL,NULL,
    NULL,NULL,NULL,NULL,NULL,NULL,
    NULL,overlayTypes43,NULL,overlayTypes45,NULL,NULL,
    overlayTypes48,overlayTypes49,overlayTypes50,NULL};

enum {
    /* Footprint byte bits 0..3: the building size. */
    FootprintSizeMask = 0xfu,
    /* Shipwright boatOrder: order kind in bits 12..15, walker type in 0..11;
       kind 0x1000 builds a boat a wharf needs, 0x2000 a queued order. */
    BoatOrderKindMask = 0xf000u, BoatOrderTypeMask = 0x0fffu,
    BoatOrderKindNeeded = 0x1000u
};

static BuildingRecord *Bld(const OverlayTileContext *c, int32_t id)
{
    return c->buildings + id;
}

static const WalkerRecord *WalkerAt(const OverlayTileContext *c, int32_t id)
{
    return c->walkers + id;
}


static uint32_t Cell(const OverlayTileContext *c) { return c->scan->tile; }
static int32_t GroupBase(const OverlayTileContext *c, int32_t g) { return c->imageGroups[g][1]; }

static void Draw(const OverlayTileContext *c, int32_t image, int32_t x, int32_t y)
{
    c->ops->drawImage(c->ops->userData, image, x, y);
}

static void DrawTop(const OverlayTileContext *c, int32_t image, int32_t x, int32_t y)
{
    c->ops->drawTop(c->ops->userData, image, x, y);
}

/* Native footprint anchor: footprint 0 keeps the tile origin, 1..5 move to the
   building's drawing origin; other values return 0. */
static int FootprintAnchor(const OverlayTileContext *c, uint32_t footprint,
    int32_t *x, int32_t *y)
{
    const CityGroundScan *s = c->scan;

    switch (footprint) {
    case 0: return 1;
    case 1: *x += (int32_t)s->tileX[3] + 1; *y -= (int32_t)s->tileY[3]; return 1;
    case 2: *x += (int32_t)s->tileX[2] + 2; *y -= (int32_t)s->tileY[2]; return 1;
    case 3: *x += (int32_t)s->tileX[1] + 3; *y -= (int32_t)s->tileY[1]; return 1;
    case 4: *x += (int32_t)s->tileX[0] + 4; *y -= (int32_t)s->tileY[0]; return 1;
    case 5:
        *x += (int32_t)s->tileX[0] + (int32_t)s->tileX[3] + 5;
        *y = *y - (int32_t)s->tileY[0] - (int32_t)s->tileY[3];
        return 1;
    default: return 0;
    }
}

/* Map image at the anchored footprint; `always` draws unanchored for 6..15. */
static void DrawMapImage(const OverlayTileContext *c, int32_t x, int32_t y,
    int top, int always)
{
    uint32_t footprint = c->footprints[Cell(c)] & FootprintSizeMask;

    *c->activeImage = c->images[Cell(c)];
    if (!FootprintAnchor(c, footprint, &x, &y) && !always)
        return;
    if (top)
        DrawTop(c, (int32_t)*c->activeImage, x, y);
    else
        Draw(c, (int32_t)*c->activeImage, x, y);
}

static const TileOffset *TileOffsets(const OverlayTileContext *c,
    uint32_t footprint, int32_t *count, TileOffset *single)
{
    static const int32_t counts[6] = {1, 4, 9, 16, 25, 36};

    if (footprint >= 1 && footprint <= 5) {
        *count = counts[footprint];
        return c->sizeOffsets[footprint - 1];
    }
    single->x = 0;
    single->y = 0;
    *count = 1;
    return single;
}

/* Water image of a building tile. `bits` is terrain & 0x2080 in 0x004321A0
   but the full terrain word in 0x00431CE0 and 0x00432320 (native compare). */
static int32_t WaterBuildingImage(const OverlayTileContext *c, uint8_t house,
    uint8_t houseWater, uint32_t highBits, uint32_t compareBits)
{
    int32_t image = GroupBase(c, house != 0 ? ImageGroupWaterServiceHouse : ImageGroupWaterServiceTiles);

    if ((highBits & TerrainFlagWellAccess) == 0 && (house == 0 || houseWater == 0)) {
        if (compareBits == TerrainFlagGroundwater)
            image += 1;
    } else {
        image += 2;
    }
    return image;
}

static int32_t WaterTileImage(const OverlayTileContext *c, uint32_t terrain)
{
    int32_t image = GroupBase(c, ImageGroupWaterServiceTiles);

    if ((terrain & TerrainFlagWellAccess) != 0)
        return image + 2;
    if ((terrain & TerrainMaskGroundwaterWellAccess) == TerrainFlagGroundwater)
        return image + 1;
    return image;
}

static void DrawWaterHouseTiles(OverlayTileContext *c, int32_t x, int32_t y,
    uint32_t highBits, uint32_t compareBits, int top)
{
    int32_t id = c->buildingIds[Cell(c)];
    const BuildingRecord *b = Bld(c, id);
    TileOffset single;
    int32_t count, image;
    const TileOffset *offsets;

    if (b->houseSize != 0 && b->houseWaterService != 0) {
        OverlayDrawBuildingProblems(c, id, x, y, 0);
        return;
    }
    offsets = TileOffsets(c, c->footprints[Cell(c)] & FootprintSizeMask, &count, &single);
    image = WaterBuildingImage(c, b->houseSize, b->houseWaterService, highBits, compareBits);
    for (int32_t i = 0; i < count; ++i) {
        if (top)
            DrawTop(c, image, offsets[i].x + x, offsets[i].y + y);
        else
            Draw(c, image, offsets[i].x + x, offsets[i].y + y);
    }
}

void OverlayDrawWaterGround(OverlayTileContext *c, int32_t x, int32_t y)
{
    uint32_t terrain = c->terrain[Cell(c)];

    if ((terrain & (TerrainMaskObstacle|TerrainFlagRoad|TerrainFlagCanal|TerrainFlagAccessRamp)) != 0) {
        if ((terrain & TerrainFlagBuilding) != 0) {
            *c->activeImage = (uint32_t)GroupBase(c, ImageGroupOverlayFootprints);
            OverlayDrawBuildingProblems(c, c->buildingIds[Cell(c)], x, y, 0);
        } else {
            DrawMapImage(c, x, y, 0, 0);
        }
        return;
    }
    if ((terrain & TerrainFlagMonumentFloor) != 0) {
        DrawWaterHouseTiles(c, x, y, terrain, terrain, 0);
        return;
    }
    if ((terrain & TerrainFlagWall) != 0) {
        *c->activeImage = (uint32_t)((c->random[Cell(c)] & 7) + GroupBase(c, ImageGroupEmptyGround));
    } else if ((terrain & TerrainFlagBuilding) != 0) {
        if (c->ops->showsBuilding(c->ops->userData, c->buildingIds[Cell(c)]) == 0)
            OverlayDrawWaterBuilding(c, x, y, terrain & TerrainMaskGroundwaterWellAccess, 0);
        else
            DrawMapImage(c, x, y, 0, 1);
        return;
    } else {
        *c->activeImage = (uint32_t)WaterTileImage(c, terrain);
    }
    Draw(c, (int32_t)*c->activeImage, x, y);
}

void OverlayDrawWaterBuilding(OverlayTileContext *c, int32_t x, int32_t y,
    uint32_t waterBits, uint8_t top)
{
    DrawWaterHouseTiles(c, x, y, waterBits, waterBits, top != 0);
}

void OverlayDrawWaterTop(OverlayTileContext *c, int32_t x, int32_t y)
{
    uint32_t terrain = c->terrain[Cell(c)];

    if ((terrain & (TerrainMaskObstacle|TerrainFlagRoad|TerrainFlagCanal|TerrainFlagAccessRamp)) != 0) {
        if ((terrain & TerrainFlagBuilding) == 0)
            DrawMapImage(c, x, y, 1, 0);
        return;
    }
    if ((terrain & TerrainFlagBuilding) == 0) {
        *c->activeImage = (uint32_t)WaterTileImage(c, terrain);
        DrawTop(c, (int32_t)*c->activeImage, x, y);
        return;
    }
    DrawWaterHouseTiles(c, x, y, terrain, terrain & TerrainMaskGroundwaterWellAccess, 1);
}

void OverlayDrawIrrigationGround(OverlayTileContext *c, int32_t x, int32_t y)
{
    if ((c->terrain[Cell(c)] & TerrainMaskMonumentRock) == TerrainMaskMonumentRock) {
        uint32_t footprint = c->footprints[Cell(c)] & FootprintSizeMask;
        TileOffset single;
        const TileOffset *offsets;
        int32_t count;

        *c->activeImage = (uint32_t)GroupBase(c, ImageGroupWaterServiceTiles);
        offsets = TileOffsets(c, footprint == 1 || footprint == 2 ? footprint : 0, &count,
            &single);
        for (int32_t i = 0; i < count; ++i)
            Draw(c, (int32_t)*c->activeImage, x + offsets[i].x, offsets[i].y + y);
        return;
    }
    DrawMapImage(c, x, y, 0, 0);
}

static int WalkerIsBusyWorker(const OverlayTileContext *c, const BuildingRecord *b)
{
    int32_t walker = b->walkerId;
    const WalkerRecord *w;

    if (walker == 0)
        return 0;
    w = WalkerAt(c, walker);
    return w->type == DeliveryMan && w->actionState == CartPusherActionWaiting && w->waitReason != 0;
}

static int ListedServiceType(int32_t type)
{
    if (type >= Brewery && type <= Potter)
        return 1;
    switch (type) {
    case SenetHouse: case Mortuary: case ScribalSchool: case Library: case Shipwright: case Jeweler: case CarpentersGuild:
    case BricklayersGuild: case VillagePalaceUp: case TownPalaceUp: case CityPalace: case CattleRanch: case PapyrusMaker: case Brickworks:
    case ChariotMaker: case Zoo: case ArtisansGuild: case LampMaker: case PaintMaker:
        return 1;
    default:
        return 0;
    }
}

/* Returns 1 when the walker/storage checks mark the building (+0xC3), with
   `flags` updated for the ProblemServiceIdle case. */
static int ServiceProblem(OverlayTileContext *c, int32_t *idSlot, BuildingRecord *b,
    uint32_t *flags)
{
    const OverlayTileOperations *o = c->ops;
    int32_t id = *idSlot;
    int32_t type = b->buildingType;

    if (o->isFarm(o->userData, id) != 0 || (type >= StoneQuarry && type <= ClayPit))
        return WalkerIsBusyWorker(c, b);
    if (!ListedServiceType(type))
        return 0;
    if (o->hasSpecialService(o->userData, id) != 0)
        return 0;
    if (WalkerIsBusyWorker(c, b))
        return 1;
    if (b->storedAmount >= 1)
        return 0;
    if (type == Shipwright) {
        uint16_t boat = (uint16_t)b->boatOrder;

        if ((boat & BoatOrderKindMask) == 0) {
            if (o->wharfNeedsBoat(o->userData, idSlot) == 0)
                return 0;
        } else if ((boat & BoatOrderKindMask) == BoatOrderKindNeeded && (boat & BoatOrderTypeMask) == FishingBoat) {
            return 0;
        }
    }
    *flags |= ProblemServiceIdle;
    return 1;
}

void OverlayUpdateBuildingProblems(OverlayTileContext *c, int32_t building)
{
    const OverlayTileOperations *o = c->ops;
    BuildingRecord *b = Bld(c, building);
    uint32_t flags;

    if (b->buildingType == Well) {
        b->problemOverlayFlags = 0;
        return;
    }
    if (building == 0 || b->prevPartBuildingId != 0)
        return;
    flags = 0;
    if (b->damageRisk > 800)
        flags = ProblemCollapseRisk;
    if (b->fireRisk > 800)
        flags |= ProblemFireRisk;
    b->problemOverlayFlags = (int32_t)flags;
    if (b->houseSize == 0) {
        int32_t workers;

        if (ServiceProblem(c, &building, b, &flags)) {
            b->problemOverlayFlags = (int32_t)flags;
            b->problemFlag = 1;
        }
        workers = c->buildingModels[b->buildingType].laborers;
        if (workers == 0)
            return;
        if (o->resourceIsPermitted(o->userData, building) == 0) {
            if (b->laborShare < 1 && o->isFloodplainFarm(o->userData, building) == 0)
                flags |= ProblemNoLaborAccess;
            else if (b->numWorkers == 0)
                flags |= ProblemNoWorkers;
            else if (workers > b->numWorkers)
                flags |= ProblemFewWorkers;
        } else {
            flags |= ProblemResourceRestricted;
        }
        b->problemOverlayFlags = (int32_t)flags;
    } else if (b->state != BuildingStateUnused) {
        int16_t population = b->housePopulation;

        if (population == 0)
            flags |= ProblemEmptyHouse;
        else if (b->housePlagueDistance != 0 && b->housePlagueDistance < 3)
            flags |= ProblemPlagueNearby;
        b->problemOverlayFlags = (int32_t)flags;
        if (b->houseDiseaseState == HouseDiseasePlague) {
            flags |= ProblemPlague;
        } else if (b->houseDiseaseState == HouseDiseaseFrogs) {
            flags |= ProblemFrogs;
        } else if (b->housePlagueRisk > 800) {
            if (population == 0)
                goto finish;
            flags |= ProblemPlagueRisk;
        }
        b->problemOverlayFlags = (int32_t)flags;
        if (population == 0)
            goto finish;
        if (b->houseCrimeRisk > 800)
            flags |= ProblemCrimeRisk;
        b->problemOverlayFlags = (int32_t)flags;
        o->updateEvolveText(o->userData, building);
        b = Bld(c, building);
        if (b->houseEvolveText <= 0x1d || b->houseEvolveText == 0x48 || b->houseEvolveText == 0x46)
            flags |= ProblemHouseNeeds;
        b->problemOverlayFlags = (int32_t)flags;
    }
finish:
    if (b->problemOverlayFlags != 0 && b->problemFlag == 0)
        b->problemFlag = 1;
}

static int32_t RootFlags(const OverlayTileContext *c, int32_t building)
{
    int32_t root = BuildingFollowLink(
        c->buildings, building);

    return Bld(c, root)->problemOverlayFlags;
}

static int32_t EdgeKindStart(uint32_t footprint)
{
    static const int32_t starts[6] = {0, 0, 4, 13, 29, 54};
    return starts[footprint];
}

static void DrawProblemEdges(OverlayTileContext *c, int32_t building, uint32_t footprint,
    int32_t x, int32_t y, int32_t variant)
{
    const BuildingRecord *houseRecord = Bld(c, building);
    int32_t count;
    TileOffset single;
    const TileOffset *offsets = TileOffsets(c, footprint, &count, &single);
    const int32_t *kinds = c->edgeKinds + EdgeKindStart(footprint);

    if (*c->overlay == OverlayProblems) {
        int32_t root = BuildingFollowLink(
            c->buildings, building);
        int32_t flagged;

        if (footprint <= 2) {
            houseRecord = Bld(c, root);
            flagged = houseRecord->problemOverlayFlags != 0;
        } else {
            flagged = Bld(c, building)->problemOverlayFlags != 0;
        }
        if (flagged) {
            DrawMapImage(c, x, y, 0, 0);
            return;
        }
    }
    for (int32_t i = 0; i < count; ++i) {
        *c->activeImage = (uint32_t)(GroupBase(c, ImageGroupOverlayFootprints) + kinds[i] + variant);
        if (houseRecord->houseSize != 0)
            *c->activeImage += 4;
        Draw(c, (int32_t)*c->activeImage, offsets[i].x + x, offsets[i].y + y);
    }
}

static int32_t ComplexEdgeKind(int32_t orientation, int32_t row, int32_t column,
    int32_t rows, int32_t columns)
{
    if (orientation == OrientationTop) {
        if (row == 0)
            return column == 0 ? 0 : (column > 0 ? 1 : 3);
        return row > 0 && column == 0 ? 2 : 3;
    }
    if (orientation == OrientationRight) {
        if (row == rows - 1) {
            if (column == 0)
                return 0;
            if (column > 0)
                return 2;
        }
        return row > 0 && column == 0 ? 1 : 3;
    }
    if (orientation == OrientationBottom) {
        if (row == rows - 1) {
            if (column == columns - 1)
                return 0;
            if (column >= 0)
                return 1;
        }
        return row >= 0 && column == columns - 1 ? 2 : 3;
    }
    if (row == 0) {
        if (column == columns - 1)
            return 0;
        if (column >= 0)
            return 2;
        return 3;
    }
    if (row < 0)
        return 3;
    return column == columns - 1 ? 1 : 3;
}

static void DrawComplexEdges(OverlayTileContext *c, const BuildingRecord *b)
{
    uint8_t orientation = b->industryOrientation;
    int32_t rows, columns, step;
    int32_t baseX = b->x + c->partOffsets[orientation >> 1][0];
    int32_t baseY = b->y + c->partOffsets[orientation >> 1][1];

    switch (orientation) {
    case OrientationTop: rows = 13; columns = 7; step = 1; break;
    case OrientationRight: rows = 7; columns = 13; step = 5; break;
    case OrientationBottom: rows = 13; columns = 7; step = 5; break;
    case OrientationLeft: rows = 7; columns = 13; step = 1; break;
    default: return;
    }
    for (int32_t row = 0; row < rows; ++row) {
        for (int32_t column = 0; column < columns; ++column) {
            int32_t kind = ComplexEdgeKind(*c->viewOrientation, row, column, rows, columns);
            int32_t px, py;

            c->ops->tileToPixel(c->ops->userData, row * step + baseX,
                column * step + baseY, &px, &py);
            *c->activeImage = (uint32_t)(GroupBase(c, ImageGroupOverlayFootprints) + kind);
            Draw(c, (int32_t)*c->activeImage, px, py);
        }
    }
}

void OverlayDrawBuildingProblems(OverlayTileContext *c, int32_t building,
    int32_t x, int32_t y, int32_t variant)
{
    const BuildingRecord *b;
    int32_t root, type, flagged;
    uint32_t footprint;

    if (building == 0)
        return;
    if (*c->overlay == OverlayProblems)
        OverlayUpdateBuildingProblems(c, building);
    root = BuildingFollowLink(
        c->buildings, building);
    flagged = Bld(c, root)->problemOverlayFlags != 0 && *c->overlay == OverlayProblems;
    if (c->ops->showsBuilding(c->ops->userData, root) != 0)
        goto mapImage;
    b = Bld(c, building);
    type = b->buildingType;
    if (type == FestivalSquare || flagged)
        goto mapImage;
    footprint = c->footprints[Cell(c)] & FootprintSizeMask;
    if ((type == Booth || type == Bandstand || type == Pavilion) && (c->terrain[Cell(c)] & (TerrainFlagGarden|TerrainFlagRoad)) != 0) {
        DrawMapImage(c, x, y, 0, 1);
        return;
    }
    if (type == StorageYard) {
        const int32_t *kinds = c->edgeKinds + 4;

        if (*c->viewOrientation == OrientationTop) {
            x -= 60;
            y += 30;
        } else if (*c->viewOrientation == OrientationBottom) {
            x -= 60;
            y -= 30;
        } else if (*c->viewOrientation == OrientationLeft) {
            x -= 120;
        }
        for (int32_t i = 0; i < 9; ++i) {
            *c->activeImage = (uint32_t)(GroupBase(c, ImageGroupOverlayFootprints) + kinds[i]);
            if (b->houseSize != 0)
                *c->activeImage += 4;
            Draw(c, (int32_t)*c->activeImage, x + c->sizeOffsets[1][i].x,
                c->sizeOffsets[1][i].y + y);
        }
        return;
    }
    if (type == StorageRoom)
        return;
    if (type >= TempleComplexOsiris && type <= TempleComplexBast) {
        if (b->prevPartBuildingId == 0)
            DrawComplexEdges(c, b);
        return;
    }
    if (footprint != 0) {
        if (footprint <= 5)
            DrawProblemEdges(c, building, footprint, x, y, variant);
        return;
    }
    if (b->houseSize == 0) {
        if (*c->overlay == OverlayProblems && RootFlags(c, building) != 0) {
            *c->activeImage = c->images[Cell(c)];
            Draw(c, (int32_t)*c->activeImage, x, y);
            return;
        }
        *c->activeImage = (uint32_t)(GroupBase(c, ImageGroupOverlayFootprints) + variant);
    } else if (*c->overlay == OverlayProblems && b->problemFlag != 0) {
        *c->activeImage = c->images[Cell(c)] + (uint32_t)variant;
    } else {
        *c->activeImage = (uint32_t)(GroupBase(c, ImageGroupOverlayFootprints) + 4 + variant);
    }
    Draw(c, (int32_t)*c->activeImage, x, y);
    return;
mapImage:
    DrawMapImage(c, x, y, 0, 1);
}

void OverlayDrawDesirability(OverlayTileContext *c, int32_t x, int32_t y,
    uint8_t top)
{
    uint32_t terrain = c->terrain[Cell(c)];
    int32_t value = c->desirability[Cell(c)];
    /* Native selects the forwarder 0x004339A0 or 0x00433980. */
    void (*paint)(OverlayTileContext *, int32_t, int32_t, int32_t) =
        top != 0 ? OverlayDrawTopForward
                 : OverlayDrawImageForward;

    if ((terrain & (TerrainMaskObstacle|TerrainFlagRoad|TerrainFlagCanal|TerrainFlagAccessRamp)) == 0 || (terrain & TerrainFlagBuilding) != 0) {
        int32_t group = ImageGroupDesirabilityTiles, level = 0, id;

        if ((terrain & TerrainFlagWall) != 0) {
            *c->activeImage = (uint32_t)((c->random[Cell(c)] & 7) + GroupBase(c, ImageGroupEmptyGround));
            paint(c, (int32_t)*c->activeImage, x, y);
            return;
        }
        if ((terrain & (TerrainFlagBuilding|TerrainFlagGarden)) == 0 && value == 0) {
            *c->activeImage = c->images[Cell(c)];
            paint(c, (int32_t)*c->activeImage, x, y);
            return;
        }
        id = c->buildingIds[Cell(c)];
        if (id != 0 && Bld(c, id)->houseSize != 0)
            group = ImageGroupDesirabilityHouse;
        if (value > -11)
            level = value < 70 ? value / 10 + 2 : 9;
        paint(c, GroupBase(c, group) + level, x, y);
    } else if ((c->edges[Cell(c)] & EdgeDrawTile) != 0) {
        DrawMapImage(c, x, y, top != 0, 0);
    }
}

void OverlayDrawImageForward(OverlayTileContext *c, int32_t image,
    int32_t x, int32_t y)
{
    Draw(c, image, x, y);
}

void OverlayDrawTopForward(OverlayTileContext *c, int32_t image,
    int32_t x, int32_t y)
{
    DrawTop(c, image, x, y);
}

void OverlayDrawDesirabilityTop(OverlayTileContext *c, int32_t x, int32_t y)
{
    OverlayDrawDesirability(c, x, y, 1);
}

/* 0x00434AA0 */
void OverlayDrawGoodsGround(OverlayTileContext *c, int32_t x, int32_t y,
    int32_t resource, int32_t houseResource)
{
    const uint32_t terrain = c->terrain[Cell(c)];
    const int32_t id = c->buildingIds[Cell(c)];
    const BuildingRecord *b = Bld(c, id);
    double amount;
    int32_t level;

    if ((terrain & (TerrainMaskObstacle|TerrainFlagRoad|TerrainFlagAccessRamp)) != 0 && (terrain & TerrainFlagBuilding) == 0) {
        if ((c->edges[Cell(c)] & EdgeDrawTile) != 0)
            DrawMapImage(c, x, y, 0, 0);
        return;
    }
    if ((terrain & TerrainMaskCanalWall) != 0) {
        *c->activeImage = (uint32_t)((c->random[Cell(c)] & 7) + GroupBase(c, ImageGroupEmptyGround));
        Draw(c, (int32_t)*c->activeImage, x, y);
        return;
    }
    if ((terrain & TerrainFlagBuilding) == 0) {
        *c->activeImage = c->images[Cell(c)];
        Draw(c, (int32_t)*c->activeImage, x, y);
        return;
    }
    switch (b->buildingType) {
    case Bazaar:
    case BazaarUp:
        amount = (double)b->resourceStock[houseResource];
        break;
    case Granary:
    case GranaryUp:
        amount = (double)b->resourceStock[resource];
        break;
    case StorageYard:
    case StorageYardUp:
        amount = (double)c->ops->storageAmount(c->ops->userData, id, resource);
        break;
    case StorageRoom:
        amount = (double)c->ops->storageAmount(c->ops->userData,
            BuildingFollowLink(c->buildings, id), resource);
        break;
    default:
        if (b->houseSize == 0) {
            level = 0;
            goto drawLevel;
        }
        amount = (double)b->houseInventory[houseResource] * 4.0;
        break;
    }
    /* Native float constants 0x0056F558 and 0x0056F554; ftol truncation. */
    level = 4 - (int32_t)(amount * (double)0.0003125f * -9.0);
    if (level > 9)
        level = 9;
drawLevel:
    *c->activeImage = (uint32_t)(GroupBase(c, ImageGroupOverlayLevelShades) + level);
    Draw(c, (int32_t)*c->activeImage, x, y);
}

static int32_t FertilityLevel(uint8_t value)
{
    return value < 90 ? value / 10 + 1 : 9;
}

static void DrawFertility(OverlayTileContext *c, int32_t x, int32_t y, int top)
{
    const uint8_t value = c->fertility[Cell(c)];
    const uint32_t terrain = c->terrain[Cell(c)];

    if (value != 0) {
        *c->activeImage = (uint32_t)(GroupBase(c, ImageGroupOverlayLevelShades) + FertilityLevel(value));
    } else if ((terrain & (TerrainMaskObstacle|TerrainFlagRoad|TerrainFlagAccessRamp)) == 0 || (terrain & TerrainFlagBuilding) != 0) {
        *c->activeImage = c->images[Cell(c)];
    } else {
        if ((c->edges[Cell(c)] & EdgeDrawTile) != 0)
            DrawMapImage(c, x, y, top, 0);
        return;
    }
    if (top)
        DrawTop(c, (int32_t)*c->activeImage, x, y);
    else
        Draw(c, (int32_t)*c->activeImage, x, y);
}

/* 0x00434E10 */
void OverlayDrawFertilityGround(OverlayTileContext *c, int32_t x, int32_t y)
{
    DrawFertility(c, x, y, 0);
}

/* 0x00435050 */
void OverlayDrawFertilityTop(OverlayTileContext *c, int32_t x, int32_t y)
{
    DrawFertility(c, x, y, 1);
}

/* 0x00435E70: the icons belong to the linked building for types 0x41..0x45
   only on their anchored edge tile; that case requires a non-zero footprint. */
void OverlayDrawBuildingStatusTop(OverlayTileContext *c, int32_t building,
    int32_t x, int32_t y)
{
    const int32_t linked = BuildingFollowLink(c->buildings, building);
    const BuildingRecord *b = Bld(c, building);
    int32_t footprint, owner = building, iconX, iconY;

    if (Bld(c, linked)->problemOverlayFlags == 0)
        return;
    /* The native reads the footprint (0x00B285CC) only past this check. */
    footprint = (int32_t)(c->footprints[Cell(c)] & FootprintSizeMask);
    DrawMapImage(c, x, y, 1, 0);
    if (b->houseSize == 0) {
        if (b->buildingType == Granary) {
            c->ops->drawStorageGoods(c->ops->userData, building, (int32_t)Cell(c), x, y);
        } else if (c->ops->isFarm(c->ops->userData, building) != 0) {
            if ((c->edges[Cell(c)] & EdgeDrawTile) != 0)
                c->ops->drawFarmCrops(c->ops->userData, building,
                    (int32_t)c->scan->tileX[2] + x + 2, y - (int32_t)c->scan->tileY[2], 1);
        } else {
            const int16_t type = Bld(c, linked)->buildingType;
            if (type >= TempleComplexOsiris && type <= TempleComplexBast) {
                if (footprint == 0 || (c->edges[Cell(c)] & EdgeDrawTile) == 0)
                    return;
                owner = linked;
            }
        }
    }
    iconX = (int32_t)c->scan->tileX[3] * footprint + x + 18;
    iconY = (int32_t)c->scan->tileY[3] * footprint + y - 2;
    for (int32_t i = 0; i < ProblemFlagCount; ++i) {
        if ((Bld(c, owner)->problemOverlayFlags & (1 << i)) != 0) {
            Draw(c, GroupBase(c, ImageGroupOverlayStatusIcons) + (i == ProblemNoLaborAccessBit ? ProblemNoWorkersBit : i), iconX, iconY);
            iconY -= 14;
        }
    }
}
