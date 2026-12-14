#pragma once

#include "building/ConstructionWarnings.h"
#include "runtime/CityWarning.h"
#include <stddef.h>
#include "scenario/PlayerRecord.h"



typedef struct HousingWarningContext {
    const uint32_t *editorActive;           /* 0x00605A3C */
    const uint32_t *scenarioMode;           /* 0x00E38EBC */
    const uint32_t *currentPlayer;          /* 0x00EAAC28 */
    const int8_t *missionId;                /* 0x00E38EA8 */
    const CityRecord *cities; /* 0x00EA1870 */
    CityWarningContext *warnings;
} HousingWarningContext;

/* Full native004E2FB0, reused from actual BuildingRectCommit C. */
void HousingMigrationPostMessage(
    const HousingWarningContext *, int32_t tool);
/* Input bindings for existing complete4E2D80/4E2DD0 C owners. Editor DWORD is
 * compared to1 before narrowing to their logical BYTE gate. */
void HousingWarningUnemployment(const HousingWarningContext *);
void HousingWarningLaborNeed(const HousingWarningContext *);
