#pragma once

#include "commerce/ExportKeep.h"
#include "monuments/BaseProgress.h"
#include "monuments/Definitions.h"

typedef struct MonumentBuildRequirements {
    MonumentResourceDemand *demand;
    const MonumentDefinition *definitions; /* 0x005D19C8 */
    BaseMonumentProgress *library, *caesareum, *lighthouse, *royalTombs;
} MonumentBuildRequirements;

void MonumentRequirementsBindRecords(MonumentBuildRequirements *c);
uint8_t MonumentResourceIsRequired(MonumentBuildRequirements *c,
    int32_t resource,uint8_t includeCompleted);
uint8_t MonumentGuildIsRequired(MonumentBuildRequirements *c,
    int32_t buildingType);
