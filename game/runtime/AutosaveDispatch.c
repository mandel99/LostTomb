#include "runtime/AutosaveDispatch.h"

enum {
    AutosavePathCapacity = 100,
    AutosaveStateReplay = 0,
    AutosaveStateHistory = 2,
    AutosaveStateSaving = 1,
    AutosaveDisabledEventValue = 1
};

static const char autosavePathSeparator[] = "\\";
static const char autosaveReplayFilename[] = "autosave_replay.sav";
static const char autosaveHistoryFilename[] = "autosave_history.sav";
static const char autosaveFilename[] = "autosave.sav";

static char *CopyNativeString(char *destination, const char *source)
{
    do {
        *destination = *source;
        if (*source == '\0') {
            return destination;
        }
        ++destination;
        ++source;
    } while (1);
}

static char *AppendNativeString(char *destination, const char *source)
{
    while (*destination != '\0') {
        ++destination;
    }
    return CopyNativeString(destination, source);
}

void AutosaveDispatch(
    const AutosaveDispatchState *state,
    const AutosaveDispatchOperations *operations)
{
    int32_t saveState;
    const char *filename;
    char path[AutosavePathCapacity];
    char *pathEnd;

    if (*state->event54SuppressFlood ==
            AutosaveDisabledEventValue) {
        return;
    }

    saveState = *state->currentPlayerSaveState;
    if (saveState == AutosaveStateSaving) {
        return;
    }
    if (saveState == AutosaveStateHistory &&
        *state->saveStateBlocker != 0) {
        return;
    }

    if (*state->replaySaveMode == 1) {
        filename = saveState == AutosaveStateReplay
            ? autosaveReplayFilename
            : autosaveHistoryFilename;
    } else {
        filename = autosaveFilename;
    }

    *state->currentPlayerSaveState = AutosaveStateSaving;
    pathEnd = CopyNativeString(path,
        operations->obtainSavePathPrefix(operations->userData));
    pathEnd = AppendNativeString(pathEnd, autosavePathSeparator);
    (void)AppendNativeString(pathEnd, filename);
    operations->writeMissionSave(operations->userData, path);

    /* The mode is read again after the save. */
    if (*state->replaySaveMode == 1) {
        (void)CopyNativeString(state->replaySavePath, path);
        operations->commitReplaySaveResource(operations->userData,
            operations->getReplaySaveResource(operations->userData));
    }
}
