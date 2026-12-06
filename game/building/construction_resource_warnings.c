#include "pharaoh/building/construction_resource_warnings.h"
#include <string.h>
#include "pharaoh/ui/warning_ids.h"

typedef enum ResourceType {
    ResourceNone = 0,
    ResourceGrain = 1,
    ResourceMeat = 2,
    ResourceLettuce = 3,
    ResourceChickpeas = 4,
    ResourcePomegranates = 5,
    ResourceFigs = 6,
    ResourceFish = 7,
    ResourceGamemeat = 8,
    ResourceStraw = 9,
    ResourceWeapons = 10,
    ResourceClay = 11,
    ResourceBricks = 12,
    ResourcePottery = 13,
    ResourceBarley = 14,
    ResourceBeer = 15,
    ResourceFlax = 16,
    ResourceLinen = 17,
    ResourceGems = 18,
    ResourceLuxuryGoods = 19,
    ResourceTimber = 20,
    ResourceGold = 21,
    ResourceReeds = 22,
    ResourcePapyrus = 23,
    ResourceStone = 24,
    ResourceLimestone = 25,
    ResourceGranite = 26,
    ResourceUnused = 27,
    ResourceChariots = 28,
    ResourceCopper = 29,
    ResourceSandstone = 30,
    ResourceOil = 31,
    ResourceHenna = 32,
    ResourcePaint = 33,
    ResourceLamps = 34,
    ResourceMarble = 35,
    ResourceDeben = 36,
    ResourceTroops = 37,
    ResourceMin = 1,
    ResourceMax = 36,
    ResourceMinFood = 1,
    ResourceMaxFood = 9,
} ResourceType;

enum {
    BuildingAlexandriaLibrary = 225,
    BuildingArtisansGuild = 231,
    BuildingBrewery = 110,
    BuildingBrickworks = 204,
    BuildingCaesareum = 227,
    BuildingCarpentersGuild = 177,
    BuildingCattleRanch = 194,
    BuildingJeweler = 113,
    BuildingLampMaker = 232,
    BuildingLibrary = 53,
    BuildingLighthouse = 228,
    BuildingMausoleum = 222,
    BuildingMortuary = 47,
    BuildingPaintMaker = 233,
    BuildingPapyrusMaker = 203,
    BuildingPotter = 114,
    BuildingPyramid = 183,
    BuildingScribalSchool = 51,
    BuildingSenetHouse = 32,
    BuildingSunTemple = 213,
    BuildingWeaver = 111,
    BuildingZoo = 226,
    TradeStatusImport = 1,
    TradeStatusImportAsNeeded = 3,
};

/* Typed relative views of the native 49D8-byte player record. Keep the
 * shared opaque player header/staged changes intact. Native loads prove
 * signed DWORD stocks at48F0 and WORD trade states at2826; memcpy avoids
 * imposing a second incompatible C struct type on the same saved bytes. */
_Static_assert(sizeof(PharaohScenarioPlayerRuntime)==0x49d8,"native player stride");
static int32_t stored(const PharaohScenarioPlayerRuntime *player,int32_t resource)
{
    int32_t value;
    memcpy(&value,(const uint8_t *)player+0x48f0+(uint32_t)resource*4u,sizeof(value));
    return value;
}
static int16_t trade_status(const PharaohScenarioPlayerRuntime *player,int32_t resource)
{
    int16_t value;
    memcpy(&value,(const uint8_t *)player+0x2826+(uint32_t)resource*2u,sizeof(value));
    return value;
}
static uint32_t can_import(const PharaohConstructionResourceWarnings *c,int32_t resource)
{
    const PharaohScenarioPlayerRuntime *player=&c->supply->players[*c->supply->current_player];
    return pharaoh_empire_can_import_resource(c->supply->cities,c->supply->route_limits,resource,
        player->ra_trade_bonus_months,player->ra_trade_penalty_months,player->ra_trade_minor_penalty_months);
}
static uint32_t can_import_potentially(const PharaohConstructionResourceWarnings *c,int32_t resource)
{
    const PharaohScenarioPlayerRuntime *player=&c->supply->players[*c->supply->current_player];
    return pharaoh_empire_can_import_resource_potentially(c->supply->cities,c->supply->route_limits,resource,
        player->ra_trade_bonus_months,player->ra_trade_penalty_months,player->ra_trade_minor_penalty_months);
}
enum ConstructionResourceMessage {
    SenetWarningBeerImportDisabled = 191,
    SenetWarningBeerRouteUnavailable = 192,
    PapyrusWarningImportDisabled = 193,
    PapyrusWarningRouteUnavailable = 194,
    LampWarningPotteryImportDisabled = 257,
    LampWarningPotteryRouteUnavailable = 258,
    LampWarningOilImportDisabled = 259,
    LampWarningOilRouteUnavailable = 260,
};

