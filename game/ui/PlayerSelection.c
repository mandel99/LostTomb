#include "ui/PlayerSelection.h"
#include "ui/WindowIds.h"
#include "walker/WalkerMotionIds.h"

/* Complete C translation of Pharaoh.exe 0x005165B0. */
int32_t PlayerSelectionImageButtonCount(void)
{
    return 2;
}

#include <string.h>
#include <stdio.h>

#include "runtime/FileExtensionOperations.h"
#include "ui/MenuButtonFrame.h"

enum {
    PlayerSelectionTextGroup = 292,
    PlayerSelectionTitleEntry = 3,
    PlayerSelectionNormalFont = 636,
    PlayerSelectionSelectedFont = 637,
    PlayerSelectionButtonFont = 635,
    PlayerSelectionTitleFont = 640,
    PlayerSelectionPanelX = 128,
    PlayerSelectionPanelY = 40,
    PlayerSelectionPanelWidth = 24,
    PlayerSelectionPanelHeight = 23,
    PlayerSelectionInnerX = 144,
    PlayerSelectionInnerY = 120,
    PlayerSelectionInnerWidth = 20,
    PlayerSelectionInnerHeight = 13,
    PlayerSelectionTitleX = 128,
    PlayerSelectionTitleY = 58,
    PlayerSelectionTitleWidth = 384,
    PlayerSelectionNameX = 160,
    PlayerSelectionNameY = 128,
    PlayerSelectionNameStep = 16,
    PlayerSelectionScrollTrackX = 467,
    PlayerSelectionScrollTrackY = 146,
    PlayerSelectionScrollTrackWidth = 2,
    PlayerSelectionScrollTrackHeight = 10,
    PlayerSelectionScrollThumbX = 472,
    PlayerSelectionScrollThumbY = 145,
    PlayerSelectionScrollRange = 0x82,
    PlayerSelectionScrollbarThumbOffset = 0x27,
    PlayerSelectionButtonCount = 4
};

typedef struct PlayerSelectionButtonDraw {
    int16_t left, top, right, bottom;
    int32_t label;
} PlayerSelectionButtonDraw;

static const PlayerSelectionButtonDraw
    playerSelectionButtons[PlayerSelectionButtonCount] = {
    {142, 332, 267, 357, 0},
    {276, 332, 406, 357, 1},
    {418, 332, 498, 357, 2},
    {196, 362, 446, 387, 4}
};

static const char profilePattern[] = "Save\\*.dat";

static void SetPlayerName(PlayerSelectionState *state,
                            int32_t profileIndex)
{
    const char *name = FileListName(state->profiles, profileIndex);
    size_t length;

    memset(state->playerName, 0, PlayerNameCapacity);
    if (name == NULL) return;
    length = strlen(name);
    if (length >= PlayerNameCapacity) {
        length = PlayerNameCapacity - 1;
    }
    memcpy(state->playerName, name, length);
}

int32_t PlayerSelectionLoadProfiles(
    PlayerSelectionState *state, int32_t previousProfile)
{
    FileList *const profiles = state->profiles;

    memset(state->playerName, 0, PlayerNameCapacity);
    state->selectedProfile = -1;
    state->firstVisibleProfile = 0;
    PlayerSelectionLoadProfileList(state, profilePattern);

    if (previousProfile >= 0 && previousProfile < profiles->count) {
        state->selectedProfile = previousProfile;
        SetPlayerName(state, previousProfile);
    }
    return profiles->count;
}

void PlayerSelectionLoadProfileList(
    PlayerSelectionState *state, const char *pattern)
{
    FileList *const profiles = state->profiles;

    (void)FileListLoad(profiles, pattern, 0);
    for (int32_t index = 0; index < profiles->count; ++index) {
        char *name = (char *)FileListName(profiles, index);
        FileRemoveExtension(name);
    }
    FileListSortWithCompare(profiles,
        FileListCompareCaseInsensitive);
}

int32_t PlayerSelectionSelectVisible(
    PlayerSelectionState *state, int32_t visibleRow)
{
    const int32_t selected = state->firstVisibleProfile + visibleRow;
    if (visibleRow < 0 || visibleRow >=
            PlayerSelectionVisibleRows ||
        selected < 0 || selected >= state->profiles->count) {
        return 0;
    }
    state->selectedProfile = selected;
    SetPlayerName(state, selected);
    return 1;
}

