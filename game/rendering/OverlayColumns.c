#include "rendering/OverlayColumns.h"
#include "rendering/OverlayIds.h"
#include "core/PercentageScale.h"
#include "building/ModelTypes.h"
#include "building/BuildingTypeIds.h"
#include "building/TypeQueries.h"

#include <string.h>
#include "commerce/ResourceIds.h"
#include "map/OrientationIds.h"
#include "map/EdgeFlags.h"

enum {
    HouseRiskPlague = 0, HouseRiskMalaria = 1, HouseRiskCrime = 2,
    TempleFirst = TempleComplexOsiris,
    TempleLast = TempleComplexBast,
    StyleService = 0,
    StyleRisk = 1,
    StyleWater = 2
};

static const BuildingRecord *Bld(const OverlayColumnContext *c, int32_t id)
{
    return c->buildings + (uint32_t)id;
}

 static void Column(const OverlayColumnContext *c, int32_t height, int32_t x, int32_t y,
    int32_t style)
{
    OverlayColumnDraw(c->column, height, x, y, style);
}
/* 0x00436180, the forwarder the fire, damage, malaria and disease columns call. */
static void ColumnOutlined(const OverlayColumnContext *c, int32_t height, int32_t x,
    int32_t y, int32_t style)
{
    OverlayColumnDrawOutlined(c->column, height, x, y, style);
}
static void Capture(const OverlayColumnContext *c)
{
    *c->activeImage = (int32_t)c->images[*c->tile];
}

/* 0x00435290/0x004353A0: a farm shows the column on its one corner tile of
   the view orientation; temple complexes move it to their part offset. */
static void RiskColumn(const OverlayColumnContext *c, int32_t building, int32_t x,
    int32_t y, int fire)
{
    const BuildingRecord *b = Bld(c, building);
    if (b->prevPartBuildingId != 0) return;
    if (c->isFarm(c->userData, building) != 0) {
        const uint32_t edge = c->edges[*c->tile];
        const int32_t orientation = *c->orientation;
        if (orientation == OrientationTop) { if (edge != (EdgeDrawTile | EdgeOffsetY2)) return; }
        else if (orientation == OrientationRight) { if (edge != (EdgeDrawTile)) return; }
        else if (orientation == OrientationBottom) { if (edge != (EdgeDrawTile | EdgeOffsetX2)) return; }
        else if (orientation == OrientationLeft) { if (edge != (EdgeDrawTile | EdgeOffsetX2 | EdgeOffsetY2)) return; }
    }
    const int32_t height = (fire ? b->fireRisk : b->damageRisk) / 100;
    int32_t pixelX = x, pixelY = y;
    const int32_t type = b->buildingType;
    if (type >= TempleFirst && type <= TempleLast) {
        const int32_t *offset = c->partOffsets[b->industryOrientation >> 1];
        c->tileToPixel(c->userData, b->x + offset[0], b->y + offset[1],
            &pixelX, &pixelY);
    }
    ColumnOutlined(c, height, pixelX, pixelY, StyleRisk);
}
void OverlayDrawFireColumn(const OverlayColumnContext *c, int32_t building,
    int32_t x, int32_t y)
{ RiskColumn(c, building, x, y, 1); }
void OverlayDrawDamageColumn(const OverlayColumnContext *c, int32_t building,
    int32_t x, int32_t y)
{ RiskColumn(c, building, x, y, 0); }

/* House risks: DWORD / 100; crime calls 0x004361A0, the others 0x00436180. */
/* The pinned names of 0x004354B0/0x00435510 are swapped: 0x004354B0 draws the
   plague risk +0xFC for overlay 43 (disease), 0x00435510 the malaria risk +0xE8
   for overlay 48 (call sites 0x0043A699/0x0043A6AE). */