typedef struct ResourceProductionWarning {
    int32_t expectedTool;
    int32_t alternateTool;
    ResourceType industryInput;
    ResourceType storedProduct;
    ResourceType storedInput;
    ResourceType locallyProducedInput;
    ResourceType importedInput;
    int32_t missingInputMessage;
    int32_t localProducerMessage;
    int32_t importDisabledMessage;
    int32_t noTradeRouteMessage;
} ResourceProductionWarning;

typedef struct RequiredInputWarning {
    ResourceType activeIndustry;
    ResourceType storedResource;
    ResourceType locallyProducedResource;
    ResourceType importedResource;
    int32_t missingMessage;
    int32_t localProducerMessage;
    int32_t dedicatedNoRouteMessage;
    int32_t dedicatedImportDisabledMessage;
} RequiredInputWarning;

static void ShowConstructionWarning(const PharaohConstructionResourceWarnings *c,int32_t message)
{
    pharaoh_city_warning_post(c->warnings,message);
}

static bool ResourceImportEnabled(const PharaohScenarioPlayerRuntime *player, ResourceType resource)
{
    int16_t status = trade_status(player,resource);
    return status == TradeStatusImport || status == TradeStatusImportAsNeeded;
}

static bool RequiredInputAvailable(const PharaohConstructionResourceWarnings *c,const PharaohScenarioPlayerRuntime *player, const RequiredInputWarning *input)
{
    return c->industry_active[input->activeIndustry] > 0 ||
           stored(player,input->storedResource) > 0;
}

static void WarnDedicatedInput(const PharaohConstructionResourceWarnings *c,const PharaohScenarioPlayerRuntime *player, const RequiredInputWarning *input)
{
    if (input->locallyProducedResource != ResourceNone &&
        pharaoh_empire_can_produce_resource(c->supply,input->locallyProducedResource)) {
        ShowConstructionWarning(c,input->localProducerMessage);
    } else if (!can_import(c,input->importedResource)) {
        ShowConstructionWarning(c,input->dedicatedNoRouteMessage);
    } else if (!ResourceImportEnabled(player, input->importedResource)) {
        ShowConstructionWarning(c,input->dedicatedImportDisabledMessage);
    }
}

static void WarnGenericInput(const PharaohConstructionResourceWarnings *c,const PharaohScenarioPlayerRuntime *player, const RequiredInputWarning *input)
{
    if (input->locallyProducedResource != ResourceNone &&
        pharaoh_empire_can_produce_resource(c->supply,input->locallyProducedResource)) {
        ShowConstructionWarning(c,input->localProducerMessage);
    } else if (!can_import(c,input->importedResource)) {
        ShowConstructionWarning(c,WarningSetUpTradeRouteImport);
    } else if (!ResourceImportEnabled(player, input->importedResource)) {
        ShowConstructionWarning(c,WarningInstructOverseerCommerceImport);
    }
}

static void CheckTwoRequiredInputs(const PharaohConstructionResourceWarnings *c,const PharaohScenarioPlayerRuntime *player,
                                   const RequiredInputWarning *first,
                                   const RequiredInputWarning *second,
                                   int32_t bothMissingMessage)
{
    bool firstAvailable = RequiredInputAvailable(c,player, first);
    bool secondAvailable = RequiredInputAvailable(c,player, second);

    if (firstAvailable && secondAvailable) {
        return;
    }
    if (!firstAvailable && !secondAvailable) {
        ShowConstructionWarning(c,bothMissingMessage);
        WarnDedicatedInput(c,player, first);
        WarnDedicatedInput(c,player, second);
    } else if (!firstAvailable) {
        ShowConstructionWarning(c,first->missingMessage);
        WarnGenericInput(c,player, first);
    } else {
        ShowConstructionWarning(c,second->missingMessage);
        WarnGenericInput(c,player, second);
    }
}

