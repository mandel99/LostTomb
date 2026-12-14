#pragma once

#include "runtime/FileLoading.h"
#include "runtime/SettingsIni.h"
#include "runtime/TextLoading.h"

typedef struct GameDataLoadContext {
    const FileReadContext *files;
    const SettingsFile *settings;      /* 0x00E38E58 */
    TextSelection *textSelection;
    struct GameDataLoadState *state;   /* 0x005E05AC */
} GameDataLoadContext;

enum {
    GameDataPathBytes = 260
};

typedef struct GameDataLoadState {
    char fallbackPath[GameDataPathBytes];
} GameDataLoadState;

#define GameDataLoadStateInitializer { "C:\\" }

int32_t GameDataFileSizeFromOffset(
    const GameDataLoadContext *context, const char *filename,
    int32_t offset);
int32_t LoadGameData(const GameDataLoadContext *context,
                               const char *filename, void *destination,
                               int32_t skipBytes);
