#include "building/SphinxQueries.h"

#include <stddef.h>

_Static_assert(sizeof(SphinxWorkSpot) == 0x10 &&
    offsetof(SphinxWorkSpot, stage) == 0 &&
    offsetof(SphinxWorkSpot, walkerType) == 4,
    "native Sphinx work-spot layout");

/* Complete C translation of Pharaoh.exe 0x00420600. */
void SphinxGetWorkPercentages(
    const SphinxWorkSpot spots[SphinxWorkSpotCount],
    int16_t currentStage,
    int32_t *carpenterPercent, int32_t *masonPercent,
    int32_t *carpenters, int32_t *carpentersDone,
    int32_t *masons, int32_t *masonsDone)
{
    *masons = 0;
    *carpenters = 0;
    *masonsDone = 0;
    *carpentersDone = 0;
    for (int32_t index = 0; index < SphinxWorkSpotCount; ++index) {
        if (spots[index].walkerType == WalkerCarpenter) {
            ++*carpenters;
            if (spots[index].stage < currentStage) ++*carpentersDone;
        } else {
            ++*masons;
            if (spots[index].stage < currentStage) ++*masonsDone;
        }
    }
    *carpenterPercent =
        (int32_t)((uint32_t)*carpentersDone * 100u) / *carpenters;
    *masonPercent = (int32_t)((uint32_t)*masonsDone * 100u) / *masons;
}
