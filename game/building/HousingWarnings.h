#pragma once

#include "building/ConstructionWarnings.h"
#include "runtime/CityWarning.h"
#include <stddef.h>

/* Actual EA1870 player bank, stride49D8. Unknown field semantics retain their
 * native offsets; every field below has a native DWORD load/consumer. */
typedef struct HousingWarningCity {
    uint8_t native0000[0x24];
    int32_t population;
    uint8_t native0028[0x38-0x28];
    int32_t native0038;
    uint8_t native003c[0x2728-0x3c];
    uint32_t native2728;
    int32_t native272c;
    uint8_t native2730[0x273c-0x2730];
    int32_t native273c;
    uint32_t native2740;
    uint8_t native2744[0x296c-0x2744];
    int32_t laborAvailable;
    uint8_t native2970[0x2bfc-0x2970];
    int32_t unemploymentPercentage;
    uint8_t native2c00[0x4410-0x2c00];
    uint32_t migrationReason;
    uint8_t native4414[0x45ac-0x4414];
    int32_t laborNeeded;
    uint8_t native45b0[0x4634-0x45b0];
    uint32_t native4634;
    uint8_t native4638[0x4644-0x4638];
    uint32_t native4644;
    uint8_t native4648[0x49d8-0x4648];
} HousingWarningCity;

_Static_assert(sizeof(HousingWarningCity)==0x49d8 &&
    offsetof(HousingWarningCity,population)==0x24 &&
    offsetof(HousingWarningCity,native0038)==0x38 &&
    offsetof(HousingWarningCity,native2728)==0x2728 &&
    offsetof(HousingWarningCity,native272c)==0x272c &&
    offsetof(HousingWarningCity,native273c)==0x273c &&
    offsetof(HousingWarningCity,native2740)==0x2740 &&
    offsetof(HousingWarningCity,laborAvailable)==0x296c &&
    offsetof(HousingWarningCity,unemploymentPercentage)==0x2bfc &&
    offsetof(HousingWarningCity,migrationReason)==0x4410 &&
    offsetof(HousingWarningCity,laborNeeded)==0x45ac &&
    offsetof(HousingWarningCity,native4634)==0x4634 &&
    offsetof(HousingWarningCity,native4644)==0x4644,
    "native housing-warning bank fields");

typedef struct HousingWarningContext {
    const uint32_t *editorActive;           /* 0x00605A3C */
    const uint32_t *scenarioMode;           /* 0x00E38EBC */
    const uint32_t *currentPlayer;          /* 0x00EAAC28 */
    const int8_t *missionId;                /* 0x00E38EA8 */
    const HousingWarningCity *cities; /* 0x00EA1870 */
    CityWarningContext *warnings;
} HousingWarningContext;

/* Full native004E2FB0, reused from actual BuildingRectCommit C. */
void HousingMigrationPostMessage(
    const HousingWarningContext *, int32_t tool);
/* Input bindings for existing complete4E2D80/4E2DD0 C owners. Editor DWORD is
 * compared to1 before narrowing to their logical BYTE gate. */
void HousingWarningUnemployment(const HousingWarningContext *);
void HousingWarningLaborNeed(const HousingWarningContext *);