/* Complete C translation of Pharaoh.exe 0x00516890. The native requests
   the full redraw for any direction other than 0 and 1 as well. */
void PlayerSelectionScroll(
    PlayerSelectionState *state, int32_t direction)
{
    const int32_t count = state->profiles->count;

    if (count <= PlayerSelectionVisibleRows) return;
    if (direction == WalkerDirectionTop) {
        if (state->firstVisibleProfile <= 0) return;
        --state->firstVisibleProfile;
    } else if (direction == WalkerDirectionTopRight) {
        if (state->firstVisibleProfile +
                PlayerSelectionVisibleRows >= count) return;
        ++state->firstVisibleProfile;
    }
    *state->redraw = 2;
}

int32_t PlayerSelectionDragScrollbar(
    PlayerSelectionState *state, int32_t mouseY, int32_t originY)
{
    const int32_t count = state->profiles->count;
    const int32_t previous = state->firstVisibleProfile;
    int32_t trackPosition = mouseY - originY - 0x91;
    int32_t percentage;

    if (count < 13 || trackPosition < 0) {
        return 0;
    }
    if (trackPosition > 0x82) trackPosition = 0x82;
    percentage = trackPosition * 100 / 0x82;
    state->firstVisibleProfile =
        (count - PlayerSelectionVisibleRows) * percentage / 100;
    return state->firstVisibleProfile != previous;
}

/* Native 0x0041ACD0: each leading blank shifts the string left by one byte,
 * so the vacated tail bytes become zero. The terminator is written after the
 * last non-blank byte only when one exists. */
void PlayerNameTrim(char name[PlayerNameCapacity])
{
    char *last = NULL;

    while (name[0] != '\0' && (unsigned char)name[0] <= 0x20u) {
        for (char *cursor = name; cursor[0] != '\0'; ++cursor) cursor[0] = cursor[1];
    }
    for (char *cursor = name; *cursor != '\0'; ++cursor) {
        if ((unsigned char)*cursor > 0x20u) last = cursor;
    }
    if (last != NULL) last[1] = '\0';
}

int32_t PlayerSelectionFindProfile(
    const PlayerSelectionState *state, const char *name)
{
    for (int32_t index = 0; index < state->profiles->count; ++index) {
        const char *const candidate =
            FileListName(state->profiles, index);
        if (candidate != NULL && strcmp(candidate, name) == 0) return index;
    }
    return -1;
}

/* Complete C translation of Pharaoh.exe 0x005169C0. */
char *PlayerDirectoryPath(char *destination, const char *name)
{
    const char *source = "save\\";
    char *output = destination;
    while ((*output++ = *source++) != '\0') {}
    --output;
    source = name;
    while ((*output++ = *source++) != '\0') {}
    return destination;
}

/* Complete C translation of Pharaoh.exe 0x00516A20. */
char *PlayerRecordPath(char *destination, const char *name)
{
    const char *source = "save\\";
    char *output = destination;
    while ((*output++ = *source++) != '\0') {}
    --output;
    source = name;
    while ((*output++ = *source++) != '\0') {}
    --output;
    source = ".dat";
    while ((*output++ = *source++) != '\0') {}
    return destination;
}

int32_t PlayerProfilePaths(const char *name,
    char *directory, size_t directoryCapacity,
    char *profile, size_t profileCapacity)
{
    const size_t nameBytes = strlen(name);
    if (nameBytes + sizeof("save\\") > directoryCapacity ||
        nameBytes + sizeof("save\\.dat") > profileCapacity) return 0;
    PlayerDirectoryPath(directory, name);
    PlayerRecordPath(profile, name);
    return 1;
}

void PlayerSelectionConfirmDelete(
    PlayerSelectionState *state, uint8_t accepted,
    const PlayerDeleteOperations *operations)
{
    const int32_t previous = state->selectedProfile;

    if (accepted == 1u) {
        FileList saves;
        char *const directory = state->directoryPath;
        char *const profile = state->recordPath;
        char pattern[260];
        char path[260];

        /* The native deletes for any name, an empty one included. */
        if (PlayerProfilePaths(state->playerName,
                directory, PlayerPathBytes,
                profile, PlayerPathBytes)) {
            int32_t written;

            (void)operations->deleteFile(operations->userData, profile);
            FileListInitialize(&saves);
            written = snprintf(pattern, sizeof(pattern), "%s\\*.sav", directory);
            if (written >= 0 && written < (int32_t)sizeof(pattern))
                (void)FileListLoad(&saves, pattern, 0);
            for (int32_t index = 0; index < saves.count; ++index) {
                const char *const name = FileListName(&saves, index);
                if (name == NULL) continue;
                written = snprintf(path, sizeof(path), "%s\\%s",
                    directory, name);
                if (written >= 0 && written < (int32_t)sizeof(path))
                    (void)operations->deleteFile(operations->userData, path);
            }
            /* The native removes the directory before destroying the list. */
            (void)operations->removeDirectory(operations->userData,
                directory);
            FileListDestroy(&saves);
        }
    }
    operations->reloadProfiles(operations->userData, previous);
    *state->redraw = 1;
}

