#include "ui/IndustryPanels.h"
#include "commerce/ResourceIds.h"

enum {
    TextDescription = 1, TextProductionIs = 2, TextComplete = 3,
    TextHalted = 4, TextNoWorkers = 5, TextFullStaff = 6,
    TextNoRaw = 11, TextStoredRaw = 12, TextStoredFirst = 13,
    TextStoredSecond = 14, TextStored = 2, FarmBlighted = 11,
    FarmLandIs = 12, FarmFertile = 13, FarmNextHarvest = 14,
    FarmIrrigated = 0, FarmNotIrrigated = 1, FarmNextFloods = 2,
    CampNeedsWorkers = 2, CampSupplying = 3, CampLooking = 4,
    CampOnFarms = 5, CampOnMonuments = 6,
    ArtisansNoWorkers = 2, ArtisansFull = 3, ArtisansNoPaint = 8,
    ArtisansNoClay = 9, ArtisansPaint = 10, ArtisansClay = 11,
    ProductionY = 44, WorkshopProductionY = 40, ProducerStateY = 70,
    WorkshopStateY = 86, DescriptionFromBottom = 113,
    ReedStockY = 54, CattleStockY = 100, WorkshopStockY = 60,
    LocustBlightDays = 5, CattleProgressMax = 400,
    WorkshopProgressMax = 400, RawProgressMax = 200,
    FarmCropFromBottom = 158, FarmIrrigationFromBottom = 143
};

static void Emit(IndustryPanelContext *c,
    enum IndustryCommandKind kind, int32_t group, int32_t text,
    int32_t resource, int32_t value, int32_t x, int32_t y)
{
    IndustryCommand command = { kind, group, text, resource, value, x, y };
    c->emit(c->userData, &command);
}

static int32_t Percentage(int32_t value, int32_t total)
{ return total == 0 ? 0 : value * 100 / total; }

static bool Halted(const IndustryPanelContext *c, int32_t resource)
{ return resource != c->noResource && c->mothballed[resource] != 0u; }

static void ProducerState(IndustryPanelContext *c, int32_t group,
    int32_t stockResource, bool blight, int32_t y)
{
    int32_t text;
    if (c->roadAccess < 1) { Emit(c, IndustryNoRoad, 0, 0, ResourceNone, 0, 0, y); return; }
    if (Halted(c, stockResource)) text = TextHalted;
    else if (blight && c->building->curseDaysLeft >= LocustBlightDays) text = FarmBlighted;
    else if (c->building->numWorkers < 1) text = TextNoWorkers;
    else text = c->workerPercentageText(c->userData, TextFullStaff);
    Emit(c, IndustryText, group, text, ResourceNone, 0, 0, y);
}

static void WorkshopState(IndustryPanelContext *c, int32_t group,
    int32_t haltResource, int32_t noWorkers, int32_t noRaw,
    int32_t noSecondaryRaw, int32_t fullStaff)
{
    int32_t text, y = c->panelY + WorkshopStateY;
    if (c->roadAccess < 1) { Emit(c, IndustryNoRoad, 0, 0, ResourceNone, 0, 0, y); return; }
    if (Halted(c, haltResource)) text = TextHalted;
    else if (c->building->numWorkers < 1) text = noWorkers;
    else if (noRaw >= 0 && c->building->loadsStored < 1) text = noRaw;
    else if (noSecondaryRaw >= 0 && c->building->secondInputStock < 1) text = noSecondaryRaw;
    else text = c->workerPercentageText(c->userData, fullStaff);
    Emit(c, IndustryText, group, text, ResourceNone, 0, 0, y);
}

static void Description(IndustryPanelContext *c, int32_t group)
{
    Emit(c, IndustryDescription, group, TextDescription, ResourceNone, 0, 0,
        c->panelHeightBlocks * c->blockHeight - DescriptionFromBottom + c->panelY);
}

static void Title(IndustryPanelContext *c, int32_t group, int32_t resource)
{ Emit(c, IndustryTitleIcon, group, 0, resource, 0, 0, 0); }

static void Stock(IndustryPanelContext *c, int32_t resource,
    int32_t group, int32_t text, int32_t slot, int32_t y, int32_t amount)
{ Emit(c, IndustryStock, group, text, resource, amount, slot, y); }

static void Production(IndustryPanelContext *c, int32_t group,
    int32_t percent, int32_t y)
{ Emit(c, IndustryProduction, group, TextProductionIs, ResourceNone, percent, 0, y); }

