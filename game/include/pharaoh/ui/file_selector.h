#ifndef PHARAOH_UI_FILE_SELECTOR_H
#define PHARAOH_UI_FILE_SELECTOR_H

#include "pharaoh/runtime/file_list.h"

typedef struct PharaohFileSelectorState {
    PharaohFileList *files; /* 0x006057C8, regular list */
    int32_t *file_count; /* 0x006059F8 */
    uint32_t *first_visible; /* 0x006059F4 */
    uint32_t *selected_file; /* 0x006059F0 */
    /* D3B1B3. Not a selection flag: the OK handler 0x004099B0 sets it to 100
       when the chosen file cannot be opened, and the window 13 draw
       0x00532340 shows the red notice title while it counts down. Every
       other native writer only clears it. */
    uint8_t *selection_active; /* 0x00D3B1B3 */
    uint32_t *slot_6059ec; /* 0x006059EC */
    uint32_t *slot_e36efc; /* 0x00E36EFC */
    char *family_directory; /* 0x00EADEA4, output of 0x005169C0 */
    const char *player_name; /* 0x00E38E74 */
} PharaohFileSelectorState;

/* Complete004CDFF0. The native first argument is unused. Filename loading,
   first-dot removal, case-insensitive sorting and final stores use real C. */
void pharaoh_file_selector_initialize(PharaohFileSelectorState *,uint8_t maps);

#endif
