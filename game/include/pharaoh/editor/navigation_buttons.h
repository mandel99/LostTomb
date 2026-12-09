#ifndef PHARAOH_EDITOR_NAVIGATION_BUTTONS_H
#define PHARAOH_EDITOR_NAVIGATION_BUTTONS_H

#include <stdint.h>

#include "pharaoh/editor/numeric_dialog.h"
#include "pharaoh/simulation/flood_settings.h"

typedef struct PharaohEditorNavigationState {
    int32_t button_parameter;   /* 0x00D3B198 */
    int32_t *milestones;        /* 0x00784C98 */
    uint8_t *current_screen;    /* 0x00E38DDA */
    uint8_t *redraw_requested;  /* 0x00E38DCA */
    PharaohEditorNumericDialog *numeric_dialog;
    PharaohFloodplainSettings *flood; /* 0x00D38360 */
    int16_t *start_year;        /* 0x007848D8 */
    int16_t *brief_image;       /* 0x00784B5E */
} PharaohEditorNavigationState;

/* Complete typed translations of native 0x00408C20, 0x00408CD0,
   0x00408F00, 0x00409390, 0x004093A0 and 0x004093D0. */
void pharaoh_editor_open_flood(PharaohEditorNavigationState *state);
void pharaoh_editor_open_allowed_buildings(
    PharaohEditorNavigationState *state);
void pharaoh_editor_open_win_criteria(PharaohEditorNavigationState *state);
void pharaoh_editor_open_settings(PharaohEditorNavigationState *state);
void pharaoh_editor_settings_milestone(PharaohEditorNavigationState *state);
void pharaoh_editor_settings_start_year(
    PharaohEditorNavigationState *state);
/* The flood screen's three cycling buttons. */
void pharaoh_editor_flood_cycle_season(PharaohEditorNavigationState *state); /* 0x00408C30 */
void pharaoh_editor_flood_cycle_duration(PharaohEditorNavigationState *state); /* 0x00408C70 */
void pharaoh_editor_flood_cycle_quality(PharaohEditorNavigationState *state); /* 0x00408CB0 */
/* The settings screen's start year input, era toggle and briefing image. */
void pharaoh_editor_start_year_open_input(PharaohEditorNavigationState *state); /* 0x004093E0 */
void pharaoh_editor_start_year_toggle_era(PharaohEditorNavigationState *state); /* 0x00409410 */
void pharaoh_editor_brief_image_cycle(PharaohEditorNavigationState *state); /* 0x00409430 */

/* The editor's trade price buttons. */
typedef struct PharaohEditorTradePriceButtons {
    const int32_t *row;               /* 0x00D3B194 */
    const int32_t *button_parameter;  /* 0x00D3B198: 0 buy, 1 sell */
    const int32_t *resources;         /* 0x005760BC, 36 resources */
    int32_t *prices;                  /* 0x005D2C48, {buy, sell} rows */
    const int32_t *default_prices;    /* 0x005D2D68, {buy, sell} rows */
    const int32_t *origin_x;          /* 0x00E38DA8 */
    const int32_t *origin_y;          /* 0x00E38DA4 */
    uint8_t *redraw_requested;        /* 0x00E38DCA */
    const void *no_operation;         /* the empty popup callback, native 0051F780 */
    void *user_data;
    int32_t (*sells)(void *, int32_t resource);                           /* 0x00443A80 */
    int32_t (*buys)(void *, int32_t resource);                            /* 0x00443AD0 */
    void (*open_popup)(void *, int32_t key, const void *callback, int32_t mode); /* 0x004264D0 */
    void (*numeric_show)(void *user_data, int32_t x, int32_t y,          /* 0x00403790 */
        int32_t width, uint8_t *target8, int16_t *target16, int32_t *target32,
        int32_t mode);
} PharaohEditorTradePriceButtons;

void pharaoh_editor_trade_price_edit(const PharaohEditorTradePriceButtons *b); /* 0x0040CE70 */
void pharaoh_editor_trade_prices_reset(const PharaohEditorTradePriceButtons *b); /* 0x0040CEF0 */

#endif