static void ConstructionWarningCheckResource(const PharaohConstructionResourceWarnings *c,int32_t tool, const ResourceProductionWarning *rule)
{
    const PharaohScenarioPlayerRuntime *player;

    if ((*c->editor_active) == 1 ||
        (tool != rule->expectedTool && tool != rule->alternateTool) ||
        c->industry_active[rule->industryInput] > 0) {
        return;
    }

    player = (&c->supply->players[*c->supply->current_player]);
    if (stored(player,rule->storedProduct) > 0 ||
        (rule->storedInput != ResourceNone && stored(player,rule->storedInput) > 0)) {
        return;
    }

    ShowConstructionWarning(c,rule->missingInputMessage);
    if (pharaoh_empire_can_produce_resource(c->supply,rule->locallyProducedInput)) {
        ShowConstructionWarning(c,rule->localProducerMessage);
    } else if (!can_import(c,rule->importedInput)) {
        ShowConstructionWarning(c,rule->noTradeRouteMessage);
    } else if (!ResourceImportEnabled(player, rule->importedInput)) {
        ShowConstructionWarning(c,rule->importDisabledMessage);
    }
}

/* Complete typed reuse, native004E33A0. */
void pharaoh_construction_warning_brewery(const PharaohConstructionResourceWarnings *c,int32_t tool)
{
    static const ResourceProductionWarning rule = {
        BuildingBrewery, BuildingBrewery, ResourceBarley, ResourceBeer, ResourceBarley,
        ResourceBarley, ResourceBarley, WarningBuildingNeedsBarley, WarningBuildBarleyFarm,
        WarningInstructOverseerCommerceImport, WarningSetUpTradeRouteImport,
    };
    ConstructionWarningCheckResource(c,tool, &rule);
}

/* Complete typed reuse, native004E3460. */
void pharaoh_construction_warning_weaver(const PharaohConstructionResourceWarnings *c,int32_t tool)
{
    static const ResourceProductionWarning rule = {
        BuildingWeaver, BuildingWeaver, ResourceFlax, ResourceLinen, ResourceFlax,
        ResourceFlax, ResourceFlax, WarningBuildingNeedsFlax, WarningBuildFlaxFarm,
        WarningInstructOverseerCommerceImport, WarningSetUpTradeRouteImport,
    };
    ConstructionWarningCheckResource(c,tool, &rule);
}

/* Complete typed reuse, native004E3520. */
void pharaoh_construction_warning_jeweler(const PharaohConstructionResourceWarnings *c,int32_t tool)
{
    static const ResourceProductionWarning rule = {
        BuildingJeweler, BuildingJeweler, ResourceGems, ResourceLuxuryGoods, ResourceGems,
        ResourceGems, ResourceGems, WarningBuildingNeedsGems, WarningBuildGemMine,
        WarningInstructOverseerCommerceImport, WarningSetUpTradeRouteImport,
    };
    ConstructionWarningCheckResource(c,tool, &rule);
}

/* Complete typed reuse, native004E35E0. */
void pharaoh_construction_warning_potter(const PharaohConstructionResourceWarnings *c,int32_t tool)
{
    static const ResourceProductionWarning rule = {
        BuildingPotter, BuildingPotter, ResourceClay, ResourcePottery, ResourceClay,
        ResourceClay, ResourceClay, WarningBuildingNeedsClay, WarningBuildClayPit,
        WarningInstructOverseerCommerceImport, WarningSetUpTradeRouteImport,
    };
    ConstructionWarningCheckResource(c,tool, &rule);
}

/* Complete typed reuse, native004E36A0. */
void pharaoh_construction_warning_papyrus(const PharaohConstructionResourceWarnings *c,int32_t tool)
{
    static const ResourceProductionWarning rule = {
        BuildingPapyrusMaker, BuildingPapyrusMaker, ResourceReeds, ResourcePapyrus, ResourceReeds,
        ResourceReeds, ResourceReeds, WarningBuildingNeedsReeds, WarningBuildReedGatherer,
        WarningInstructOverseerCommerceImport, WarningSetUpTradeRouteImport,
    };
    ConstructionWarningCheckResource(c,tool, &rule);
}

/* Complete typed reuse, native004E39D0. */
void pharaoh_construction_warning_paint(const PharaohConstructionResourceWarnings *c,int32_t tool)
{
    static const ResourceProductionWarning rule = {
        BuildingPaintMaker, BuildingPaintMaker, ResourceHenna, ResourcePaint, ResourceHenna,
        ResourceHenna, ResourceHenna, WarningBuildingNeedsHennaFunction, WarningBuildHennaFarm,
        WarningInstructOverseerCommerceImportHenna, WarningSetUpTradeRouteImportHenna,
    };
    ConstructionWarningCheckResource(c,tool, &rule);
}