static void DrawFarm(IndustryPanelContext *c,
    const IndustryPanelSpec *s)
{
    Emit(c, IndustrySetHelp, 0, 0, ResourceNone, s->help, 0, 0);
    Title(c, s->group, s->product);
    Production(c, s->group, c->farmGrowthPercent(c->userData), ProductionY);
    Emit(c, IndustryLine, c->farmGroup, FarmLandIs, ResourceNone,
        0, 0, ProductionY);
    Emit(c, IndustryNumber, 0, 0, ResourceNone,
        c->farmFertility(c->userData), 0, ProductionY);
    Emit(c, IndustryLine, c->farmGroup, FarmFertile, ResourceNone,
        0, 0, ProductionY);
    ProducerState(c, s->group, s->product, true, c->panelY + ProducerStateY);
    Emit(c, IndustryInnerPanel, 0, 0, ResourceNone, 0, 0, 0);
    Emit(c, IndustryFarmWorkers, 0, 0, ResourceNone, 0, 0, 0);
    IndustryDrawFarmCrop(c, s->group);
    Description(c, s->group);
}

static void DrawRaw(IndustryPanelContext *c,
    const IndustryPanelSpec *s)
{
    Emit(c, IndustrySetHelp, 0, 0, ResourceNone, s->help, 0, 0);
    Title(c, s->group, s->product);
    if (s->showsStock) Stock(c, s->product, s->group, TextStored,
        0, ProductionY, c->building->loadsStored);
    else Production(c, s->group,
        Percentage(c->building->progress, RawProgressMax), ProductionY);
    ProducerState(c, s->group, s->product, false, c->panelY + ProducerStateY);
    Emit(c, IndustryWorkersPanel, 0, 0, ResourceNone, 0, 0, 0);
    Description(c, s->group);
}

static void DrawWorkshop(IndustryPanelContext *c,
    const IndustryPanelSpec *s)
{
    bool second = s->secondRawResource != c->noResource;
    Emit(c, IndustrySetHelp, 0, 0, ResourceNone, s->help, 0, 0);
    Title(c, s->group, s->product);
    Production(c, s->group,
        Percentage(c->building->progress, WorkshopProgressMax), WorkshopProductionY);
    Stock(c, s->rawResource, s->group,
        second ? TextStoredFirst : TextStoredRaw,
        0, WorkshopStockY, c->building->loadsStored);
    if (second) Stock(c, s->secondRawResource, s->group, TextStoredSecond,
        1, WorkshopStockY, c->building->secondInputStock);
    WorkshopState(c, s->group, s->haltResource, TextNoWorkers,
        TextNoRaw, second ? 12 : -1, TextFullStaff);
    Emit(c, IndustryWorkersPanel, 0, 0, ResourceNone, 0, 0, 0);
}

static void DrawGuild(IndustryPanelContext *c,
    const IndustryPanelSpec *s)
{
    Emit(c, IndustrySetHelp, 0, 0, ResourceNone, s->help, 0, 0);
    Title(c, s->group, s->product);
    WorkshopState(c, s->group, c->noResource, TextNoWorkers,
        s->noRawText, -1, TextFullStaff);
    Emit(c, IndustryWorkersPanel, 0, 0, ResourceNone, 0, 0, 0);
}

void IndustryDrawWorkCamp(IndustryPanelContext *c)
{
    int32_t text, y = c->panelY + 56;
    Emit(c, IndustrySetHelp, 0, 0, ResourceNone, c->workCampHelp, 0, 0);
    Emit(c, IndustryTitle, c->workCampGroup, 0, ResourceNone, 0, 0, 0);
    if (c->roadAccess < 1) Emit(c, IndustryNoRoad, 0, 0, ResourceNone, 0, 0, y);
    else {
        if (c->building->numWorkers < 1) text = CampNeedsWorkers;
        else if (c->building->workerCount == 0) text = CampSupplying;
        else text = CampLooking + (c->building->laborDaysLeft[0] != 0) +
            ((c->building->laborDaysLeft[1] != 0) * (CampOnMonuments - CampLooking));
        Emit(c, IndustryText, c->workCampGroup, text, ResourceNone, 0, 0, y);
    }
    Emit(c, IndustryInnerPanel, 0, 0, ResourceNone, 6, 0, 136);
    Emit(c, IndustryEmployment, 0, 0, ResourceNone, 0, 0, c->panelY + 138);
    Description(c, c->workCampGroup);
}

void IndustryDrawFarmCrop(IndustryPanelContext *c, int32_t group)
{
    int32_t month = c->nextHarvestMonth(c->userData);
    if (month >= 0) {
        int32_t text = FarmNextHarvest;
        if (c->farmOnFloodplain(c->userData)) { text = FarmNextFloods; group = c->farmGroup; }
        Emit(c, IndustryLine, group, text, ResourceNone, 0, 0,
            c->panelHeightBlocks * c->blockHeight - FarmCropFromBottom);
        Emit(c, IndustryLine, c->monthsGroup, month, ResourceNone, 0, 0,
            c->panelHeightBlocks * c->blockHeight - FarmCropFromBottom);
    }
    if (c->buildingIsCropFarm(c->userData))
        Emit(c, IndustryLine, c->farmGroup,
            c->farmHasWater(c->userData) ? FarmIrrigated : FarmNotIrrigated,
            ResourceNone, 0, 0, c->panelHeightBlocks * c->blockHeight - FarmIrrigationFromBottom);
}

