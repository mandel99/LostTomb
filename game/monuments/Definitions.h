#pragma once

#include <stdint.h>

/* MonumentDefinition.kind and .subkind, from the native table at
   0x005D19C8 (stride 16) read against Pharaoh_Text.eng group 198, which
   names the definitions in order: kind 1 rows 1-20 are the pyramids by
   style (Bent, Mudbrick, Stepped, Pyramid, Mastaba, sizes in .size);
   kind 2 rows 21-37 are the other monuments, one subkind each apart from
   the two obelisks, the three mausoleums and the four royal burial
   tomb sizes. */
typedef enum MonumentKind {
    MonumentKindPyramid = 1,
    MonumentKindMonument = 2
} MonumentKind;

typedef enum PyramidStyle {
    PyramidStyleBent = 1,
    PyramidStyleMudbrick = 2,
    PyramidStyleStepped = 3,
    PyramidStylePyramid = 4,
    PyramidStyleMastaba = 5
} PyramidStyle;

typedef enum MonumentSubkind {
    MonumentSphinx = 1,
    MonumentObelisk = 2,
    MonumentSunTemple = 3,
    MonumentMausoleum = 4,
    MonumentPharosLighthouse = 5,
    MonumentAlexandriaLibrary = 6,
    MonumentCaesareum = 7,
    MonumentColossi = 8,
    MonumentTempleOfLuxor = 9,
    MonumentSmallRoyalTomb = 10,
    MonumentMediumRoyalTomb = 11,
    MonumentLargeRoyalTomb = 12,
    MonumentGrandRoyalTomb = 13,
    MonumentAbuSimbel = 14
} MonumentSubkind;

typedef struct MonumentDefinition {
    int16_t kind;
    int16_t subkind;
    int16_t size;
    int16_t resources[3];
    union {
        uint8_t extra[4];
        /* workCampAdvice: read only by the work camp info (0x00515221), which
           shows its monument advice when a planned monument sets it. */
        struct { uint8_t reserved0c[2], workCampAdvice, reserved0f; };
    };
} MonumentDefinition;

_Static_assert(sizeof(MonumentDefinition) == 0x10,
    "native monument-definition size changed");

extern MonumentDefinition monumentDefinitions[38];

uint8_t MonumentDefinitionUsesResource(
    const MonumentDefinition *definitions,
    int32_t definition, int32_t resource);
int32_t ScenarioMonumentSlotObeliskType(
    const MonumentDefinition *definitions,
    const int16_t *goalDefinitionIds, int32_t slot);
uint8_t ScenarioMonumentSlotIsPyramid(
    const MonumentDefinition *definitions,
    const int16_t *goalDefinitionIds, int32_t slot);
int32_t ScenarioGetPyramidStyle(
    const MonumentDefinition *definitions,
    const int16_t goalDefinitionIds[3]);
int32_t ScenarioGetExtraScriptMonument(
    const MonumentDefinition *definitions,
    const int16_t goalDefinitionIds[2]);
int32_t ScenarioGetMausoleumSize(
    const MonumentDefinition *definitions,
    const int16_t goalDefinitionIds[2]);
