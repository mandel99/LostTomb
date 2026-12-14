#pragma once

#include "walker/RecordQueries.h"

/* Native004B4220. Caller supplies the actual record selected by walker id. */
void WalkerCrossCountrySetup(WalkerQueryRecord *walker,
    int32_t fromX,int32_t fromY,int32_t targetX,int32_t targetY,int32_t mode);
