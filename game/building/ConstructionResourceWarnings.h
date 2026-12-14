#pragma once
#include "commerce/ResourceSupply.h"
#include "monuments/Definitions.h"
#include "runtime/CityWarning.h"

typedef struct ConstructionResourceWarnings {
    const uint32_t *editorActive; /* 0x00605A3C */
    /* Per resource active and total industries, per building type totals. */
    const int32_t *industryActive,*industryTotal,*buildingTotals; /* 0x0078D64C 0x0078D6DC 0x00705AF0 */
    const EmpireSupplyContext *supply;
    const EmpireObjectRecord *objects; /* 0x0077F748 */
    CityWarningContext *warnings;
    const MonumentDefinition *definitions;
    const int16_t *goalDefinitionIds;
} ConstructionResourceWarnings;
void ConstructionWarningBrewery(const ConstructionResourceWarnings *c,int32_t tool);
void ConstructionWarningWeaver(const ConstructionResourceWarnings *c,int32_t tool);
void ConstructionWarningJeweler(const ConstructionResourceWarnings *c,int32_t tool);
void ConstructionWarningPotter(const ConstructionResourceWarnings *c,int32_t tool);
void ConstructionWarningPapyrus(const ConstructionResourceWarnings *c,int32_t tool);
void ConstructionWarningPaint(const ConstructionResourceWarnings *c,int32_t tool);
void ConstructionWarningCattle(const ConstructionResourceWarnings *c,int32_t tool);
void ConstructionWarningCarpenters(const ConstructionResourceWarnings *c,int32_t tool);
void ConstructionWarningSandstone(const ConstructionResourceWarnings *c,int32_t tool);
void ConstructionWarningBricks(const ConstructionResourceWarnings *c,int32_t tool);
void ConstructionWarningLamps(const ConstructionResourceWarnings *c,int32_t tool);
void ConstructionWarningSenet(const ConstructionResourceWarnings *c,int32_t tool);
void ConstructionWarningZoo(const ConstructionResourceWarnings *c,int32_t tool);
void ConstructionWarningPapyrusUsers(const ConstructionResourceWarnings *c,int32_t tool);
void ConstructionWarningMortuary(const ConstructionResourceWarnings *c,int32_t tool);
void ConstructionWarningArtisans(const ConstructionResourceWarnings *c,int32_t tool);
void ConstructionWarningPyramid(const ConstructionResourceWarnings *c,int32_t tool);
void ConstructionWarningPtolemaic(const ConstructionResourceWarnings *c,int32_t tool);
void ConstructionWarningVenueSchools(
    const ConstructionResourceWarnings *c,int32_t tool);
