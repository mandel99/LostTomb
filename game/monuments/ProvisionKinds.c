#include "monuments/ProvisionKinds.h"

/* Complete C translation of Pharaoh.exe 0x0040CC40. */
int32_t MonumentCountProvisionKinds(
    const int32_t *amounts, int32_t excludedResource)
{
    int32_t resource;
    int32_t count = 0;
    for (resource = 0; resource < MonumentProvisionKindCount;
         ++resource) {
        if (resource != excludedResource && amounts[resource] > 0) ++count;
    }
    return count;
}