/* Complete typed reuse, native004E3CF0. */
void pharaoh_construction_warning_cattle(const PharaohConstructionResourceWarnings *c,int32_t tool)
{
    static const ResourceProductionWarning rule = {
        BuildingCattleRanch, BuildingCattleRanch, ResourceGrain, ResourceStraw, ResourceNone,
        ResourceGrain, ResourceStraw, WarningBuildingNeedsStraw, WarningBuildGrainFarm,
        WarningInstructOverseerCommerceImport, WarningSetUpTradeRouteImport,
    };
    ConstructionWarningCheckResource(c,tool, &rule);
}

/* Complete typed reuse, native004E4490. */
void pharaoh_construction_warning_carpenters(const PharaohConstructionResourceWarnings *c,int32_t tool)
{
    static const ResourceProductionWarning rule = {
        BuildingCarpentersGuild, BuildingCarpentersGuild, ResourceTimber, ResourceTimber, ResourceNone,
        ResourceTimber, ResourceTimber, WarningBuildingNeedsWoodFunction, WarningBuildWoodCutter,
        WarningInstructOverseerCommerceImport, WarningSetUpTradeRouteImport,
    };
    ConstructionWarningCheckResource(c,tool, &rule);
}

/* Complete typed reuse, native004E4E10. */
void pharaoh_construction_warning_sandstone(const PharaohConstructionResourceWarnings *c,int32_t tool)
{
    static const ResourceProductionWarning rule = {
        BuildingSunTemple, BuildingMausoleum, ResourceSandstone, ResourceSandstone, ResourceNone,
        ResourceSandstone, ResourceSandstone, WarningMonumentNeedsSandstone, WarningBuildSandstoneQuarry,
        WarningInstructOverseerCommerceImport, WarningSetUpTradeRouteImport,
    };
    ConstructionWarningCheckResource(c,tool, &rule);
}

/* Complete typed reuse, native004E3760. */
void pharaoh_construction_warning_bricks(const PharaohConstructionResourceWarnings *c,int32_t tool)
{
    static const RequiredInputWarning clay = {
        ResourceClay, ResourceClay, ResourceClay, ResourceClay,
        WarningBuildingNeedsClay, WarningBuildClayPit,
        WarningSetUpTradeRouteImportClay, WarningInstructOverseerCommerceImportClay,
    };
    static const RequiredInputWarning straw = {
        ResourceGrain, ResourceStraw, ResourceGrain, ResourceStraw,
        WarningBuildingNeedsStraw, WarningBuildGrainFarm,
        WarningSetUpTradeRouteImportStraw, WarningInstructOverseerCommerceImportStraw,
    };
    const PharaohScenarioPlayerRuntime *player;

    if ((*c->editor_active) == 1 || tool != BuildingBrickworks) {
        return;
    }
    player = (&c->supply->players[*c->supply->current_player]);
    if (stored(player,ResourceBricks) > 0) {
        return;
    }
    CheckTwoRequiredInputs(c,player, &clay, &straw, WarningBuildingNeedsClayStraw);
}

/* Complete typed reuse, native004E3AA0. */
void pharaoh_construction_warning_lamps(const PharaohConstructionResourceWarnings *c,int32_t tool)
{
    static const RequiredInputWarning oil = {
        ResourceOil, ResourceOil, ResourceNone, ResourceOil,
        WarningBuildingNeedsOilFunction, 0,
        LampWarningOilRouteUnavailable, LampWarningOilImportDisabled,
    };
    static const RequiredInputWarning pottery = {
        ResourcePottery, ResourcePottery, ResourcePottery, ResourcePottery,
        WarningBuildingNeedsPotteryFunction, WarningBuildPotter,
        LampWarningPotteryRouteUnavailable, LampWarningPotteryImportDisabled,
    };
    const PharaohScenarioPlayerRuntime *player;

    if ((*c->editor_active) == 1 || tool != BuildingLampMaker) {
        return;
    }
    player = (&c->supply->players[*c->supply->current_player]);
    if (stored(player,ResourceLamps) > 0) {
        return;
    }
    CheckTwoRequiredInputs(c,player, &oil, &pottery, WarningBuildingNeedsOilPotteryFunction);
}

