#include "pharaoh/editor/navigation_buttons.h"

static void open_screen(PharaohEditorNavigationState *state, uint8_t screen)
{
    *state->current_screen = screen;
    *state->redraw_requested = 1;
}

void pharaoh_editor_open_flood(PharaohEditorNavigationState *state)
{
    open_screen(state, 0x19);
}

void pharaoh_editor_open_allowed_buildings(
    PharaohEditorNavigationState *state)
{
    open_screen(state, 0x1b);
}

void pharaoh_editor_open_win_criteria(PharaohEditorNavigationState *state)
{
    open_screen(state, 0x1c);
}

void pharaoh_editor_open_settings(PharaohEditorNavigationState *state)
{
    open_screen(state, 0x25);
}

void pharaoh_editor_settings_milestone(PharaohEditorNavigationState *state)
{
    pharaoh_editor_numeric_show(state->numeric_dialog, 300, 100,
        PHARAOH_EDITOR_NUMERIC_INT32, 0, 0,
        &state->milestones[state->button_parameter],
        PHARAOH_EDITOR_NUMERIC_PLAIN);
    *state->redraw_requested = 1;
}

void pharaoh_editor_settings_start_year(
    PharaohEditorNavigationState *state)
{
    open_screen(state, 0x16);
}

/* Initial flood season: 150..255 days in steps of 15, wrapping to 150. */
void pharaoh_editor_flood_cycle_season(PharaohEditorNavigationState *state)
{
    int32_t step = state->flood->initial_season / 15 - 9;
    if (step < 0 || step > 7) step = 0;
    state->flood->initial_season = (step * 3 + 30) * 5;
}

/* Initial flood duration: 60, 90 or 120 days. */
void pharaoh_editor_flood_cycle_duration(PharaohEditorNavigationState *state)
{
    int32_t step = state->flood->initial_duration / 30 + 1;
    if (step > 4) step = 2;
    state->flood->initial_duration = step * 30;
}

/* Initial flood quality: 0..100 in steps of 20. */
void pharaoh_editor_flood_cycle_quality(PharaohEditorNavigationState *state)
{
    int32_t quality = state->flood->initial_quality + 20;
    if (quality > 100) quality = 0;
    state->flood->initial_quality = quality;
}

void pharaoh_editor_start_year_open_input(PharaohEditorNavigationState *state)
{
    pharaoh_editor_numeric_show(state->numeric_dialog, 240, 180,
        PHARAOH_EDITOR_NUMERIC_INT16, 0, state->start_year, 0,
        PHARAOH_EDITOR_NUMERIC_PLAIN);
    *state->redraw_requested = 1;
}

/* Negative years are BC. */
void pharaoh_editor_start_year_toggle_era(PharaohEditorNavigationState *state)
{
    *state->redraw_requested = 1;
    *state->start_year = (int16_t)(0u - (uint32_t)(uint16_t)*state->start_year);
}

/* Button parameter 1 steps back, 0 forward, through briefing images 0..26. */
void pharaoh_editor_brief_image_cycle(PharaohEditorNavigationState *state)
{
    if (state->button_parameter == 1) --*state->brief_image;
    else if (state->button_parameter == 0) ++*state->brief_image;
    if (*state->brief_image < 0) *state->brief_image = 26;
    else if (*state->brief_image > 26) *state->brief_image = 0;
    *state->redraw_requested = 1;
}

/* Complete C translation of native 0x0040CE70: a resource no city trades
   shows popup 0x2E; otherwise the numeric dialog edits its buy or sell
   price. */
void pharaoh_editor_trade_price_edit(const PharaohEditorTradePriceButtons *b)
{
    const int32_t resource = b->resources[*b->row];
    if (b->sells(b->user_data, resource) == 0 &&
        b->buys(b->user_data, resource) == 0) {
        b->open_popup(b->user_data, 0x2e, b->no_operation, 1);
        *b->redraw_requested = 1;
        return;
    }
    b->numeric_show(b->user_data, *b->origin_x + 0x2d, *b->origin_y + 0x2d,
        4, NULL, NULL, &b->prices[*b->button_parameter + resource * 2], 0);
    *b->redraw_requested = 1;
}

/* Complete C translation of native 0x0040CEF0: every listed resource gets
   its default buy and sell price. */
void pharaoh_editor_trade_prices_reset(const PharaohEditorTradePriceButtons *b)
{
    for (int32_t i = 0; i < 36; ++i) {
        const int32_t resource = b->resources[i];
        b->prices[resource * 2] = b->default_prices[resource * 2];
        b->prices[resource * 2 + 1] = b->default_prices[resource * 2 + 1];
    }
}
