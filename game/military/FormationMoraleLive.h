#pragma once
#include "military/LegionOrders.h"
#include "military/FormationRecord.h"
/* 0x004B7960: slots 1..49, slot 0 unused; backing must contain 50 slots. */
void FormationUpdateMoraleLive(FormationRecord *formations);
