#include "ui/FileSelector.h"
#include "ui/PlayerSelection.h"
#include "runtime/FileExtensionOperations.h"

#include <string.h>

static void CopyNativeString(char *destination, const char *source)
{
    memcpy(destination, source, strlen(source) + 1u);
}

void FileSelectorInitialize(FileSelectorState *state,
    uint8_t maps)
{
    if (maps == 0) {
        char pattern[260];
        CopyNativeString(pattern, PlayerDirectoryPath(
            state->familyDirectory, state->playerName));
        CopyNativeString(pattern + strlen(pattern), "\\*.sav");
        (void)FileListLoad(state->files, pattern, 0);
    } else {
        (void)FileListLoad(state->files, "maps\\*.map", 0);
    }
    *state->fileCount = state->files->count;
    for (int32_t index = 0; index < *state->fileCount; ++index) {
        /* This native parent inlines the regular-list lookup, without the
           campaign-name branch of0041E010. Invalid backing is not repaired. */
        char *const name = (char *)FileListName(state->files, index);
        FileRemoveExtension(name);
    }
    FileListSort(state->files);
    *state->firstVisible = 0;
    *state->selectedFile = 0;
    *state->selectionActive = 0;
    *state->scrollMode = 0;
    *state->unusedCell = 0;
}
