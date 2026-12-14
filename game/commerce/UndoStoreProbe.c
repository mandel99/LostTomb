/* Storage capacity probe. */
#include "commerce/UndoStoreProbe.h"

int32_t CityUndoProbeStoreCapacity(const CityUndoStorageContext *c,
    int32_t unused, int32_t resource)
{
    (void)unused;
    return CityUndoStoreAnywhere(c, resource, 1000000, 1);
}
