#pragma once

#include "population/HouseEconomy.h"
#include "building/BuildingRecord.h"

typedef struct HouseConsumptionContext {
    volatile BuildingRecord *buildings;
    const volatile HouseModel *models; /* 0x0070CDCC */
    const volatile int32_t *day; /* 0x0078D7C4 */
} HouseConsumptionContext;

/* 454B40. Actual callers select day 0 or 7. The models may contain signed
 * quantities, including values that wrap when a large house multiplies by four.
 * The observed caller chain supplies a zero callee-saved EBX; no machine-frame
 * input is part of this logical operation. Valid building/model indices and a
 * nonnegative day are required, as established by the native call sites. */
void HouseConsumeGoods(const HouseConsumptionContext *,
    int32_t building);
