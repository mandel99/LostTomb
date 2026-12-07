#ifndef PHARAOH_UI_ADVISOR_WINDOWS_H
#define PHARAOH_UI_ADVISOR_WINDOWS_H

#include "pharaoh/ui/window_draw_operations.h"

enum { PHARAOH_ADVISOR_BUTTON_COUNT = 14 };

typedef struct PharaohAdvisorFrameContext {
    const PharaohWindowGlobals *g;
    const PharaohWindowDrawOperations *o;
    int32_t *view_x, *view_width, *view_y, *view_height; /* 0x00D3B56C/74/68/70 */
    const int32_t *background_image;   /* 0x00F55C0C */
    const int32_t *button_bar_image;   /* 0x00F5691C */
    const int32_t *button_highlight_image; /* 0x00F56914 */
    PharaohImageButtonRecord *buttons; /* 0x005F8320, 14 records */
    const uint8_t *advisor_available;  /* 0x006FDC88, indexed by button parameter */
    const int32_t *current_advisor;    /* 0x00605A44 */
    /* Per-advisor draw entry points 1..14: 0x00521080, 0x00521B50, 0x00522E10,
       0x00523EA0, 0x004F6AF0, 0x00559E10, 0x00525CB0, 0x00527BF0, 0x00528360,
       0x00528950, 0x005298E0, 0x0052A250, 0x0052C570, 0x0052B520. */
    void (*draw_advisor[15])(void *user_data);
    void *user_data;
} PharaohAdvisorFrameContext;

/* Native 0x00520F40: centre the 1024x768 view, draw background and the
   advisor button bar with the current advisor highlight. */
void pharaoh_advisor_frame_draw(const PharaohAdvisorFrameContext *c);
/* Native 0x00520EA0: frame, then the current advisor's page. */
void pharaoh_advisor_window_draw(const PharaohAdvisorFrameContext *c);

typedef struct PharaohLaborAdvisorContext {
    const PharaohWindowGlobals *g;
    const PharaohWindowDrawOperations *o;
    const uint8_t *players;            /* 0x00EA1870, stride 0x49D8 */
    const uint32_t *current_player;    /* 0x00EAAC28 */
    const int32_t *portrait_image;     /* 0x00F5681C */
    const int32_t *priority_image;     /* 0x00F5670C */
    const int32_t *selected_category;  /* 0x00605988 */
    const uint8_t *keyboard_focus;     /* 0x00E38DDA */
    const int32_t *priority_limit;     /* 0x00605984 */
    const char *space_text;          /* 0x0057C048 " " */
    const char *percent_close_text;  /* 0x005F89D4 "%)" */
    const char *space_close_text;    /* 0x005F89D0 " )" */
    const char *deben_text;          /* 0x005E03EC " Db" */
    int32_t (*wage_bonus)(void *user_data); /* 0x004C38F0 */
    void *user_data;
} PharaohLaborAdvisorContext;

/* Native 0x00521080 (labor advisor page), 0x005215D0 (category rows),
   0x00521800 (priority popup) and 0x005219C0 (priority popup focus). */
void pharaoh_labor_advisor_draw(const PharaohLaborAdvisorContext *c);
void pharaoh_labor_advisor_draw_categories(const PharaohLaborAdvisorContext *c);
void pharaoh_labor_priority_popup_draw(const PharaohLaborAdvisorContext *c);
void pharaoh_labor_priority_popup_draw_focus(const PharaohLaborAdvisorContext *c);

#endif
