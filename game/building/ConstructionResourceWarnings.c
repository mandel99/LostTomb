#include "building/ConstructionResourceWarnings.h"
#include "commerce/ResourceIds.h"
#include "building/BuildingTypeIds.h"
#include <string.h>
#include "ui/WarningIds.h"
#include "commerce/TradeIds.h"

typedef ResourceId ResourceType;
enum {
    ResourceMin = Grain,
    ResourceMax = Deben,
    
    
};

/* Native loads prove signed DWORD stocks and WORD trade states. */
_Static_assert(sizeof(ScenarioPlayerRuntime)==0x49d8,"native player stride");
static int32_t Stored(const ScenarioPlayerRuntime *player,int32_t resource)
{
    return (int32_t)player->resourcesStored[resource];
}
static int16_t TradeStatusOf(const ScenarioPlayerRuntime *player,int32_t resource)
{
    return player->tradeStatus[resource];
}
static uint32_t CanImport(const ConstructionResourceWarnings *c,int32_t resource)
{
    const ScenarioPlayerRuntime *player=&c->supply->players[*c->supply->currentPlayer];
    return EmpireCanImportResource(c->supply->cities,c->supply->routeLimits,resource,
        player->raTradeBonusMonths,player->raTradePenaltyMonths,player->raTradeMinorPenaltyMonths);
}
static uint32_t CanImportPotentially(const ConstructionResourceWarnings *c,int32_t resource)
{
    const ScenarioPlayerRuntime *player=&c->supply->players[*c->supply->currentPlayer];
    return EmpireCanImportResourcePotentially(c->supply->cities,c->supply->routeLimits,resource,
        player->raTradeBonusMonths,player->raTradePenaltyMonths,player->raTradeMinorPenaltyMonths);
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

static void ShowConstructionWarning(const ConstructionResourceWarnings *c,int32_t message)
{
    CityWarningPost(c->warnings,message);
}

static bool ResourceImportEnabled(const ScenarioPlayerRuntime *player, ResourceType resource)
{
    int16_t status = TradeStatusOf(player,resource);
    return status == TradeStatusImport || status == TradeStatusImportAsNeeded;
}

static bool RequiredInputAvailable(const ConstructionResourceWarnings *c,const ScenarioPlayerRuntime *player, const RequiredInputWarning *input)
{
    return c->industryActive[input->activeIndustry] > 0 ||
           Stored(player,input->storedResource) > 0;
}

static void WarnDedicatedInput(const ConstructionResourceWarnings *c,const ScenarioPlayerRuntime *player, const RequiredInputWarning *input)
{
    if (input->locallyProducedResource != ResourceNone &&
        EmpireCanProduceResource(c->supply,input->locallyProducedResource)) {
        ShowConstructionWarning(c,input->localProducerMessage);
    } else if (!CanImport(c,input->importedResource)) {
        ShowConstructionWarning(c,input->dedicatedNoRouteMessage);
    } else if (!ResourceImportEnabled(player, input->importedResource)) {
        ShowConstructionWarning(c,input->dedicatedImportDisabledMessage);
    }
}

static void WarnGenericInput(const ConstructionResourceWarnings *c,const ScenarioPlayerRuntime *player, const RequiredInputWarning *input)
{
    if (input->locallyProducedResource != ResourceNone &&
        EmpireCanProduceResource(c->supply,input->locallyProducedResource)) {
        ShowConstructionWarning(c,input->localProducerMessage);
    } else if (!CanImport(c,input->importedResource)) {
        ShowConstructionWarning(c,WarningSetUpTradeRouteImport);
    } else if (!ResourceImportEnabled(player, input->importedResource)) {
        ShowConstructionWarning(c,WarningInstructOverseerCommerceImport);
    }
}

static void CheckTwoRequiredInputs(const ConstructionResourceWarnings *c,const ScenarioPlayerRuntime *player,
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

static void ConstructionWarningCheckResource(const ConstructionResourceWarnings *c,int32_t tool, const ResourceProductionWarning *rule)
{
    const ScenarioPlayerRuntime *player;

    if ((*c->editorActive) == 1 ||
        (tool != rule->expectedTool && tool != rule->alternateTool) ||
        c->industryActive[rule->industryInput] > 0) {
        return;
    }

    player = (&c->supply->players[*c->supply->currentPlayer]);
    if (Stored(player,rule->storedProduct) > 0 ||
        (rule->storedInput != ResourceNone && Stored(player,rule->storedInput) > 0)) {
        return;
    }

    ShowConstructionWarning(c,rule->missingInputMessage);
    if (EmpireCanProduceResource(c->supply,rule->locallyProducedInput)) {
        ShowConstructionWarning(c,rule->localProducerMessage);
    } else if (!CanImport(c,rule->importedInput)) {
        ShowConstructionWarning(c,rule->noTradeRouteMessage);
    } else if (!ResourceImportEnabled(player, rule->importedInput)) {
        ShowConstructionWarning(c,rule->importDisabledMessage);
    }
}

/* Complete typed reuse, native004E33A0. */
void ConstructionWarningBrewery(const ConstructionResourceWarnings *c,int32_t tool)
{
    static const ResourceProductionWarning rule = {
        Brewery, Brewery, Barley, Beer, Barley,
        Barley, Barley, WarningBuildingNeedsBarley, WarningBuildBarleyFarm,
        WarningInstructOverseerCommerceImport, WarningSetUpTradeRouteImport,
    };
    ConstructionWarningCheckResource(c,tool, &rule);
}

/* Complete typed reuse, native004E3460. */
void ConstructionWarningWeaver(const ConstructionResourceWarnings *c,int32_t tool)
{
    static const ResourceProductionWarning rule = {
        Weaver, Weaver, Flax, Linen, Flax,
        Flax, Flax, WarningBuildingNeedsFlax, WarningBuildFlaxFarm,
        WarningInstructOverseerCommerceImport, WarningSetUpTradeRouteImport,
    };
    ConstructionWarningCheckResource(c,tool, &rule);
}

/* Complete typed reuse, native004E3520. */
void ConstructionWarningJeweler(const ConstructionResourceWarnings *c,int32_t tool)
{
    static const ResourceProductionWarning rule = {
        Jeweler, Jeweler, Gems, LuxuryGoods, Gems,
        Gems, Gems, WarningBuildingNeedsGems, WarningBuildGemMine,
        WarningInstructOverseerCommerceImport, WarningSetUpTradeRouteImport,
    };
    ConstructionWarningCheckResource(c,tool, &rule);
}

/* Complete typed reuse, native004E35E0. */
void ConstructionWarningPotter(const ConstructionResourceWarnings *c,int32_t tool)
{
    static const ResourceProductionWarning rule = {
        Potter, Potter, Clay, Pottery, Clay,
        Clay, Clay, WarningBuildingNeedsClay, WarningBuildClayPit,
        WarningInstructOverseerCommerceImport, WarningSetUpTradeRouteImport,
    };
    ConstructionWarningCheckResource(c,tool, &rule);
}

/* Complete typed reuse, native004E36A0. */
void ConstructionWarningPapyrus(const ConstructionResourceWarnings *c,int32_t tool)
{
    static const ResourceProductionWarning rule = {
        PapyrusMaker, PapyrusMaker, Reeds, Papyrus, Reeds,
        Reeds, Reeds, WarningBuildingNeedsReeds, WarningBuildReedGatherer,
        WarningInstructOverseerCommerceImport, WarningSetUpTradeRouteImport,
    };
    ConstructionWarningCheckResource(c,tool, &rule);
}

/* Complete typed reuse, native004E39D0. */
void ConstructionWarningPaint(const ConstructionResourceWarnings *c,int32_t tool)
{
    static const ResourceProductionWarning rule = {
        PaintMaker, PaintMaker, Henna, Paint, Henna,
        Henna, Henna, WarningBuildingNeedsHennaFunction, WarningBuildHennaFarm,
        WarningInstructOverseerCommerceImportHenna, WarningSetUpTradeRouteImportHenna,
    };
    ConstructionWarningCheckResource(c,tool, &rule);
}

/* Complete typed reuse, native004E3CF0. */
void ConstructionWarningCattle(const ConstructionResourceWarnings *c,int32_t tool)
{
    static const ResourceProductionWarning rule = {
        CattleRanch, CattleRanch, Grain, Straw, ResourceNone,
        Grain, Straw, WarningBuildingNeedsStraw, WarningBuildGrainFarm,
        WarningInstructOverseerCommerceImport, WarningSetUpTradeRouteImport,
    };
    ConstructionWarningCheckResource(c,tool, &rule);
}

/* Complete typed reuse, native004E4490. */
void ConstructionWarningCarpenters(const ConstructionResourceWarnings *c,int32_t tool)
{
    static const ResourceProductionWarning rule = {
        CarpentersGuild, CarpentersGuild, Wood, Wood, ResourceNone,
        Wood, Wood, WarningBuildingNeedsWoodFunction, WarningBuildWoodCutter,
        WarningInstructOverseerCommerceImport, WarningSetUpTradeRouteImport,
    };
    ConstructionWarningCheckResource(c,tool, &rule);
}

/* Complete typed reuse, native004E4E10. */
void ConstructionWarningSandstone(const ConstructionResourceWarnings *c,int32_t tool)
{
    static const ResourceProductionWarning rule = {
        SunTemple, Mausoleum, Sandstone, Sandstone, ResourceNone,
        Sandstone, Sandstone, WarningMonumentNeedsSandstone, WarningBuildSandstoneQuarry,
        WarningInstructOverseerCommerceImport, WarningSetUpTradeRouteImport,
    };
    ConstructionWarningCheckResource(c,tool, &rule);
}

/* Complete typed reuse, native004E3760. */
void ConstructionWarningBricks(const ConstructionResourceWarnings *c,int32_t tool)
{
    static const RequiredInputWarning clay = {
        Clay, Clay, Clay, Clay,
        WarningBuildingNeedsClay, WarningBuildClayPit,
        WarningSetUpTradeRouteImportClay, WarningInstructOverseerCommerceImportClay,
    };
    static const RequiredInputWarning straw = {
        Grain, Straw, Grain, Straw,
        WarningBuildingNeedsStraw, WarningBuildGrainFarm,
        WarningSetUpTradeRouteImportStraw, WarningInstructOverseerCommerceImportStraw,
    };
    const ScenarioPlayerRuntime *player;

    if ((*c->editorActive) == 1 || tool != Brickworks) {
        return;
    }
    player = (&c->supply->players[*c->supply->currentPlayer]);
    if (Stored(player,Bricks) > 0) {
        return;
    }
    CheckTwoRequiredInputs(c,player, &clay, &straw, WarningBuildingNeedsClayStraw);
}

/* Complete typed reuse, native004E3AA0. */
void ConstructionWarningLamps(const ConstructionResourceWarnings *c,int32_t tool)
{
    static const RequiredInputWarning oil = {
        Oil, Oil, ResourceNone, Oil,
        WarningBuildingNeedsOilFunction, 0,
        LampWarningOilRouteUnavailable, LampWarningOilImportDisabled,
    };
    static const RequiredInputWarning pottery = {
        Pottery, Pottery, Pottery, Pottery,
        WarningBuildingNeedsPotteryFunction, WarningBuildPotter,
        LampWarningPotteryRouteUnavailable, LampWarningPotteryImportDisabled,
    };
    const ScenarioPlayerRuntime *player;

    if ((*c->editorActive) == 1 || tool != LampMaker) {
        return;
    }
    player = (&c->supply->players[*c->supply->currentPlayer]);
    if (Stored(player,Lamps) > 0) {
        return;
    }
    CheckTwoRequiredInputs(c,player, &oil, &pottery, WarningBuildingNeedsOilPotteryFunction);
}

/* Complete typed reuse, native004E3DA0. */
void ConstructionWarningSenet(const ConstructionResourceWarnings *c,int32_t tool)
{
    const ScenarioPlayerRuntime *player;
    int32_t barleyPotential;

    if ((*c->editorActive) == 1 || tool != SenetHouse) {
        return;
    }
    player = (&c->supply->players[*c->supply->currentPlayer]);
    if (Stored(player,Beer) > 0) {
        return;
    }
    ShowConstructionWarning(c,WarningBuildingNeedsBeerFunction);
    if (c->industryTotal[Barley] > 0) {
        return;
    }

    barleyPotential = CanImportPotentially(c,Barley);
    if ((!EmpireOurCitySellsResource(c->objects,Barley) && !barleyPotential) ||
        c->industryTotal[Beer] != 0) {
        barleyPotential = CanImportPotentially(c,Barley);
        if (!barleyPotential || c->industryTotal[Beer] == 0) {
            if (CanImportPotentially(c,Beer)) {
                if (!CanImport(c,Beer)) {
                    ShowConstructionWarning(c,WarningSetUpTradeRouteImport);
                } else if (!ResourceImportEnabled(player, Beer)) {
                    ShowConstructionWarning(c,WarningInstructOverseerCommerceImport);
                }
            }
        } else if (!CanImport(c,Barley)) {
            ShowConstructionWarning(c,WarningSetUpTradeRouteImportBarley);
        } else if (!ResourceImportEnabled(player, Barley)) {
            ShowConstructionWarning(c,WarningInstructOverseerCommerceImportBarley);
        }
        return;
    }

    if (!CanImportPotentially(c,Beer)) {
        ShowConstructionWarning(c,WarningBuildBrewery);
    } else if (!CanImport(c,Beer)) {
        ShowConstructionWarning(c,SenetWarningBeerRouteUnavailable);
    } else if (!ResourceImportEnabled(player, Beer)) {
        ShowConstructionWarning(c,SenetWarningBeerImportDisabled);
    }
}

/* Complete typed reuse, native004E3F60. */
void ConstructionWarningZoo(const ConstructionResourceWarnings *c,int32_t tool)
{
    const ScenarioPlayerRuntime *player;
    int32_t gameMeatPotential;

    if ((*c->editorActive) == 1 || tool != Zoo) {
        return;
    }
    player = (&c->supply->players[*c->supply->currentPlayer]);
    if (Stored(player,GameMeat) > 0) {
        return;
    }
    ShowConstructionWarning(c,WarningBuildingNeedsGameMeatFunction);
    if (c->industryTotal[GameMeat] > 0) {
        return;
    }
    gameMeatPotential = CanImportPotentially(c,GameMeat);
    if ((!EmpireOurCitySellsResource(c->objects,GameMeat) && !gameMeatPotential) ||
        c->industryTotal[GameMeat] != 0) {
        if (CanImportPotentially(c,GameMeat) &&
            !CanImport(c,GameMeat)) {
            ShowConstructionWarning(c,WarningSetUpTradeRouteImport);
        } else if (CanImportPotentially(c,GameMeat) &&
                   !ResourceImportEnabled(player, GameMeat)) {
            ShowConstructionWarning(c,WarningInstructOverseerCommerceImport);
        }
    } else if (!CanImportPotentially(c,GameMeat)) {
        ShowConstructionWarning(c,WarningBuildHuntingLodge);
    } else if (!CanImport(c,GameMeat)) {
        ShowConstructionWarning(c,WarningBuildHuntingLodgeOrImportGameMeat);
    } else {
        /* The original checks the meat slot here, not game meat. */
        int16_t status = TradeStatusOf(player,Meat);
        if (status != TradeStatusImport && status != TradeStatusImportAsNeeded) {
            ShowConstructionWarning(c,WarningBuildHuntingLodgeOrOrderThatGame);
        }
    }

    if (c->industryActive[Grain] < 1 &&
        Stored(player,Straw) < 1) {
        ShowConstructionWarning(c,WarningBuildingNeedsStraw);
        if (EmpireCanProduceResource(c->supply,Grain)) {
            ShowConstructionWarning(c,WarningBuildGrainFarm);
        } else if (!CanImport(c,Straw)) {
            ShowConstructionWarning(c,WarningSetUpTradeRouteImportStraw);
        } else if (!ResourceImportEnabled(player, Straw)) {
            ShowConstructionWarning(c,WarningInstructOverseerCommerceImportStraw);
        }
    }
}

/* Complete typed reuse, native004E4120. */
void ConstructionWarningPapyrusUsers(const ConstructionResourceWarnings *c,int32_t tool)
{
    const ScenarioPlayerRuntime *player;
    int32_t reedsPotential;

    if ((*c->editorActive) == 1 || (tool != ScribalSchool && tool != Library)) {
        return;
    }
    player = (&c->supply->players[*c->supply->currentPlayer]);
    if (Stored(player,Papyrus) > 0) {
        return;
    }
    ShowConstructionWarning(c,WarningBuildingNeedsPapyrusFunction);
    if (c->industryTotal[Reeds] >= 1) {
        return;
    }

    reedsPotential = CanImportPotentially(c,Reeds);
    if ((EmpireOurCitySellsResource(c->objects,Reeds) || reedsPotential) &&
        c->industryTotal[Papyrus] == 0) {
        if (!CanImportPotentially(c,Papyrus)) {
            ShowConstructionWarning(c,WarningBuildPapyrusMaker);
        } else if (CanImport(c,Papyrus)) {
            if (TradeStatusOf(player,Papyrus) != TradeStatusImport) {
                ShowConstructionWarning(c,PapyrusWarningImportDisabled);
            }
        } else {
            ShowConstructionWarning(c,PapyrusWarningRouteUnavailable);
        }
        return;
    }

    reedsPotential = CanImportPotentially(c,Reeds);
    if (!reedsPotential || c->industryTotal[Papyrus] == 0) {
        if (CanImportPotentially(c,Papyrus)) {
            if (!CanImport(c,Papyrus)) {
                ShowConstructionWarning(c,WarningSetUpTradeRouteImport);
            } else if (!ResourceImportEnabled(player, Papyrus)) {
                ShowConstructionWarning(c,WarningInstructOverseerCommerceImport);
            }
        }
    } else if (!CanImport(c,Reeds)) {
        ShowConstructionWarning(c,WarningSetUpTradeRouteImportReeds);
    } else if (!ResourceImportEnabled(player, Reeds)) {
        ShowConstructionWarning(c,WarningInstructOverseerCommerceImportReeds);
    }
}

/* Complete typed reuse, native004E42D0. */
void ConstructionWarningMortuary(const ConstructionResourceWarnings *c,int32_t tool)
{
    const ScenarioPlayerRuntime *player;
    int32_t flaxPotential;

    if ((*c->editorActive) == 1 || tool != Mortuary) {
        return;
    }
    player = (&c->supply->players[*c->supply->currentPlayer]);
    if (Stored(player,Linen) > 0) {
        return;
    }
    ShowConstructionWarning(c,WarningBuildingNeedsLinenFunction);
    if (c->industryTotal[Flax] > 0) {
        return;
    }

    flaxPotential = CanImportPotentially(c,Flax);
    if ((!EmpireOurCitySellsResource(c->objects,Flax) && !flaxPotential) ||
        c->industryTotal[Linen] != 0) {
        flaxPotential = CanImportPotentially(c,Flax);
        if (!flaxPotential || c->industryTotal[Linen] == 0) {
            if (CanImportPotentially(c,Linen)) {
                if (!CanImport(c,Linen)) {
                    ShowConstructionWarning(c,WarningSetUpTradeRouteImport);
                } else if (!ResourceImportEnabled(player, Linen)) {
                    ShowConstructionWarning(c,WarningInstructOverseerCommerceImport);
                }
            }
        } else if (!CanImport(c,Flax)) {
            ShowConstructionWarning(c,WarningSetUpTradeRouteImportFlax);
        } else if (!ResourceImportEnabled(player, Flax)) {
            ShowConstructionWarning(c,WarningInstructOverseerCommerceImportFlax);
        }
        return;
    }

    if (!CanImportPotentially(c,Linen)) {
        ShowConstructionWarning(c,WarningBuildWeaver);
    } else if (!CanImport(c,Linen)) {
        ShowConstructionWarning(c,WarningBuildWeaverOrSetUpTradeRoute);
    } else if (!ResourceImportEnabled(player, Linen)) {
        ShowConstructionWarning(c,WarningBuildWeaverOrOrderThatLinenImported);
    }
}

/* Complete typed reuse, native004E4550. */
void ConstructionWarningArtisans(const ConstructionResourceWarnings *c,int32_t tool)
{
    const ScenarioPlayerRuntime *player;
    int32_t hennaPotential;

    if ((*c->editorActive) == 1 || tool != ArtisansGuild) {
        return;
    }
    player = (&c->supply->players[*c->supply->currentPlayer]);
    if ((c->industryActive[Clay] > 0 ||
         Stored(player,Clay) > 0) &&
        (c->industryActive[Paint] > 0 ||
         Stored(player,Paint) > 0)) {
        return;
    }

    ShowConstructionWarning(c,WarningBuildingNeedsClayPaintFunction);
    if (c->industryActive[Clay] == 0 &&
        Stored(player,Clay) == 0) {
        if (EmpireCanProduceResource(c->supply,Clay)) {
            ShowConstructionWarning(c,WarningBuildClayPit);
        } else if (!CanImport(c,Clay)) {
            ShowConstructionWarning(c,WarningSetUpTradeRouteImportClay);
        } else if (!ResourceImportEnabled(player, Clay)) {
            ShowConstructionWarning(c,WarningInstructOverseerCommerceImportClay);
        }
    }

    if (c->industryActive[Paint] != 0 ||
        Stored(player,Paint) != 0) {
        return;
    }
    hennaPotential = CanImportPotentially(c,Henna);
    if ((!EmpireOurCitySellsResource(c->objects,Henna) && !hennaPotential) ||
        c->industryTotal[Paint] != 0) {
        hennaPotential = CanImportPotentially(c,Henna);
        if (!hennaPotential || c->industryTotal[Paint] == 0) {
            if (CanImportPotentially(c,Paint)) {
                if (!CanImport(c,Paint)) {
                    ShowConstructionWarning(c,WarningSetUpTradeRouteImport);
                } else if (!ResourceImportEnabled(player, Paint)) {
                    ShowConstructionWarning(c,WarningInstructOverseerCommerceImport);
                }
            }
        } else if (!CanImport(c,Henna)) {
            ShowConstructionWarning(c,WarningSetUpTradeRouteImportHenna);
        } else if (!ResourceImportEnabled(player, Henna)) {
            ShowConstructionWarning(c,WarningInstructOverseerCommerceImportHenna);
        }
        return;
    }

    if (!CanImportPotentially(c,Paint)) {
        ShowConstructionWarning(c,WarningBuildPaintMaker);
    } else if (!CanImport(c,Paint)) {
        ShowConstructionWarning(c,WarningBuildPaintMakerOrSetUpTrade);
    } else if (!ResourceImportEnabled(player, Paint)) {
        ShowConstructionWarning(c,WarningBuildPaintMakerOrOrderOverseerCommerce);
    }
}

/* Complete typed reuse, native004E47D0. */
void ConstructionWarningPyramid(const ConstructionResourceWarnings *c,int32_t tool)
{
    static const RequiredInputWarning stone = {
        PlainStone, PlainStone, PlainStone, PlainStone,
        WarningMonumentNeedsPlainStone, WarningBuildPlainStoneQuarry,
        WarningSetUpTradeRouteImportPlainStone, WarningInstructOverseerCommerceImportPlainStone,
    };
    static const RequiredInputWarning limestone = {
        Limestone, Limestone, Limestone, Limestone,
        WarningMonumentNeedsLimestone, WarningBuildLimestoneQuarry,
        WarningSetUpTradeRouteImportLimestone, WarningInstructOverseerCommerceImportLimestone,
    };
    static const RequiredInputWarning bricks = {
        Bricks, Bricks, Bricks, Bricks,
        WarningMonumentNeedsBricks, WarningBuildBrickworks,
        WarningSetUpTradeRouteImportBricks, WarningInstructOverseerCommerceImportBricks,
    };
    const ScenarioPlayerRuntime *player;

    if ((*c->editorActive) == 1 || tool != Pyramid) {
        return;
    }
    player = (&c->supply->players[*c->supply->currentPlayer]);
    switch (ScenarioGetPyramidStyle(c->definitions,c->goalDefinitionIds)) {
    case PyramidStyleBent:
    case PyramidStylePyramid:
        CheckTwoRequiredInputs(c,player, &stone, &limestone,
                               WarningMonumentNeedsPlainStoneLimestone);
        break;
    case PyramidStyleMudbrick:
        CheckTwoRequiredInputs(c,player, &bricks, &limestone,
                               WarningMonumentNeedsBricksLimestone);
        break;
    case PyramidStyleStepped:
        if (!RequiredInputAvailable(c,player, &stone)) {
            ShowConstructionWarning(c,stone.missingMessage);
            WarnGenericInput(c,player, &stone);
        }
        break;
    case PyramidStyleMastaba:
        if (!RequiredInputAvailable(c,player, &bricks)) {
            ShowConstructionWarning(c,bricks.missingMessage);
            WarnGenericInput(c,player, &bricks);
        }
        break;
    }
}

/* Complete typed reuse, native004E4ED0. */
void ConstructionWarningPtolemaic(const ConstructionResourceWarnings *c,int32_t tool)
{
    const ScenarioPlayerRuntime *player;

    if ((*c->editorActive) == 1 ||
        (tool != Lighthouse && tool != Caesareum &&
         tool != AlexandriaLibrary)) {
        return;
    }
    player = (&c->supply->players[*c->supply->currentPlayer]);
    if (Stored(player,Marble) == 0) {
        ShowConstructionWarning(c,WarningMonumentNeedsMarble);
        if (!CanImport(c,Marble)) {
            ShowConstructionWarning(c,WarningSetUpTradeRouteImport);
        } else if (!ResourceImportEnabled(player, Marble)) {
            ShowConstructionWarning(c,WarningInstructOverseerCommerceImport);
        }
    }

    if (tool == AlexandriaLibrary) {
        if (c->industryActive[Copper] != 0 ||
            Stored(player,Copper) != 0) {
            return;
        }
        ShowConstructionWarning(c,WarningMonumentNeedsCopper);
        if (CanImport(c,Copper)) {
            if (!ResourceImportEnabled(player, Copper)) {
                ShowConstructionWarning(c,WarningInstructOverseerCommerceImport);
            }
            return;
        }
    } else {
        if (tool != Caesareum) {
            return;
        }
        if (c->industryActive[Granite] != 0 ||
            Stored(player,Granite) != 0) {
            return;
        }
        ShowConstructionWarning(c,WarningMonumentNeedsGranite);
        if (CanImport(c,Granite)) {
            if (!ResourceImportEnabled(player, Granite)) {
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
void ConstructionWarningVenueSchools(
    const ConstructionResourceWarnings *c,int32_t tool)
{
    if(*c->editorActive==1)return;
    if(tool!=31&&tool!=30&&tool!=Pavilion)return;
    if(c->buildingTotals[36]<1)CityWarningPost(c->warnings,WarningBuildJugglerSchoolProvidePerformersVenue);
    if(tool!=31&&c->buildingTotals[34]<1)CityWarningPost(c->warnings,WarningBuildConservatorySupplyMusiciansVenue);
    if(tool==33&&c->buildingTotals[35]<1)CityWarningPost(c->warnings,WarningBuildDanceSchoolTrainDancersVenue);
}