void PlayerSelectionDraw(
    const PlayerSelectionState *state,
    const PlayerSelectionDrawOperations *operations,
    int32_t originX, int32_t originY, int32_t focusedButton)
{
    const PanelFrameOperations outerFrame = {
        operations->userData, operations->drawSprite,
        operations->panelImageBase, 0
    };
    const PanelFrameOperations innerFrame = {
        operations->userData, operations->drawSprite, 0,
        operations->innerPanelImageBase
    };

    PanelFrameDraw(&outerFrame,
        originX + PlayerSelectionPanelX,
        originY + PlayerSelectionPanelY,
        PlayerSelectionPanelWidth, PlayerSelectionPanelHeight);
    InnerPanelFrameDraw(&innerFrame,
        originX + PlayerSelectionInnerX,
        originY + PlayerSelectionInnerY,
        PlayerSelectionInnerWidth, PlayerSelectionInnerHeight);
    operations->drawLanguage(operations->userData,
        PlayerSelectionTextGroup, PlayerSelectionTitleEntry,
        originX + PlayerSelectionTitleX,
        originY + PlayerSelectionTitleY,
        PlayerSelectionTitleWidth, PlayerSelectionTitleFont, 0);

    for (int32_t row = 0; row < PlayerSelectionVisibleRows; ++row) {
        const int32_t profile = state->firstVisibleProfile + row;
        const char *const name = FileListName(state->profiles,
            profile);
        if (name != NULL) {
            const int32_t font = focusedButton == row + 1 ||
                state->selectedProfile == profile ?
                PlayerSelectionSelectedFont : PlayerSelectionNormalFont;
            operations->drawText(operations->userData, name,
                originX + PlayerSelectionNameX,
                originY + PlayerSelectionNameY +
                    row * PlayerSelectionNameStep,
                font, 0);
        }
    }

    for (int32_t index = 0; index < PlayerSelectionButtonCount; ++index) {
        const int32_t focusIndex = 13 + index;
        const int32_t imageBase = operations->buttonImageBase;
        const MenuButtonFrameOperations buttonFrame = {
            operations->userData, operations->drawSprite
        };
        const PlayerSelectionButtonDraw *const button =
            &playerSelectionButtons[index];

        MenuButtonFrameDraw(&buttonFrame, imageBase,
            originX + button->left, originY + button->top,
            button->right - button->left,
            button->bottom - button->top,
            focusedButton == focusIndex);
        operations->drawLanguage(operations->userData,
            PlayerSelectionTextGroup, button->label,
            originX + button->left + 4, originY + button->top + 7,
            button->right - button->left, PlayerSelectionButtonFont, 0);
    }

    operations->drawSprite(operations->userData,
        operations->arrowImageBase + 8, originX + 464, originY + 120);
    operations->drawSprite(operations->userData,
        operations->arrowImageBase + 12, originX + 464, originY + 300);
    InnerPanelFrameDraw(&innerFrame,
        originX + PlayerSelectionScrollTrackX,
        originY + PlayerSelectionScrollTrackY,
        PlayerSelectionScrollTrackWidth,
        PlayerSelectionScrollTrackHeight);

    if (state->profiles->count > PlayerSelectionVisibleRows) {
        const int32_t maximum = state->profiles->count -
            PlayerSelectionVisibleRows;
        const int32_t percent = state->firstVisibleProfile * 100 / maximum;
        const int32_t offset = PlayerSelectionScrollRange * percent / 100;
        operations->drawSprite(operations->userData,
            operations->scrollbarThumbImage,
            originX + PlayerSelectionScrollThumbX,
            originY + PlayerSelectionScrollThumbY + offset);
    }
    /* The foreground 0x004D75D0 (window 0x2F) redraws the image buttons
       0x005F7EE0 every frame after this background, so the arrows cover the
       bottom of the scroll track. */
    operations->drawSprite(operations->userData,
        operations->arrowImageBase + 8, originX + 464, originY + 120);
    operations->drawSprite(operations->userData,
        operations->arrowImageBase + 12, originX + 464, originY + 300);
}

