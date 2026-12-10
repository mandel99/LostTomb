#ifndef PHARAOH_UI_MONUMENT_NAMES_H
#define PHARAOH_UI_MONUMENT_NAMES_H
#include <stdint.h>
#include "pharaoh/building/type_queries.h"
#include "pharaoh/monuments/definitions.h"

/* Both natives select text group 0xB2 through 0x004CC110, read the current
   text cell 0x00E20768 and put its previous value back. */
typedef struct PharaohMonumentNameContext {
    const PharaohBuildingTypeRecord *buildings;   /* 0x007999D8 */
    const uint8_t *players;                       /* 0x00EA1870, stride 0x49D8 */
    const uint32_t *current_player;               /* 0x00EAAC28 */
    const int16_t *goal_definition_ids;           /* 0x00784DE0, three goals */
    const PharaohMonumentDefinition *definitions; /* 0x005D19C8, 16 bytes */
    const int32_t *pyramid_style;                 /* 0x005E4EF4 */
    void *user_data;
    void (*select_text)(void *user_data, int32_t group, int32_t index); /* 0x004CC110 */
    const char **current_text;                    /* 0x00E20768 */
} PharaohMonumentNameContext;

/* 0x00510DC0: the name of the monument a building belongs to, or NULL when
   it is a goal monument with no name row. */
const char *pharaoh_monument_name(const PharaohMonumentNameContext *c, int32_t building);
/* 0x00510F90: the name of a monument material, NULL for any other resource. */
const char *pharaoh_monument_resource_name(const PharaohMonumentNameContext *c,
    int32_t resource);
#endif
