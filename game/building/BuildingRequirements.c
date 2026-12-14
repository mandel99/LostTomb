/* Construction menu requirements. */
#include "building/BuildingRequirements.h"

_Static_assert(sizeof(BuildingRequirementRow) == 16, "native requirement row");

uint8_t BuildingRequirementsMet(const BuildingRequirementContext *c, int32_t row)
{
    for (int32_t i = 0; i < 3; ++i) {
        const int32_t type = c->rows[row].required[i];
        if (type != 0 && c->available(c->userData, type) == 0) {
            return 0;
        }
    }
    return 1;
}
