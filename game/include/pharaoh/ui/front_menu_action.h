#ifndef PHARAOH_UI_FRONT_MENU_ACTION_H
#define PHARAOH_UI_FRONT_MENU_ACTION_H

#include "pharaoh/ui/generic_button_input.h"

#include <stdint.h>

typedef struct PharaohFrontMenuActionState {
    const PharaohGenericButtonInputState *input_state;
    uint8_t *action_active;                          /* 0x00E38EA8 */
    uint32_t *menu_action_reset;                     /* 0x005D2A2C */
    uint32_t *continue_campaign_pending;             /* 0x00F53F78 */
    uint32_t *campaign_flow_mode;                    /* 0x00E38EBC */
    uint32_t *map_selection_returns_to_front_menu;   /* 0x00605A3C */
    uint8_t *save_selection_mode;                    /* 0x00E38E60 */
    uint32_t *map_selection_campaign_mode;           /* 0x00704DB0 */
    uint32_t *map_selection_mode;                    /* 0x00704DAC */
    uint8_t *current_window_id;                      /* 0x00E38DDA */
    void *const *window;                             /* 0x00E39140 */
    const char *open_operation;                      /* 0x005761D8 "open" */
    const char *support_website;                     /* 0x0057BFB0 */
} PharaohFrontMenuActionState;

typedef struct PharaohFrontMenuActionOperations {
    void *user_data;
    void (*open_player_selection)(void *user_data);     /* 0x00516BB0 */
    int32_t (*show_window)(void *user_data, void *window, int32_t command); /* IAT 0x0056F178 */
    uintptr_t (*shell_execute)(void *user_data, void *window, const char *operation, const char *filename, const char *parameters, const char *directory, int32_t show); /* IAT 0x0056F16C */
    void (*open_custom_map_selection)(void *user_data); /* 0x0041F870 */
    void (*open_high_scores)(void *user_data);          /* 0x004C5920 */
    int32_t (*post_message)(void *user_data, void *window, uint32_t message, uintptr_t wparam, intptr_t lparam); /* IAT 0x0056F174 */
} PharaohFrontMenuActionOperations;

typedef struct PharaohFrontMenuActionContext {
    PharaohFrontMenuActionState *state;
    const PharaohFrontMenuActionOperations *operations;
} PharaohFrontMenuActionContext;

typedef struct PharaohFrontMenuExitState {
    uint8_t *mouse_button_bits;
    uint8_t *post_close_requested;
    uint8_t *redraw_request;
} PharaohFrontMenuExitState;

typedef struct PharaohFrontMenuExitOperations {
    void *user_data;
    void (*stop_video)(void *user_data);
    const char *(*select_body_text)(void *user_data, int32_t group,
        int32_t entry);
    const char *(*select_title_text)(void *user_data, int32_t group,
        int32_t entry);
    int32_t (*show_message_box)(void *user_data, const char *title,
        const char *body, uint32_t type);
} PharaohFrontMenuExitOperations;

/* Dispatches the five native front-menu action IDs using typed game/platform
   operations supplied by the owning runtime. */
void pharaoh_front_menu_dispatch_action(void *user_data);

/* The native secondary callback performs no work. */
void pharaoh_front_menu_ignore_secondary_action(void *user_data);

/* Native VK_ESCAPE branch used by front-menu action 4. */
void pharaoh_front_menu_confirm_exit(PharaohFrontMenuExitState *state,
    const PharaohFrontMenuExitOperations *operations);

#endif
