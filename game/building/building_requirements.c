/* Construction menu requirements. */
#include "pharaoh/building/building_requirements.h"

_Static_assert(sizeof(PharaohBuildingRequirementRow) == 16, "native requirement row");

uint8_t pharaoh_building_requirements_met(const PharaohBuildingRequirementContext *c, int32_t row)
{
    for (int32_t i = 0; i < 3; ++i) {
        const int32_t type = c->rows[row].required[i];
        if (type != 0 && c->available(c->user_data, type) == 0) {
            return 0;
        }
    }
    return 1;
}
