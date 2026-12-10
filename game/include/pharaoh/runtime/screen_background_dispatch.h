#ifndef PHARAOH_RUNTIME_SCREEN_BACKGROUND_DISPATCH_H
#define PHARAOH_RUNTIME_SCREEN_BACKGROUND_DISPATCH_H

#include "pharaoh/ui/title_menu_background.h"
#include "pharaoh/ui/menu_screens.h"

#include <stdint.h>

typedef enum PharaohScreenBackgroundAction {
    PHARAOH_SCREEN_BACKGROUND_SIDEBAR, /* 0x0051E990 */
    PHARAOH_SCREEN_BACKGROUND_INTERMEZZO, /* 0x0041A850 */
    PHARAOH_SCREEN_BACKGROUND_MESSAGE_DIALOG, /* 0x004C5CC0 */
    PHARAOH_SCREEN_BACKGROUND_BUILD_MENU, /* 0x0051FFD0 */
    PHARAOH_SCREEN_BACKGROUND_ADVISORS, /* 0x00520EA0 */
    PHARAOH_SCREEN_BACKGROUND_OVERLAY_MENU, /* 0x005208C0 */
    PHARAOH_SCREEN_BACKGROUND_BUILDING_INFO, /* 0x004F8E60 */
    PHARAOH_SCREEN_BACKGROUND_FILE_DIALOG, /* 0x00532340 */
    PHARAOH_SCREEN_BACKGROUND_MAP_FILE_DIALOG, /* 0x005325F0 */
    PHARAOH_SCREEN_BACKGROUND_MESSAGE_LIST, /* 0x004E1870 */
    PHARAOH_SCREEN_BACKGROUND_EMPIRE, /* 0x0052D4D0 */
    PHARAOH_SCREEN_BACKGROUND_EDITOR_EMPIRE, /* 0x0052D4E0 */
    PHARAOH_SCREEN_BACKGROUND_MISSION_SELECTION, /* 0x0041C2D0 */
    PHARAOH_SCREEN_BACKGROUND_TOOLTIP, /* 0x004CAF10 */
    PHARAOH_SCREEN_BACKGROUND_CITY_INTRO, /* 0x00525B90 */
    PHARAOH_SCREEN_BACKGROUND_ADVISOR, /* 0x00520F40 */
    PHARAOH_SCREEN_BACKGROUND_ADVISOR_TRADE, /* 0x00559E10 */
    PHARAOH_SCREEN_FOREGROUND_ADVISOR_TRADE, /* 0x0055A0E0 */
    PHARAOH_SCREEN_BACKGROUND_ADVISOR_LABOR, /* 0x00521080 */
    PHARAOH_SCREEN_FOREGROUND_ADVISOR_LABOR, /* 0x005215D0 */
    PHARAOH_SCREEN_BACKGROUND_LABOR_PRIORITY, /* 0x00521800 */
    PHARAOH_SCREEN_BACKGROUND_FESTIVAL_DIALOG, /* 0x00529320 */
    PHARAOH_SCREEN_BACKGROUND_SET_SALARY, /* 0x00524E20 */
    PHARAOH_SCREEN_BACKGROUND_DONATE_TO_CITY, /* 0x005250F0 */
    PHARAOH_SCREEN_BACKGROUND_SEND_GIFT, /* 0x005255A0 */
    PHARAOH_SCREEN_BACKGROUND_PLAYER_SELECTION, /* 0x00516630 */
    PHARAOH_SCREEN_BACKGROUND_MAIN_MENU, /* 0x004CB4D0 */
    PHARAOH_SCREEN_BACKGROUND_VICTORY, /* 0x004194C0 */
    PHARAOH_SCREEN_BACKGROUND_MISSION_CHOICE, /* 0x0041AAA0 */
    PHARAOH_SCREEN_BACKGROUND_BRIEFING, /* 0x0041A180 */
    PHARAOH_SCREEN_BACKGROUND_NAME_INPUT, /* 0x00520B60 */
    PHARAOH_SCREEN_BACKGROUND_END_PICTURE_1, /* 0x00417E80 */
    PHARAOH_SCREEN_BACKGROUND_END_PICTURE_2, /* 0x00417EB0 */
    PHARAOH_SCREEN_BACKGROUND_END_PICTURE_3, /* 0x00417EE0 */
    PHARAOH_SCREEN_BACKGROUND_END_PICTURE_FINAL, /* 0x00417F10 */
    PHARAOH_SCREEN_BACKGROUND_LOGO, /* 0x00520E00 */
    PHARAOH_SCREEN_BACKGROUND_MAP_SELECTION, /* 0x0041E5C0 */
    PHARAOH_SCREEN_BACKGROUND_DISPLAY_MODE_CONFIRMATION, /* 0x00534540 */
    PHARAOH_SCREEN_BACKGROUND_POPUP_DIALOG, /* 0x00425570 */
    PHARAOH_SCREEN_BACKGROUND_VICTORY_DIALOG, /* 0x004191F0 */
    PHARAOH_SCREEN_BACKGROUND_BURIAL_PROVISIONS, /* 0x00537940 */
    PHARAOH_SCREEN_BACKGROUND_ADVISOR_COMMENT, /* 0x00538050 */
    PHARAOH_SCREEN_BACKGROUND_ADVISOR_TEXT, /* 0x00538850 */
    PHARAOH_SCREEN_BACKGROUND_NAME_LIST, /* 0x00520D00 */
    PHARAOH_SCREEN_BACKGROUND_HOLD_FESTIVAL, /* 0x00516080 */
    PHARAOH_SCREEN_BACKGROUND_HIGH_SCORES, /* 0x004C5660 */
    PHARAOH_SCREEN_BACKGROUND_LOADING /* 0x00520AF0 */
} PharaohScreenBackgroundAction;

typedef struct PharaohScreenBackgroundDispatchOperations {
    void *user_data;
    void (*draw_action)(void *user_data,
        PharaohScreenBackgroundAction action);
    void (*draw_select_list)(void *user_data, int32_t x, int32_t y,
        int32_t rows);
    void (*set_initial_dispatch_training)(void *user_data,
        int32_t enabled);
} PharaohScreenBackgroundDispatchOperations;

typedef struct PharaohScreenBackgroundDispatchContext {
    uint8_t *redraw_requested; /* 0x00E38DCA */
    int32_t tooltip_window_override_active; /* 0x00D3A6E4 */
    uint32_t tooltip_window_override_id; /* 0x00D3A6C4 */
    uint8_t current_window_id; /* 0x00E38DDA */
    int32_t select_list_x; /* 0x00605954 */
    int32_t select_list_y; /* 0x0060594C */
    int32_t select_list_rows; /* 0x00605950 */
    const PharaohTitleMenuBackgroundContext *title_menu_background;
    const PharaohMenuScreenContext *logo_screen;
    const PharaohScreenBackgroundDispatchOperations *operations;
} PharaohScreenBackgroundDispatchContext;

/* Original Pharaoh.exe entry 0x004D71C0. The action callbacks must be bound
   to the corresponding typed draw owners by the runtime host. Window 0 and
   logo window 0x3C call their typed C owners directly. */
void pharaoh_screen_background_dispatch(
    const PharaohScreenBackgroundDispatchContext *context,
    int32_t force_redraw);

#endif
