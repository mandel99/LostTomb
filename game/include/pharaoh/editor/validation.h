#ifndef PHARAOH_EDITOR_VALIDATION_H
#define PHARAOH_EDITOR_VALIDATION_H

#include <stdbool.h>
#include <stdint.h>

typedef struct PharaohEditorTerrainKindContext {
    const uint32_t *mode_allowed;      /* 0x005E4C24, 12 DWORDs per row */
    const uint32_t *default_allowed;   /* 0x005E4CB4, 12 DWORDs per row */
    const uint8_t *scene;              /* 0x00784CB0, low byte of the DWORD */
    const int16_t *alternate_index;    /* 0x00784B94 */
    const uint32_t *rule_mode;         /* 0x00605A3C */
} PharaohEditorTerrainKindContext;

bool pharaoh_editor_terrain_allowed(uint32_t terrain); /* 0x00409620 */
uint32_t pharaoh_editor_terrain_kind_result(
    const PharaohEditorTerrainKindContext *context,
    uint32_t terrain, int8_t mode);
typedef struct PharaohEditorValidationOperations {
    void *user_data;
    void (*select_text)(void *, int32_t group, int32_t entry);            /* 0x004CC110 */
    void (*select_text_secondary)(void *, int32_t group, int32_t entry);  /* 0x004CC160 */
    int32_t (*message_box)(void *, const char *title, const char *body, uint32_t type); /* 0x00538CD0 */
    bool (*food_kinds_valid)(void *);                                     /* 0x00409820 */
    void (*initialize_file_selector)(void *, uint8_t maps);               /* 0x004CDFF0 on 0x00576260 */
} PharaohEditorValidationOperations;

/* The scenario's fixed map points: each list keeps its x values before its
   y values, except the two pairs, which are (x, y) words. */
typedef struct PharaohEditorValidationMap {
    const uint32_t *terrain;          /* 0x00AF598C */
    const int32_t *grid_base;         /* 0x00BCA2D8 */
    const int16_t *kind_points;       /* 0x00784B64: 4 x, 4 y */
    const int32_t *kind_points32;     /* 0x00784CC0: 4 x, 4 y */
    const int16_t *road_points;       /* 0x00784B74: 8 x, 8 y */
    const int16_t *allowed_pair;      /* 0x00784C64 */
    const int16_t *road_pair;         /* 0x00784C8C */
    const int16_t *points;            /* 0x00784BC0: 8 allowed x, 8 road x, 8 allowed y, 8 road y */
    const PharaohEditorTerrainKindContext *kinds;
    const char **current_text;        /* 0x00E20768 */
    const char **secondary_text;      /* 0x00E20764 */
    uint32_t *input_pending;          /* 0x00E20998 */
    uint8_t *current_window;          /* 0x00E38DDA */
    uint8_t *dialog_mode;             /* 0x00D3B1C0 */
    uint32_t *final_state;            /* 0x00F53F2C */
    uint8_t *redraw;                  /* 0x00E38DCA */
    const PharaohEditorValidationOperations *operations;
} PharaohEditorValidationMap;

bool pharaoh_editor_validate_terrain_kinds(
    const PharaohEditorValidationMap *map); /* 0x004EC360 */
bool pharaoh_editor_validate_road_points(
    const PharaohEditorValidationMap *map); /* 0x004095C0 */
bool pharaoh_editor_validate_allowed_pair(
    const PharaohEditorValidationMap *map); /* 0x00409650 */
bool pharaoh_editor_validate_road_pair(
    const PharaohEditorValidationMap *map); /* 0x004096E0 */
bool pharaoh_editor_validate_allowed_points(
    const PharaohEditorValidationMap *map); /* 0x00409760 */
bool pharaoh_editor_validate_second_road_points(
    const PharaohEditorValidationMap *map); /* 0x004097C0 */
void pharaoh_editor_validate_and_commit(
    const PharaohEditorValidationMap *map); /* 0x00409830 */

#endif