/* Complete typed reuse, native004E3DA0. */
void pharaoh_construction_warning_senet(const PharaohConstructionResourceWarnings *c,int32_t tool)
{
    const PharaohScenarioPlayerRuntime *player;
    int32_t barleyPotential;

    if ((*c->editor_active) == 1 || tool != BuildingSenetHouse) {
        return;
    }
    player = (&c->supply->players[*c->supply->current_player]);
    if (stored(player,ResourceBeer) > 0) {
        return;
    }
    ShowConstructionWarning(c,WarningBuildingNeedsBeerFunction);
    if (c->industry_total[ResourceBarley] > 0) {
        return;
    }

    barleyPotential = can_import_potentially(c,ResourceBarley);
    if ((!pharaoh_empire_our_city_sells_resource(c->objects,ResourceBarley) && !barleyPotential) ||
        c->industry_total[ResourceBeer] != 0) {
        barleyPotential = can_import_potentially(c,ResourceBarley);
        if (!barleyPotential || c->industry_total[ResourceBeer] == 0) {
            if (can_import_potentially(c,ResourceBeer)) {
                if (!can_import(c,ResourceBeer)) {
                    ShowConstructionWarning(c,WarningSetUpTradeRouteImport);
                } else if (!ResourceImportEnabled(player, ResourceBeer)) {
                    ShowConstructionWarning(c,WarningInstructOverseerCommerceImport);
                }
            }
        } else if (!can_import(c,ResourceBarley)) {
            ShowConstructionWarning(c,WarningSetUpTradeRouteImportBarley);
        } else if (!ResourceImportEnabled(player, ResourceBarley)) {
            ShowConstructionWarning(c,WarningInstructOverseerCommerceImportBarley);
        }
        return;
    }

    if (!can_import_potentially(c,ResourceBeer)) {
        ShowConstructionWarning(c,WarningBuildBrewery);
    } else if (!can_import(c,ResourceBeer)) {
        ShowConstructionWarning(c,SenetWarningBeerRouteUnavailable);
    } else if (!ResourceImportEnabled(player, ResourceBeer)) {
        ShowConstructionWarning(c,SenetWarningBeerImportDisabled);
    }
}

/* Complete typed reuse, native004E3F60. */
void pharaoh_construction_warning_zoo(const PharaohConstructionResourceWarnings *c,int32_t tool)
{
    const PharaohScenarioPlayerRuntime *player;
    int32_t gameMeatPotential;

    if ((*c->editor_active) == 1 || tool != BuildingZoo) {
        return;
    }
    player = (&c->supply->players[*c->supply->current_player]);
    if (stored(player,ResourceGamemeat) > 0) {
        return;
    }
    ShowConstructionWarning(c,WarningBuildingNeedsGameMeatFunction);
    if (c->industry_total[ResourceGamemeat] > 0) {
        return;
    }
    gameMeatPotential = can_import_potentially(c,ResourceGamemeat);
    if ((!pharaoh_empire_our_city_sells_resource(c->objects,ResourceGamemeat) && !gameMeatPotential) ||
        c->industry_total[ResourceGamemeat] != 0) {
        if (can_import_potentially(c,ResourceGamemeat) &&
            !can_import(c,ResourceGamemeat)) {
            ShowConstructionWarning(c,WarningSetUpTradeRouteImport);
        } else if (can_import_potentially(c,ResourceGamemeat) &&
                   !ResourceImportEnabled(player, ResourceGamemeat)) {
            ShowConstructionWarning(c,WarningInstructOverseerCommerceImport);
        }
    } else if (!can_import_potentially(c,ResourceGamemeat)) {
        ShowConstructionWarning(c,WarningBuildHuntingLodge);
    } else if (!can_import(c,ResourceGamemeat)) {
        ShowConstructionWarning(c,WarningBuildHuntingLodgeOrImportGameMeat);
    } else {
        /* The original checks the meat slot here, not game meat. */
        int16_t status = trade_status(player,ResourceMeat);
        if (status != TradeStatusImport && status != TradeStatusImportAsNeeded) {
            ShowConstructionWarning(c,WarningBuildHuntingLodgeOrOrderThatGame);
        }
    }

    if (c->industry_active[ResourceGrain] < 1 &&
        stored(player,ResourceStraw) < 1) {
        ShowConstructionWarning(c,WarningBuildingNeedsStraw);
        if (pharaoh_empire_can_produce_resource(c->supply,ResourceGrain)) {
            ShowConstructionWarning(c,WarningBuildGrainFarm);
        } else if (!can_import(c,ResourceStraw)) {
            ShowConstructionWarning(c,WarningSetUpTradeRouteImportStraw);
        } else if (!ResourceImportEnabled(player, ResourceStraw)) {
            ShowConstructionWarning(c,WarningInstructOverseerCommerceImportStraw);
        }
    }
}

