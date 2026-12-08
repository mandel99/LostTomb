#ifndef PHARAOH_UI_TABLE_ACTIONS_H
#define PHARAOH_UI_TABLE_ACTIONS_H

#include <stdint.h>

typedef struct PharaohMenuTablePlayer {
    uint32_t value_0;
    uint32_t value_1;
    uint32_t value_2;
    uint32_t adjustable;
} PharaohMenuTablePlayer;

/* player is the current player's cells at 0x00EA600C in its 0x49D8-byte
   player record (0x00EA1870 + 0x49D8 * current player 0x00EAAC28). */
typedef struct PharaohMenuTableState {
    PharaohMenuTablePlayer *player;
    uint32_t selected_value; /* 0x00E39080 */
    uint32_t global_value;
    uint8_t current_screen; /* 0x00E38DDA */
    uint8_t redraw_requested; /* 0x00E38DCA */
    void (*refresh_table)(void *user_data);
    void (*run_secondary_action)(void *user_data);
    void *user_data;
} PharaohMenuTableState;

void pharaoh_menu_table_reset(PharaohMenuTableState *state);
void pharaoh_menu_table_secondary(PharaohMenuTableState *state);
void pharaoh_menu_table_decrement(PharaohMenuTableState *state);

#endif
