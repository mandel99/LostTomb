#pragma once
#include <stdint.h>
#include "building/TypeQueries.h"
#include "monuments/Definitions.h"
#include "scenario/PlayerRecord.h"

/* Both natives select text group 0xB2 through 0x004CC110, read the current
   text cell 0x00E20768 and put its previous value back. */
typedef struct MonumentNameContext {
    const BuildingTypeRecord *buildings;   /* 0x007999D8 */
    const CityRecord *players;                       /* 0x00EA1870 */
    const uint32_t *currentPlayer;               /* 0x00EAAC28 */
    const int16_t *goalDefinitionIds;           /* 0x00784DE0, three goals */
    const MonumentDefinition *definitions; /* 0x005D19C8, 16 bytes */
    const int32_t *pyramidStyle;                 /* 0x005E4EF4 */
    void *userData;
    void (*selectText)(void *userData, int32_t group, int32_t index); /* 0x004CC110 */
    const char **currentText;                    /* 0x00E20768 */
} MonumentNameContext;

/* 0x00510DC0: the name of the monument a building belongs to, or NULL when
   it is a goal monument with no name row. */
const char *MonumentName(const MonumentNameContext *c, int32_t building);
/* 0x00510F90: the name of a monument material, NULL for any other resource. */
const char *MonumentResourceName(const MonumentNameContext *c,
    int32_t resource);