static void HouseRisk(const OverlayColumnContext *c, int32_t building, int32_t x,
    int32_t y, int32_t kind)
{
    Capture(c);
    const BuildingRecord *b = Bld(c, building);
    if (b->houseSize == 0) return;
    if (kind == HouseRiskCrime) Column(c, b->houseCrimeRisk / 100, x, y, StyleRisk);
    else ColumnOutlined(c, (kind == HouseRiskPlague ? b->housePlagueRisk : b->houseMalariaRisk) / 100,
        x, y, StyleRisk);
}
void OverlayDrawMalariaColumn(const OverlayColumnContext *c, int32_t building,
    int32_t x, int32_t y)
{ HouseRisk(c, building, x, y, HouseRiskPlague); }
void OverlayDrawDiseaseColumn(const OverlayColumnContext *c, int32_t building,
    int32_t x, int32_t y)
{ HouseRisk(c, building, x, y, HouseRiskMalaria); }
void OverlayDrawCrimeColumn(const OverlayColumnContext *c, int32_t building,
    int32_t x, int32_t y)
{ HouseRisk(c, building, x, y, HouseRiskCrime); }

/* House service access: unsigned byte / 10. */
void OverlayDrawEntertainmentColumn(const OverlayColumnContext *c,
    int32_t building, int32_t x, int32_t y)
{
    Capture(c);
    const BuildingRecord *b = Bld(c, building);
    if (b->houseSize != 0) Column(c, b->houseEntertainment / 10, x, y, StyleService);
}
void OverlayDrawEducationColumn(const OverlayColumnContext *c,
    int32_t building, int32_t x, int32_t y)
{
    Capture(c);
    const BuildingRecord *b = Bld(c, building);
    if (b->houseSize == 0) return;
    int32_t height;
    switch (b->houseEducationLevel) {
    case 1: height = 2; break;
    case 2: height = 5; break;
    case 3: height = 8; break;
    default: return;
    }
    Column(c, height, x, y, StyleService);
}
#define ACCESS_COLUMN(name, field, style) \
void name(const OverlayColumnContext *c, int32_t building, int32_t x, int32_t y) \
{ Capture(c); { const BuildingRecord *b = Bld(c, building);     if (b->houseSize != 0) Column(c, b->field / 10, x, y, style); } }
ACCESS_COLUMN(OverlayDrawBoothColumn, houseBoothAccess, StyleService)
ACCESS_COLUMN(OverlayDrawBandstandColumn, houseBandstandAccess, StyleService)
ACCESS_COLUMN(OverlayDrawPavilionColumn, housePavilionAccess, StyleService)
ACCESS_COLUMN(OverlayDrawSenetColumn, houseSenetAccess, StyleService)
ACCESS_COLUMN(OverlayDrawZooColumn, houseZooAccess, StyleService)
ACCESS_COLUMN(OverlayDrawWaterColumn, houseWaterService, StyleWater)
ACCESS_COLUMN(OverlayDrawSchoolColumn, houseSchoolAccess, StyleService)
ACCESS_COLUMN(OverlayDrawLibraryColumn, houseLibraryAccess, StyleService)
ACCESS_COLUMN(OverlayDrawDentistColumn, houseDentistAccess, StyleService)
ACCESS_COLUMN(OverlayDrawPhysicianColumn, housePhysicianAccess, StyleService)
ACCESS_COLUMN(OverlayDrawApothecaryColumn, houseApothecaryAccess, StyleService)
ACCESS_COLUMN(OverlayDrawMortuaryColumn, houseMortuaryAccess, StyleService)
ACCESS_COLUMN(OverlayDrawCourthouseColumn, houseCourthouseAccess, StyleService)
#undef ACCESS_COLUMN

/* Food stocks +0x54 of the foods 1..8 the city can produce or import, as a
   percentage of the population +0x1C when the house level eats (0x0070CDF4). */