/* Complete typed reuse, native004E4120. */
void pharaoh_construction_warning_papyrus_users(const PharaohConstructionResourceWarnings *c,int32_t tool)
{
    const PharaohScenarioPlayerRuntime *player;
    int32_t reedsPotential;

    if ((*c->editor_active) == 1 || (tool != BuildingScribalSchool && tool != BuildingLibrary)) {
        return;
    }
    player = (&c->supply->players[*c->supply->current_player]);
    if (stored(player,ResourcePapyrus) > 0) {
        return;
    }
    ShowConstructionWarning(c,WarningBuildingNeedsPapyrusFunction);
    if (c->industry_total[ResourceReeds] >= 1) {
        return;
    }

    reedsPotential = can_import_potentially(c,ResourceReeds);
    if ((pharaoh_empire_our_city_sells_resource(c->objects,ResourceReeds) || reedsPotential) &&
        c->industry_total[ResourcePapyrus] == 0) {
        if (!can_import_potentially(c,ResourcePapyrus)) {
            ShowConstructionWarning(c,WarningBuildPapyrusMaker);
        } else if (can_import(c,ResourcePapyrus)) {
            if (trade_status(player,ResourcePapyrus) != TradeStatusImport) {
                ShowConstructionWarning(c,PapyrusWarningImportDisabled);
            }
        } else {
            ShowConstructionWarning(c,PapyrusWarningRouteUnavailable);
        }
        return;
    }

    reedsPotential = can_import_potentially(c,ResourceReeds);
    if (!reedsPotential || c->industry_total[ResourcePapyrus] == 0) {
        if (can_import_potentially(c,ResourcePapyrus)) {
            if (!can_import(c,ResourcePapyrus)) {
                ShowConstructionWarning(c,WarningSetUpTradeRouteImport);
            } else if (!ResourceImportEnabled(player, ResourcePapyrus)) {
                ShowConstructionWarning(c,WarningInstructOverseerCommerceImport);
            }
        }
    } else if (!can_import(c,ResourceReeds)) {
        ShowConstructionWarning(c,WarningSetUpTradeRouteImportReeds);
    } else if (!ResourceImportEnabled(player, ResourceReeds)) {
        ShowConstructionWarning(c,WarningInstructOverseerCommerceImportReeds);
    }
}

/* Complete typed reuse, native004E42D0. */
void pharaoh_construction_warning_mortuary(const PharaohConstructionResourceWarnings *c,int32_t tool)
{
    const PharaohScenarioPlayerRuntime *player;
    int32_t flaxPotential;

    if ((*c->editor_active) == 1 || tool != BuildingMortuary) {
        return;
    }
    player = (&c->supply->players[*c->supply->current_player]);
    if (stored(player,ResourceLinen) > 0) {
        return;
    }
    ShowConstructionWarning(c,WarningBuildingNeedsLinenFunction);
    if (c->industry_total[ResourceFlax] > 0) {
        return;
    }

    flaxPotential = can_import_potentially(c,ResourceFlax);
    if ((!pharaoh_empire_our_city_sells_resource(c->objects,ResourceFlax) && !flaxPotential) ||
        c->industry_total[ResourceLinen] != 0) {
        flaxPotential = can_import_potentially(c,ResourceFlax);
        if (!flaxPotential || c->industry_total[ResourceLinen] == 0) {
            if (can_import_potentially(c,ResourceLinen)) {
                if (!can_import(c,ResourceLinen)) {
                    ShowConstructionWarning(c,WarningSetUpTradeRouteImport);
                } else if (!ResourceImportEnabled(player, ResourceLinen)) {
                    ShowConstructionWarning(c,WarningInstructOverseerCommerceImport);
                }
            }
        } else if (!can_import(c,ResourceFlax)) {
            ShowConstructionWarning(c,WarningSetUpTradeRouteImportFlax);
        } else if (!ResourceImportEnabled(player, ResourceFlax)) {
            ShowConstructionWarning(c,WarningInstructOverseerCommerceImportFlax);
        }
        return;
    }

    if (!can_import_potentially(c,ResourceLinen)) {
        ShowConstructionWarning(c,WarningBuildWeaver);
    } else if (!can_import(c,ResourceLinen)) {
        ShowConstructionWarning(c,WarningBuildWeaverOrSetUpTradeRoute);
    } else if (!ResourceImportEnabled(player, ResourceLinen)) {
        ShowConstructionWarning(c,WarningBuildWeaverOrOrderThatLinenImported);
    }
}

