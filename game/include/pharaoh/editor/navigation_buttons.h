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

#endif
