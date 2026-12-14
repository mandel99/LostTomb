#pragma once
#include <stdint.h>
#include <stddef.h>
#include "building/RecordLeafQueries.h"
#include "building/TypeQueries.h"

/* Uses the same native building pool and text binding as value caption. */
/* 0x004CA600 */
void BuildingSelectPercentageCaption(const BuildingCaptionBindings *c,int32_t buildingId);