void OverlayDrawBazaarAccessColumn(const OverlayColumnContext *c,
    int32_t building, int32_t x, int32_t y)
{
    Capture(c);
    const BuildingRecord *b = Bld(c, building);
    if (b->houseSize == 0) return;
    const int32_t level = b->subtype;
    int32_t population = c->houseModels[level].foodTypes;
    if (population != 0) population = b->housePopulation;
    int32_t stock = 0;
    for (int32_t resource = Grain; resource <= GameMeat; ++resource) {
        if (c->canProduce(c->userData, resource) == 0 &&
            c->canImportPotentially(c->userData, resource) == 0) continue;
        stock += b->houseInventory[resource - 1];
    }
    const int32_t percent = population != 0 ?
        ScaleValueToPercent(stock, population).value : 0;
    Column(c, percent / 100, x, y, StyleService);
}
void OverlayDrawReligionColumn(const OverlayColumnContext *c,
    int32_t building, int32_t x, int32_t y)
{
    Capture(c);
    const BuildingRecord *b = Bld(c, building);
    if (b->houseSize != 0) Column(c, b->houseGodCount * 17, x, y, StyleService);
}
/* A separate native procedure that 0x00435D60 calls. */
__declspec(noinline) void OverlayDrawTaxCoins(const OverlayColumnContext *c, int32_t value,
    int32_t x, int32_t y)
{
    if (value >= 200) value = 200;
    const int32_t minimum = value <= 0 ? 0 : 3;
    if (value <= minimum) value = minimum;
    int32_t coins = value / 3;
    x += 15;
    y += 10;
    while (coins > 0) {
        const int32_t image = coins >= 4 ? 3 : coins % 4 - 1;
        (void)ImageDraw(c->column->images, *c->coinImageBase + image, x, y);
        coins -= 4;
        y -= 12;
    }
}
void OverlayDrawTaxIncomeColumn(const OverlayColumnContext *c,
    int32_t building, int32_t x, int32_t y)
{
    Capture(c);
    const BuildingRecord *b = Bld(c, building);
    if (b->houseSize == 0) return;
    Column(c, b->taxCollectorService * 20 / 100, x, y, StyleService);
    OverlayDrawTaxCoins(c, c->houseTaxIncome(c->userData, building), x, y);
}

void OverlayDrawBuildingColumn(const OverlayColumnContext *c, uint32_t overlay,
    int32_t building, int32_t x, int32_t y)
{
    switch (overlay) {
    case OverlayFire: OverlayDrawFireColumn(c, building, x, y); break;
    case OverlayDamage: OverlayDrawDamageColumn(c, building, x, y); break;
    case OverlayCrime: OverlayDrawCrimeColumn(c, building, x, y); break;
    case OverlayDisease: OverlayDrawMalariaColumn(c, building, x, y); break;
    case OverlayMalaria: OverlayDrawDiseaseColumn(c, building, x, y); break;
    case OverlayEntertainment: OverlayDrawEntertainmentColumn(c, building, x, y); break;
    case OverlayEducation: OverlayDrawEducationColumn(c, building, x, y); break;
    case OverlayJuggler: OverlayDrawBoothColumn(c, building, x, y); break;
    case OverlayMusician: OverlayDrawBandstandColumn(c, building, x, y); break;
    case OverlayDancer: OverlayDrawPavilionColumn(c, building, x, y); break;
    case OverlaySenetPlayers: OverlayDrawSenetColumn(c, building, x, y); break;
    case OverlayZookeepers: OverlayDrawZooColumn(c, building, x, y); break;
    case OverlayBazaarAccess: OverlayDrawBazaarAccessColumn(c, building, x, y); break;
    case OverlayReligion: OverlayDrawReligionColumn(c, building, x, y); break;
    case OverlayScribalSchools: OverlayDrawSchoolColumn(c, building, x, y); break;
    case OverlayLibrary: OverlayDrawLibraryColumn(c, building, x, y); break;
    case OverlayWaterCrossings: break; /* 0x0051F780 */
    case OverlayDentist: OverlayDrawDentistColumn(c, building, x, y); break;
    case OverlayWater: OverlayDrawWaterColumn(c, building, x, y); break;
    case OverlayApothecary: OverlayDrawApothecaryColumn(c, building, x, y); break;
    case OverlayPhysician: OverlayDrawPhysicianColumn(c, building, x, y); break;
    case OverlayMortuary: OverlayDrawMortuaryColumn(c, building, x, y); break;
    case OverlayTaxIncome: OverlayDrawTaxIncomeColumn(c, building, x, y); break;
    case OverlayLabor: OverlayCoverageColumnDraw(c->column, building, x, y); break;
    case OverlayProblems: c->statusTop(c->userData, building, x, y); break;
    case OverlayInfectedHousing: c->houseStatus(c->userData, building, x, y); break;
    case OverlayMagistrate: OverlayDrawCourthouseColumn(c, building, x, y); break;
    default: break;
    }
}
