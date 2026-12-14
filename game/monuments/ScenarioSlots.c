#include "monuments/ScenarioSlots.h"
#include "building/BuildingTypeIds.h"
#include "scenario/DefinitionCounts.h"
#include "building/BuildingStateIds.h"

/* Native initialized tables0056F7D8/0056F7EC. */
uint32_t pyramidPartCounts[5] = {16, 36, 64, 100, 144};
uint32_t mastabaPartCounts[3] = {10, 21, 36};

static int32_t FindOption(const MonumentSlotContext *c,
    const BuildingTypeRecord *building, int32_t kind,
    int32_t subkind, int32_t size, int32_t mode)
{
    for (int32_t i = 0; i < MonumentDefinitionCount(); ++i) {
        const MonumentDefinition *d = &monumentDefinitions[i];
        if (d->kind != kind) continue;
        if (mode == 0) {
            const int32_t family = ScenarioGetPyramidStyle(
                monumentDefinitions, c->goalDefinitionIds);
            if (d->subkind == family && (uint16_t)d->size == building->pyramidSizeVariant)
                return i;
        } else if (d->subkind == subkind) {
            if (mode == 3) return i;
            if (mode == 2) size = ScenarioGetMausoleumSize(
                monumentDefinitions, c->goalDefinitionIds);
            if (d->size == size) return i;
        }
    }
    return -1;
}

/* Complete MapCommitSelection C, native004F4B70. */
int32_t MonumentDefinitionForBuilding(
    const MonumentSlotContext *c, int32_t buildingId)
{
    const BuildingTypeRecord *b = &c->buildings[buildingId];
    switch (b->buildingType) {
    case Pyramid: return FindOption(c, b, 1, 0, 0, 0);
    case SmallObelisk: return FindOption(c, b, 2, MonumentObelisk, 0, 1);
    case LargeObelisk: return FindOption(c, b, 2, MonumentObelisk, 1, 1);
    case Sphinx: return FindOption(c, b, 2, MonumentSphinx, 0, 3);
    case SunTemple: return FindOption(c, b, 2, MonumentSunTemple, 0, 3);
    case Mausoleum: {
        const int32_t result = FindOption(c, b, 2, MonumentMausoleum, 0, 2);
        if (result != -1) return result;
        return FindOption(c, b, 2, MonumentSmallRoyalTomb, 0, 3);
    }
    case AlexandriaLibrary: return FindOption(c, b, 2, MonumentAlexandriaLibrary, 0, 3);
    case Caesareum: return FindOption(c, b, 2, MonumentCaesareum, 0, 3);
    case Lighthouse: return FindOption(c, b, 2, MonumentPharosLighthouse, 0, 3);
    case SmallRoyalTomb: return FindOption(c, b, 2, MonumentSmallRoyalTomb, 0, 3);
    case AbuSimbel: return FindOption(c, b, 2, MonumentAbuSimbel, 0, 3);
    case MediumRoyalTomb: return FindOption(c, b, 2, MonumentMediumRoyalTomb, 0, 3);
    case LargeRoyalTomb: return FindOption(c, b, 2, MonumentLargeRoyalTomb, 0, 3);
    case GrandRoyalTomb: return FindOption(c, b, 2, MonumentGrandRoyalTomb, 0, 3);
    default: return -1;
    }
}

/* Complete MapCommitSelection C, native004F61E0. */
void MonumentRebuildPlayerSlots(const MonumentSlotContext *c)
{
    ScenarioPlayerRuntime *p = &c->players[*c->currentPlayer];
    for (int32_t slot = 0; slot < 3; ++slot) {
        p->monumentDefinitionIds[slot] = 0;
        p->monumentBuildingIds[slot] = 0;
    }
    for (uint32_t id = 1; (int32_t)id <= *c->highestBuilding; ++id) {
        const uint32_t original = id;
        const BuildingTypeRecord *b = &c->buildings[id];
        if ((b->state != BuildingStateInUse && b->state != BuildingStateCreated) || b->serialNumber == -1) continue;
        int32_t result;
        switch (b->buildingType) {
        case Pyramid:
            result = MonumentDefinitionForBuilding(c, (int32_t)id);
            id += (*c->pyramidStyle == 5 ? c->mastabaParts : c->pyramidParts)
                [b->pyramidSizeVariant] - 1u;
            break;
        case SmallObelisk: case LargeObelisk: case Lighthouse:
            result = MonumentDefinitionForBuilding(c, (int32_t)id); break;
        case Sphinx:
            if (b->prevPartBuildingId != 0) continue;
            result = MonumentDefinitionForBuilding(c, (int32_t)id); break;
        case SunTemple: result = MonumentDefinitionForBuilding(c, (int32_t)id); id += 99; break;
        case Mausoleum: result = MonumentDefinitionForBuilding(c, (int32_t)id); id += 115; break;
        case AlexandriaLibrary: result = MonumentDefinitionForBuilding(c, (int32_t)id); id += 24; break;
        case Caesareum: result = MonumentDefinitionForBuilding(c, (int32_t)id); id += 8; break;
        case SmallRoyalTomb: result = MonumentDefinitionForBuilding(c, (int32_t)id); id += 166; break;
        case AbuSimbel: result = MonumentDefinitionForBuilding(c, (int32_t)id); id += 15; break;
        case MediumRoyalTomb: result = MonumentDefinitionForBuilding(c, (int32_t)id); id += 157; break;
        case LargeRoyalTomb: result = MonumentDefinitionForBuilding(c, (int32_t)id); id += 436; break;
        case GrandRoyalTomb: result = MonumentDefinitionForBuilding(c, (int32_t)id); id += 512; break;
        default: continue;
        }
        if (result > 0) {
            p = &c->players[*c->currentPlayer];
            for (int32_t slot = 0; slot < 3; ++slot) {
                if (c->goalDefinitionIds[slot] == result && p->monumentBuildingIds[slot] == 0) {
                    p->monumentDefinitionIds[slot] = result;
                    p->monumentBuildingIds[slot] = (int32_t)original;
                    break;
                }
            }
        }
    }
}
