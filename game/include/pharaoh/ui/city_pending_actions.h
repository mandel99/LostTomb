#ifndef PHARAOH_UI_CITY_PENDING_ACTIONS_H
#define PHARAOH_UI_CITY_PENDING_ACTIONS_H

#include "pharaoh/ui/city_ingame_dispatch.h"
#include "pharaoh/runtime/screen_background_dispatch.h"
#include "pharaoh/ui/sidebar_background.h"
#include "pharaoh/ui/sidebar_content.h"
#include "pharaoh/ui/ui_text_layout.h"
#include "pharaoh/rendering/city_render.h"

typedef struct PharaohCityProblemFormation {
    uint8_t state, reserved_01[0x2e - 1];
    int16_t x, y;
    uint8_t reserved_32[0x42 - 0x32], flag_42;
    uint8_t reserved_43[0x69 - 0x43], flag_69;
    uint8_t reserved_6a[0x88 - 0x6a];
    int16_t problem_key;
    uint8_t reserved_8a[0x90 - 0x8a];
} PharaohCityProblemFormation;

typedef struct PharaohCityPendingMessageContext {
    PharaohMenuMessageRecord *messages; /* 0x00E95228, 1000 records */
    PharaohMenuMessageRecord *swap; /* 0x00E951F8 */
    int32_t *selected_message; /* 0x00E951E4 */
    int32_t *message_count; /* 0x00E951EC */
    int32_t *scroll_limit; /* 0x00E9511C */
    int32_t *scroll_index; /* 0x00E95120 */
    const PharaohCityMessageMediaLayout *layouts; /* 0x00E209B8, 80-byte records */
    const PharaohCityProblemFormation *formations; /* 0x00BCB9C8, 50 records */
    const int32_t *grid_origin; /* 0x00BCA2D8 */
    const int32_t *current_year; /* 0x0078D7BC */
    uint32_t *problem_index; /* 0x00E951D4 */
    uint32_t *problem_count; /* 0x00E951D8 */
    uint32_t *last_problem_clock; /* 0x00E951D0 */
    const uint32_t *button_parameter; /* 0x00D3B198 */
    const PharaohGameTickGateOperations *clock;
    PharaohCityViewContext *view;
    int32_t *focus_x; /* 0x00D3B4E4 tile focus result */
    int32_t *focus_y; /* 0x00D3B4E0 */
    uint8_t *current_window; /* 0x00E38DDA */
    uint8_t *redraw; /* 0x00E38DCA */
    /* Message list window cells of the row buttons 0x004E21D0/0x004E2300. */
    int32_t *list_selected; /* 0x00E951E8 */
    int32_t *thumb_dragged; /* 0x00E95118 */
    /* D3B170/D3B16C/D3B174/D3B178, E951DC, the category D3A6E8 and the
       dialog 0x004C5BF0 the row opens. */
    const PharaohCityMessageQueueContext *queue;
} PharaohCityPendingMessageContext;

uint32_t pharaoh_city_problem_group_tile(const PharaohCityPendingMessageContext *,
    int32_t key); /* 4B80B0 */
void pharaoh_city_messages_sort(const PharaohCityPendingMessageContext *); /* 4E1640 */
void pharaoh_city_message_list_open(const PharaohCityPendingMessageContext *); /* 4E1620 */
void pharaoh_city_sidebar_messages(const PharaohCityPendingMessageContext *); /* 406020 */
/* Message list window buttons; the row index is E95120 plus D3B198. */
void pharaoh_city_message_list_scroll(const PharaohCityPendingMessageContext *); /* 4E2160 */
void pharaoh_city_message_list_help(const PharaohCityPendingMessageContext *); /* 4E21B0 */
void pharaoh_city_message_list_open_row(const PharaohCityPendingMessageContext *); /* 4E21D0 */
void pharaoh_city_message_list_delete_read(const PharaohCityPendingMessageContext *); /* 4E2290 */
void pharaoh_city_message_list_delete_row(const PharaohCityPendingMessageContext *); /* 4E2300 */
void pharaoh_city_problem_locate(const PharaohCityPendingMessageContext *); /* 4E23E0 */
void pharaoh_city_sidebar_problem(const PharaohCityPendingMessageContext *); /* 406030 */

typedef struct PharaohCityBuildPopupDrawContext {
    PharaohBuildMenuContext *menu;
    const int32_t *expanded_x, *collapsed_x, *collapsed;
    const int32_t *count, *y_offset, *focused_button;
    /* Native784CB0 is read as DWORD for nonzero animal rows and BYTE for row0. */
    const int32_t *climate;
    const int32_t *normal_font_id, *focused_font_id; /* 0x00F56F8C/F56F94 */
    const PharaohBitmapFont *normal_font, *focused_font;
    const int16_t *goal_definition_ids; /* 0x00784DE0 */
    const PharaohBuildingModelRecord *models;
    const PharaohUiTextLayoutContext *text;
    const PharaohLabelRenderer *labels;
    const int32_t *origin_x, *origin_y;
    const uint8_t *window_id; /* 0x00E38DDA */
    const int32_t *window_seven_layout_base; /* 0x00605A44 */
    int32_t *menu_animation; /* 0x00F53F30, label animation counter 8 (array 0x00F53F10) */
    const char *money_postfix;
    /* Optional: receives PHARAOH_POPUP_SKIP_* bits for rows or layers left undrawn. */
    uint32_t *skip_reasons;
} PharaohCityBuildPopupDrawContext;

