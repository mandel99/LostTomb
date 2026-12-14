#pragma once

#include "runtime/FileList.h"

typedef struct FileSelectorState {
    FileList *files; /* 0x006057C8, regular list */
    int32_t *fileCount; /* 0x006059F8 */
    uint32_t *firstVisible; /* 0x006059F4 */
    uint32_t *selectedFile; /* 0x006059F0 */
    /* D3B1B3. Not a selection flag: the OK handler 0x004099B0 sets it to 100
       when the chosen file cannot be opened, and the window 13 draw
       0x00532340 shows the red notice title while it counts down. Every
       other native writer only clears it. */
    uint8_t *selectionActive; /* 0x00D3B1B3 */
    uint32_t *slot6059ec; /* 0x006059EC */
    uint32_t *slotE36efc; /* 0x00E36EFC */
    char *familyDirectory; /* 0x00EADEA4, output of 0x005169C0 */
    const char *playerName; /* 0x00E38E74 */
} FileSelectorState;

/* Complete004CDFF0. The native first argument is unused. Filename loading,
   first-dot removal, case-insensitive sorting and final stores use real C. */
void FileSelectorInitialize(FileSelectorState *,uint8_t maps);