/* Complete typed reuse, native004E4550. */
void pharaoh_construction_warning_artisans(const PharaohConstructionResourceWarnings *c,int32_t tool)
{
    const PharaohScenarioPlayerRuntime *player;
    int32_t hennaPotential;

    if ((*c->editor_active) == 1 || tool != BuildingArtisansGuild) {
        return;
    }
    player = (&c->supply->players[*c->supply->current_player]);
    if ((c->industry_active[ResourceClay] > 0 ||
         stored(player,ResourceClay) > 0) &&
        (c->industry_active[ResourcePaint] > 0 ||
         stored(player,ResourcePaint) > 0)) {
        return;
    }

    ShowConstructionWarning(c,WarningBuildingNeedsClayPaintFunction);
    if (c->industry_active[ResourceClay] == 0 &&
        stored(player,ResourceClay) == 0) {
        if (pharaoh_empire_can_produce_resource(c->supply,ResourceClay)) {
            ShowConstructionWarning(c,WarningBuildClayPit);
        } else if (!can_import(c,ResourceClay)) {
            ShowConstructionWarning(c,WarningSetUpTradeRouteImportClay);
        } else if (!ResourceImportEnabled(player, ResourceClay)) {
            ShowConstructionWarning(c,WarningInstructOverseerCommerceImportClay);
        }
    }

    if (c->industry_active[ResourcePaint] != 0 ||
        stored(player,ResourcePaint) != 0) {
        return;
    }
    hennaPotential = can_import_potentially(c,ResourceHenna);
    if ((!pharaoh_empire_our_city_sells_resource(c->objects,ResourceHenna) && !hennaPotential) ||
        c->industry_total[ResourcePaint] != 0) {
        hennaPotential = can_import_potentially(c,ResourceHenna);
        if (!hennaPotential || c->industry_total[ResourcePaint] == 0) {
            if (can_import_potentially(c,ResourcePaint)) {
                if (!can_import(c,ResourcePaint)) {
                    ShowConstructionWarning(c,WarningSetUpTradeRouteImport);
                } else if (!ResourceImportEnabled(player, ResourcePaint)) {
                    ShowConstructionWarning(c,WarningInstructOverseerCommerceImport);
                }
            }
        } else if (!can_import(c,ResourceHenna)) {
            ShowConstructionWarning(c,WarningSetUpTradeRouteImportHenna);
        } else if (!ResourceImportEnabled(player, ResourceHenna)) {
            ShowConstructionWarning(c,WarningInstructOverseerCommerceImportHenna);
        }
        return;
    }

    if (!can_import_potentially(c,ResourcePaint)) {
        ShowConstructionWarning(c,WarningBuildPaintMaker);
    } else if (!can_import(c,ResourcePaint)) {
        ShowConstructionWarning(c,WarningBuildPaintMakerOrSetUpTrade);
    } else if (!ResourceImportEnabled(player, ResourcePaint)) {
        ShowConstructionWarning(c,WarningBuildPaintMakerOrOrderOverseerCommerce);
    }
}

