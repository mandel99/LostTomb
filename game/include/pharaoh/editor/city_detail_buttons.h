#ifndef PHARAOH_EDITOR_CITY_DETAIL_BUTTONS_H
#define PHARAOH_EDITOR_CITY_DETAIL_BUTTONS_H

#include <stdint.h>

enum {
    PHARAOH_EDITOR_CITY_COUNT = 200,
    PHARAOH_EDITOR_RESOURCE_COUNT = 35
};

typedef struct PharaohEditorCityRecord {
    uint8_t bytes[98];
} PharaohEditorCityRecord;

typedef void (*PharaohEditorCityCompletion)(void);

typedef struct PharaohEditorCityDetailState {
    PharaohEditorCityRecord *cities; /* 0x0077F748 */
    int32_t selected_city; /* 0x0077591C */
    int32_t cursor_y; /* 0x00E38DAC */
    uint8_t alternate_text; /* 0x00E39088 */
    int32_t selection_active; /* 0x005D2A2C */
    uint8_t current_window; /* 0x00E38DDA */
    uint8_t redraw_requested; /* 0x00E38DCA */
    uint32_t *resources; /* 0x00705650, 16 entries */
    void (*select_list_open)(void *user_data, int32_t x, int32_t y, /* 0x00403C00 */
        int32_t count, int32_t group, int32_t text_base, uint8_t *target8,
        int16_t *target16, int32_t *target32, int32_t use, int32_t target_kind,
        uint8_t keep_items, void *on_choose, uint8_t in_editor, int32_t rows,
        int32_t heading);
    void (*numeric_show)(void *user_data, int32_t x, int32_t y, /* 0x00403790 */
        int32_t width, uint8_t *target8, int16_t *target16, int32_t *target32,
        int32_t mode);
    void (*numeric_show_int8)(void *user_data, int32_t x, int32_t y, /* 0x004038E0 */
        uint8_t *target, PharaohEditorCityCompletion completion);
    PharaohEditorCityCompletion route_clamp; /* 0x004084B0, completion of the route input */
    int32_t (*trade_amount)(void *user_data, int32_t city, /* 0x00444A00 */
        int32_t resource);
    int32_t (*city_sells)(void *user_data, int32_t city, /* 0x00443000 */
        int32_t resource);
    int32_t (*city_buys)(void *user_data, int32_t city, /* 0x00443040 */
        int32_t resource);
    void (*permission_set)(void *user_data, int32_t city, /* 0x00444A40 */
        int32_t resource, int32_t value);
    void *user_data;
} PharaohEditorCityDetailState;

void pharaoh_editor_city_open_name(PharaohEditorCityDetailState *state); /* 0x004082D0 */
void pharaoh_editor_city_open_text(PharaohEditorCityDetailState *state); /* 0x00408340 */
void pharaoh_editor_city_cycle_type(PharaohEditorCityDetailState *state); /* 0x004083F0 */
void pharaoh_editor_city_open_alt_text(PharaohEditorCityDetailState *state); /* 0x00408440 */
void pharaoh_editor_city_open_route(PharaohEditorCityDetailState *state); /* 0x004084E0 */
void pharaoh_editor_city_open_value(PharaohEditorCityDetailState *state); /* 0x004085B0 */
void pharaoh_editor_city_open_invasion_path(PharaohEditorCityDetailState *state); /* 0x00408A00 */
void pharaoh_editor_city_open_invasion_years(PharaohEditorCityDetailState *state); /* 0x00408A60 */
void pharaoh_editor_city_normalize_permissions(
    PharaohEditorCityDetailState *state);
void pharaoh_editor_city_show_resources(PharaohEditorCityDetailState *state);

#endif