#define FARM_FN(name,id) void name(IndustryPanelContext *c){DrawFarm(c,&c->specs[id]);}
#define RAW_FN(name,id) void name(IndustryPanelContext *c){DrawRaw(c,&c->specs[id]);}
#define WORK_FN(name,id) void name(IndustryPanelContext *c){DrawWorkshop(c,&c->specs[id]);}
#define GUILD_FN(name,id) void name(IndustryPanelContext *c){DrawGuild(c,&c->specs[id]);}
FARM_FN(IndustryDrawBarleyFarm,PanelBarleyFarm)
FARM_FN(IndustryDrawGrainFarm,PanelGrainFarm)
FARM_FN(IndustryDrawLettuceFarm,PanelLettuceFarm)
FARM_FN(IndustryDrawFlaxFarm,PanelFlaxFarm)
FARM_FN(IndustryDrawHennaFarm,PanelHennaFarm)
RAW_FN(IndustryDrawStoneQuarry,PanelStoneQuarry)
RAW_FN(IndustryDrawGoldMine,PanelGoldMine)
RAW_FN(IndustryDrawCopperMine,PanelCopperMine)
RAW_FN(IndustryDrawGemstoneMine,PanelGemstoneMine)
RAW_FN(IndustryDrawClayPit,PanelClayPit)
WORK_FN(IndustryDrawBrewery,PanelBrewery)
WORK_FN(IndustryDrawWeaver,PanelWeaver)
WORK_FN(IndustryDrawWeaponsmith,PanelWeaponsmith)
WORK_FN(IndustryDrawCarpentersGuild,PanelCarpentersGuild)
GUILD_FN(IndustryDrawBricklayersGuild,PanelBricklayersGuild)
GUILD_FN(IndustryDrawStonemasonsGuild,PanelStonemasonsGuild)

void IndustryDrawReedGatherer(IndustryPanelContext *c)
{
    Emit(c, IndustrySetHelp, 0, 0, ResourceNone, c->reedHelp, 0, 0);
    Title(c, c->reedGroup, c->reedResource);
    Stock(c, c->reedResource, c->reedGroup, TextStored, 0, ReedStockY,
        c->building->loadsStored);
    ProducerState(c, c->reedGroup, c->reedResource, true, c->panelY + ProducerStateY);
    Emit(c, IndustryWorkersPanel, 0, 0, ResourceNone, 0, 0, 0);
    Description(c, c->reedGroup);
}

void IndustryDrawCattleRanch(IndustryPanelContext *c)
{
    Emit(c, IndustrySetHelp, 0, 0, ResourceNone, c->cattleHelp, 0, 0);
    Title(c, c->cattleGroup, c->cattleProduct);
    Production(c, c->farmGroup,
        Percentage(c->building->progress, CattleProgressMax), ProductionY);
    Stock(c, c->cattleRawResource, c->resourceNamesGroup,
        c->cattleRawResource, 0, CattleStockY, c->building->loadsStored);
    ProducerState(c, c->cattleGroup, c->cattleProduct, true, c->panelY + ProducerStateY);
    Emit(c, IndustryWorkersPanel, 0, 0, ResourceNone, 0, 0, 0);
    Description(c, c->cattleGroup);
}

void IndustryDrawArtisansGuild(IndustryPanelContext *c)
{
    Emit(c, IndustrySetHelp, 0, 0, ResourceNone, c->artisansHelp, 0, 0);
    Title(c, c->artisansGroup, c->noResource);
    Stock(c, c->paintResource, c->artisansGroup, ArtisansPaint,
        0, WorkshopStockY, c->building->loadsStored);
    Stock(c, c->clayResource, c->artisansGroup, ArtisansClay,
        1, WorkshopStockY, c->building->secondInputStock);
    WorkshopState(c, c->artisansGroup, c->noResource, ArtisansNoWorkers,
        ArtisansNoPaint, ArtisansNoClay, ArtisansFull);
    Emit(c, IndustryWorkersPanel, 0, 0, ResourceNone, 0, 0, 0);
}

void IndustryDrawHuntingLodge(IndustryPanelContext *c)
{
    Emit(c, IndustrySetHelp, 0, 0, ResourceNone, c->huntingHelp, 0, 0);
    Title(c, c->huntingGroup, c->noResource);
    Stock(c, c->gameMeatResource, c->huntingGroup, TextStoredFirst,
        0, WorkshopStockY, c->building->loadsStored);
    WorkshopState(c, c->huntingGroup, c->gameMeatResource, TextNoWorkers,
        TextNoRaw, -1, TextFullStaff);
    Emit(c, IndustryWorkersPanel, 0, 0, ResourceNone, 0, 0, 0);
}
