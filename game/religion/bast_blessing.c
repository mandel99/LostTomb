#include "pharaoh/religion/bast_blessing.h"
#include "pharaoh/commerce/resource_ids.h"

#include "pharaoh/core/static_objects.h"

#include <stddef.h>
#include "pharaoh/building/building_state_ids.h"

_Static_assert(sizeof(PharaohBastBuilding) == PHARAOH_BAST_BUILDING_BYTES,
               "native building stride");
_Static_assert(offsetof(PharaohBastBuilding, type) == 0x10,
               "native building type offset");
_Static_assert(offsetof(PharaohBastBuilding, subtype) == 0x12,
               "native building subtype offset");
_Static_assert(offsetof(PharaohBastBuilding, house_population) == 0x1c,
               "native building population offset");
_Static_assert(offsetof(PharaohBastBuilding, house_inventory) == 0x54,
               "native building inventory offset");
_Static_assert(sizeof(PharaohBastHouseModel) == PHARAOH_BAST_HOUSE_MODEL_BYTES,
               "native house model stride");
_Static_assert(offsetof(PharaohBastHouseModel, pottery) == 0x2c,
               "native pottery requirement offset");

static int32_t bazaar_slot(int32_t resource)
{
    switch (resource) {
    case ResourceGrain: return 0;
    case ResourceMeat: return 1;
    case ResourceLettuce: return 2;
    case ResourceChickpeas: return 3;
    case ResourcePomegranates: return 4;
    case ResourceFigs: return 5;
    case ResourceFish: return 6;
    case ResourceGameMeat: return 7;
    case ResourcePottery: return 9;
    case ResourceBeer: return 8;
    case ResourceLinen: return 10;
    case ResourceLuxuryGoods: return 11;
    default: return -1;
    }
}

static int32_t house_good_requirement(const PharaohBastHouseModel *model,
                                      int32_t slot)
{
    switch (slot) {
    case 8: return model->beer;
    case 9: return model->pottery;
    case 10: return model->linen;
    default: return model->jewelry;
    }
}

void pharaoh_bast_major_blessing(PharaohBastBlessingState *state)
{
    int32_t building_index;

    for (building_index = 0;
         building_index < PHARAOH_BAST_BUILDING_COUNT;
         ++building_index) {
        PharaohBastBuilding *building = &state->buildings[building_index];
        int32_t type = building->type;

        if (building->state != BuildingStateInUse ||
            !((type >= 10 && type <= 29) || type == 70)) {
            continue;
        }

        if (type >= 10 && type <= 29) {
            int32_t slot;
            for (slot = 0; slot < 12; ++slot) {
                int32_t requirement;
                uint32_t multiplier;

                if (building->house_inventory[slot] == 0) continue;
                if (slot < 8) {
                    building->house_inventory[slot] =
                        (int16_t)((uint16_t)building->house_population * 6u);
                    continue;
                }

                requirement = house_good_requirement(
                    &state->house_models[building->subtype], slot);
                multiplier = building->size > 1 ? 8u : 2u;
                building->house_inventory[slot] =
                    (int16_t)((uint32_t)requirement * multiplier);
            }
        } else {
            int16_t *goods = &building->house_inventory[1];
            int32_t resource_index;

            for (resource_index = 0;
                 resource_index < *state->available_resource_count;
                 ++resource_index) {
                int32_t resource = state->available_resources[resource_index];
                int32_t slot = bazaar_slot(resource);
                int32_t amount;
                int32_t doubled;

                if (!pharaoh_native_type_is_supported_005013a0(
                        (uint32_t)resource) ||
                    goods[slot] == 0) {
                    continue;
                }

                if (resource >= 1 && resource <= 8) {
                    amount = resource == ResourceGrain ? 800 : 600;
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
