#include "religion/BastBlessing.h"
#include "commerce/ResourceIds.h"

#include "core/StaticObjects.h"

#include <stddef.h>
#include "building/BuildingStateIds.h"
#include "building/BuildingTypeIds.h"

_Static_assert(sizeof(BastBuilding) == BastBuildingBytes,
               "native building stride");
_Static_assert(offsetof(BastBuilding, type) == 0x10,
               "native building type offset");
_Static_assert(offsetof(BastBuilding, subtype) == 0x12,
               "native building subtype offset");
_Static_assert(offsetof(BastBuilding, housePopulation) == 0x1c,
               "native building population offset");
_Static_assert(offsetof(BastBuilding, houseInventory) == 0x54,
               "native building inventory offset");
_Static_assert(sizeof(BastHouseModel) == BastHouseModelBytes,
               "native house model stride");
_Static_assert(offsetof(BastHouseModel, pottery) == 0x2c,
               "native pottery requirement offset");

static int32_t BazaarSlot(int32_t resource)
{
    switch (resource) {
    case Grain: return 0;
    case Meat: return 1;
    case Lettuce: return 2;
    case Chickpeas: return 3;
    case Pomegranates: return 4;
    case Figs: return 5;
    case Fish: return 6;
    case GameMeat: return 7;
    case Pottery: return 9;
    case Beer: return 8;
    case Linen: return 10;
    case LuxuryGoods: return 11;
    default: return -1;
    }
}

static int32_t HouseGoodRequirement(const BastHouseModel *model,
                                      int32_t slot)
{
    switch (slot) {
    case 8: return model->beer;
    case 9: return model->pottery;
    case 10: return model->linen;
    default: return model->jewelry;
    }
}

void BastMajorBlessing(BastBlessingState *state)
{
    int32_t buildingIndex;

    for (buildingIndex = 0;
         buildingIndex < BastBuildingCount;
         ++buildingIndex) {
        BastBuilding *building = &state->buildings[buildingIndex];
        int32_t type = building->type;

        if (building->state != BuildingStateInUse ||
            !((type >= 10 && type <= HousePalatialEstate) || type == Bazaar)) {
            continue;
        }

        if (type >= 10 && type <= HousePalatialEstate) {
            int32_t slot;
            for (slot = 0; slot < 12; ++slot) {
                int32_t requirement;
                uint32_t multiplier;

                if (building->houseInventory[slot] == 0) continue;
                if (slot < 8) {
                    building->houseInventory[slot] =
                        (int16_t)((uint16_t)building->housePopulation * 6u);
                    continue;
                }

                requirement = HouseGoodRequirement(
                    &state->houseModels[building->subtype], slot);
                multiplier = building->size > 1 ? 8u : 2u;
                building->houseInventory[slot] =
                    (int16_t)((uint32_t)requirement * multiplier);
            }
        } else {
            int16_t *goods = &building->houseInventory[1];
            int32_t resourceIndex;

            for (resourceIndex = 0;
                 resourceIndex < *state->availableResourceCount;
                 ++resourceIndex) {
                int32_t resource = state->availableResources[resourceIndex];
                int32_t slot = BazaarSlot(resource);
                int32_t amount;
                int32_t doubled;

                if (!NativeTypeIsSupported005013a0(
                        (uint32_t)resource) ||
                    goods[slot] == 0) {
                    continue;
                }

                if (resource >= 1 && resource <= GameMeat) {
                    amount = resource == Grain ? 800 : 600;
                } else {
                    amount = 400;
                }
                doubled = (int32_t)goods[slot] * 2;
                if (doubled > amount) amount = doubled;
                if (amount >= 20000) amount = 20000;
                goods[slot] = (int16_t)amount;
            }
        }
    }
}