enum {
    PHARAOH_POPUP_SKIP_FONT = 1u,       /* normal or focused font not bound */
    PHARAOH_POPUP_SKIP_CLIMATE = 2u,    /* climate 784CB0 (category 37) */
    PHARAOH_POPUP_SKIP_GOALS = 4u,      /* goal definitions 784DE0 (category 28) */
    PHARAOH_POPUP_SKIP_SUPPLY = 8u,     /* supply or monuments (category 36) */
    PHARAOH_POPUP_SKIP_MODELS = 16u,    /* building model table */
    PHARAOH_POPUP_SKIP_POSTFIX = 32u,   /* money postfix string */
    PHARAOH_POPUP_SKIP_LABEL = 64u,     /* label renderer (strip only) */
    PHARAOH_POPUP_SKIP_SHARED = 128u    /* a shared member is NULL: whole popup */
};

/* Complete 4D6480 uses the actual layout file, label strips and highlight
   drawing bindings already held by text/labels; it creates no renderer. */
void pharaoh_city_label_draw_animated_ui(const PharaohCityBuildPopupDrawContext *,
    int32_t id, int32_t x, int32_t y, int32_t width_blocks,
    int32_t force, int32_t type, int32_t origin_x, int32_t origin_y);
/* Returns the number of rows drawn (rows skipped by unbound members are not counted). */
int32_t pharaoh_city_build_popup_draw_foreground(
    const PharaohCityBuildPopupDrawContext *); /* 520000 */

typedef struct PharaohCityPendingBackgroundContext {
    const PharaohSidebarBackgroundState *sidebar;
    const PharaohSidebarBackgroundOperations *sidebar_operations;
    PharaohCityRenderContext *city;
    const PharaohCityBuildPopupDrawContext *popup;
    uint8_t *current_window; /* 0x00E38DDA */
    uint8_t *redraw; /* 0x00E38DCA */
    const uint32_t *modal_active; /* 0x00D3A6E4 */
    const uint32_t *modal_return_window; /* 0x00D3A6C4 */
} PharaohCityPendingBackgroundContext;

void pharaoh_city_build_popup_draw_background(
    const PharaohCityPendingBackgroundContext *); /* 51FFD0 */
/* Actual 4D71C0 prefix and windows1,2,6,18. Returns0 for a different selected
   window, leaving its dispatch to that real owner; not a full4D71C0 owner. */
uint8_t pharaoh_city_pending_draw_background(
    const PharaohCityPendingBackgroundContext *, int32_t force);

typedef struct PharaohCitySidebarSlideContext {
    const int32_t *frame_duration, *screen_width; /* 0x00E39104/E38DB0 */
    uint32_t *step; /* 0x00F53F7C, advanced value retained even past47 */
    int32_t *collapsed; /* 0x00F53F78 */
    const int32_t *offsets; /* all48 pinned DWORDs at0x005F8260 */
    const int32_t *collapsed_x, *expanded_x, *game_image_base; /* 0x00F53F60/F53F64/F567E4 */
    uint8_t *current_window, *ui_redraw; /* 0x00E38DDA/E38DC9 */
    PharaohCityViewContext *view;
    PharaohCityRenderContext *city;
    PharaohImageDrawContext *images;
    PharaohImageButtonDrawState *button_draw;
    PharaohSidebarContent *content;
    PharaohGraphicsPrimitives *graphics;
    const PharaohCityIngameButtonTables *buttons;
    const PharaohCityPendingBackgroundContext *background;
    /* Native 0051FDD4 finishes with the screen background dispatcher
       0x004D71C0(1). A host that leaves it NULL gets the pending subset. */
    const PharaohScreenBackgroundDispatchContext *screen_background;
} PharaohCitySidebarSlideContext;

/* Actual51FD60 algorithm. The terminal step runs the screen background
   dispatcher 0x004D71C0 with force 1 and returns 1; without a bound
   dispatcher it returns the pending subset's result (0 for a modal-selected
   window it does not draw). Ordinary Window2 producers finish into Window1. */
uint8_t pharaoh_city_sidebar_slide(const PharaohCitySidebarSlideContext *);

/* Exact4D8310 common input prefix and Window2's scroll-only branch.
   The already bound in-game context supplies the same real shared fields.
   Other windows are left untouched for their own dispatcher branch. */
void pharaoh_city_sidebar_slide_input(const PharaohCityIngameDispatchContext *);

#endif