void PlayerNameChoicesOpen(uint8_t *currentWindowId,
    uint8_t *redrawRequested)
{
    *currentWindowId = WindowNameList;
    *redrawRequested = 1;
}

void PlayerNameChoicesClose(uint32_t *menuActionReset,
    uint8_t *currentWindowId, uint8_t *redrawRequested)
{
    *menuActionReset = 0;
    *currentWindowId = WindowNameInput;
    *redrawRequested = 1;
}

void PlayerNameInputDraw(
    const PlayerSelectionState *state,
    const PlayerSelectionDrawOperations *operations,
    int32_t originX, int32_t originY, int32_t focusedButton)
{
    const PanelFrameOperations outerFrame = {
        operations->userData, operations->drawSprite,
        operations->panelImageBase, 0
    };
    const PanelFrameOperations innerFrame = {
        operations->userData, operations->drawSprite, 0,
        operations->innerPanelImageBase
    };
    const MenuButtonFrameOperations buttonFrame = {
        operations->userData, operations->drawSprite
    };

    /* 0x00520B90: panel (128,160), title, name-list control, accept image,
       then the two-row recessed edit field and its current contents. */
    PanelFrameDraw(&outerFrame, originX + 128, originY + 160,
        24, 8);
    operations->drawLanguage(operations->userData, 31, 0,
        originX + 128, originY + 172, 384, 640, 0);
    operations->drawLanguage(operations->userData, 13, 5,
        originX + 395, originY + 255, 0, 635, 0);
    MenuButtonFrameDraw(&buttonFrame,
        operations->buttonImageBase, originX + 352, originY + 246,
        25, 25, focusedButton == 1);
    operations->drawLanguage(operations->userData, 13, 8,
        originX + 145, originY + 256, 180, 635,
        focusedButton == 1 ? 0xf800 : 0);
    InnerPanelFrameDraw(&innerFrame,
        originX + 160, originY + 208, 20, 2);
    operations->drawText(operations->userData, state->playerName,
        originX + 176, originY + 216, 637, 0);
    if (operations->drawCaret != NULL) {
        operations->drawCaret(operations->userData, state->playerName,
            originX + 176, originY + 231, 637, 0xffff);
    }
    operations->drawSprite(operations->userData,
        operations->acceptImage + (focusedButton == 2),
        originX + 464, originY + 249);
}

void PlayerNameChoicesDraw(
    const PlayerSelectionState *state,
    const PlayerSelectionDrawOperations *operations,
    int32_t originX, int32_t originY, int32_t focusedButton)
{
    const PanelFrameOperations outerFrame = {
        operations->userData, operations->drawSprite,
        operations->panelImageBase, 0
    };
    const MenuButtonFrameOperations buttonFrame = {
        operations->userData, operations->drawSprite
    };
    const int32_t panelX = originX + 110;
    const int32_t panelY = originY + 30;

    PanelFrameDraw(&outerFrame, panelX, panelY, 26, 28);
    for (int32_t index = 0; index < 42; ++index) {
        const int32_t column = index >= 21;
        const int32_t row = index - column * 21;
        int32_t font = 635;
        /* 0x00520D00 keeps both column headings in the normal font. */
        if (index != 0 && index != 21) {
            if (focusedButton == index + 1) font = 639;
            else if (state->selectedNameChoice == index) font = 638;
        }
        /* 0x004D6200 draws the names left-aligned (0x004CCBB0) at the
           rectangle origin of table 0x005C4358, not centered. */
        operations->drawLanguage(operations->userData, 197, index,
            panelX + (column != 0 ? 235 : 10), panelY + 14 + row * 20,
            0, font, 0);
    }
    MenuButtonFrameDraw(&buttonFrame,
        operations->buttonImageBase, panelX + 325, panelY + 414,
        75, 18, focusedButton == 43);
    /* 0x004D6380 centers 18:3 over the full rectangle width 0x005C47F0. */
    operations->drawLanguage(operations->userData, 18, 3,
        panelX + 329, panelY + 418, 75, 635, 0);
}