/* Complete typed reuse, native004E47D0. */
void pharaoh_construction_warning_pyramid(const PharaohConstructionResourceWarnings *c,int32_t tool)
{
    static const RequiredInputWarning stone = {
        ResourceStone, ResourceStone, ResourceStone, ResourceStone,
        WarningMonumentNeedsPlainStone, WarningBuildPlainStoneQuarry,
        WarningSetUpTradeRouteImportPlainStone, WarningInstructOverseerCommerceImportPlainStone,
    };
    static const RequiredInputWarning limestone = {
        ResourceLimestone, ResourceLimestone, ResourceLimestone, ResourceLimestone,
        WarningMonumentNeedsLimestone, WarningBuildLimestoneQuarry,
        WarningSetUpTradeRouteImportLimestone, WarningInstructOverseerCommerceImportLimestone,
    };
    static const RequiredInputWarning bricks = {
        ResourceBricks, ResourceBricks, ResourceBricks, ResourceBricks,
        WarningMonumentNeedsBricks, WarningBuildBrickworks,
        WarningSetUpTradeRouteImportBricks, WarningInstructOverseerCommerceImportBricks,
    };
    const PharaohScenarioPlayerRuntime *player;

    if ((*c->editor_active) == 1 || tool != BuildingPyramid) {
        return;
    }
    player = (&c->supply->players[*c->supply->current_player]);
    switch (pharaoh_scenario_get_pyramid_style(c->definitions,c->goal_definition_ids)) {
    case 1:
    case 4:
        CheckTwoRequiredInputs(c,player, &stone, &limestone,
                               WarningMonumentNeedsPlainStoneLimestone);
        break;
    case 2:
        CheckTwoRequiredInputs(c,player, &bricks, &limestone,
                               WarningMonumentNeedsBricksLimestone);
        break;
    case 3:
        if (!RequiredInputAvailable(c,player, &stone)) {
            ShowConstructionWarning(c,stone.missingMessage);
            WarnGenericInput(c,player, &stone);
        }
        break;
    case 5:
        if (!RequiredInputAvailable(c,player, &bricks)) {
            ShowConstructionWarning(c,bricks.missingMessage);
            WarnGenericInput(c,player, &bricks);
        }
        break;
    }
}

/* Complete typed reuse, native004E4ED0. */
void pharaoh_construction_warning_ptolemaic(const PharaohConstructionResourceWarnings *c,int32_t tool)
{
    const PharaohScenarioPlayerRuntime *player;

    if ((*c->editor_active) == 1 ||
        (tool != BuildingLighthouse && tool != BuildingCaesareum &&
         tool != BuildingAlexandriaLibrary)) {
        return;
    }
    player = (&c->supply->players[*c->supply->current_player]);
    if (stored(player,ResourceMarble) == 0) {
        ShowConstructionWarning(c,WarningMonumentNeedsMarble);
        if (!can_import(c,ResourceMarble)) {
            ShowConstructionWarning(c,WarningSetUpTradeRouteImport);
        } else if (!ResourceImportEnabled(player, ResourceMarble)) {
            ShowConstructionWarning(c,WarningInstructOverseerCommerceImport);
        }
    }

    if (tool == BuildingAlexandriaLibrary) {
        if (c->industry_active[ResourceCopper] != 0 ||
            stored(player,ResourceCopper) != 0) {
            return;
        }
        ShowConstructionWarning(c,WarningMonumentNeedsCopper);
        if (can_import(c,ResourceCopper)) {
            if (!ResourceImportEnabled(player, ResourceCopper)) {
                ShowConstructionWarning(c,WarningInstructOverseerCommerceImport);
            }
            return;
        }
    } else {
        if (tool != BuildingCaesareum) {
            return;
        }
        if (c->industry_active[ResourceGranite] != 0 ||
            stored(player,ResourceGranite) != 0) {
            return;
        }
        ShowConstructionWarning(c,WarningMonumentNeedsGranite);
        if (can_import(c,ResourceGranite)) {
            if (!ResourceImportEnabled(player, ResourceGranite)) {
                ShowConstructionWarning(c,WarningInstructOverseerCommerceImport);
            }
            return;
        }
    }
    ShowConstructionWarning(c,WarningSetUpTradeRouteImport);
}

/* Native entries in order: 004E33A0, 004E3460, 004E3520, 004E35E0,
 * 004E36A0, 004E3760, 004E39D0, 004E3AA0, 004E3CF0, 004E3DA0,
 * 004E3F60, 004E4120, 004E42D0, 004E4490, 004E4550, 004E47D0,
 * 004E4E10 and 004E4ED0. */

/* Complete VenueSchoolWarnings C reuse, native004E5070. Three independent
 * tests intentionally continue after a posted warning using live counts. */
void pharaoh_construction_warning_venue_schools(
    const PharaohConstructionResourceWarnings *c,int32_t tool)
{
    if(*c->editor_active==1)return;
    if(tool!=31&&tool!=30&&tool!=33)return;
    if(c->building_totals[36]<1)pharaoh_city_warning_post(c->warnings,WarningBuildJugglerSchoolProvidePerformersVenue);
    if(tool!=31&&c->building_totals[34]<1)pharaoh_city_warning_post(c->warnings,WarningBuildConservatorySupplyMusiciansVenue);
    if(tool==33&&c->building_totals[35]<1)pharaoh_city_warning_post(c->warnings,WarningBuildDanceSchoolTrainDancersVenue);
}
