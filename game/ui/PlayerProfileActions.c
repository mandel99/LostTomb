#include "ui/PlayerProfileActions.h"

#include <stddef.h>
#include <string.h>

#include "runtime/FileExtensionOperations.h"
#include "ui/PlayerSelection.h"
#include "ui/WindowIds.h"

static const char profileOpenMode[] = "rb";              /* 0x005763BC */
static const char campaignFilename[] = "campaign.txt";    /* 0x00578D98 */

void PlayerProfileOpenMenu(const PlayerProfileActions *context)
{
    if (context->playerName[0] == '\0') {
        context->openPopup(context->userData,
            PlayerMessageNameRequired,
            PlayerPopupAcceptNone, 1);
        return;
    }
    /* The native first calls the empty 0x0051F780. */
    context->showMainMenu(context->userData);
    *context->redraw = 1;
}

void PlayerProfileLoadClicked(const PlayerProfileActions *context)
{
    const int32_t count = context->profiles->count;
    int32_t selected;
    uintptr_t name;

    if (*context->clickedRow >= count) return;
    selected = *context->clickedRow + *context->firstVisibleProfile;
    *context->selectedProfile = selected;
    if (selected < 0 || selected >= count) return;
    /* The native tests the string base plus the offset for zero. */
    name = (uintptr_t)context->profiles->offsets[selected] +
        (uintptr_t)context->profiles->strings;
    if (name == 0u) return;
    memset(context->playerName, 0, PlayerNameCapacity);
    memcpy(context->playerName, (const char *)name,
        strlen((const char *)name) + 1u);
    FileRemoveExtension(context->playerName);
    (void)context->loadCampaignProfile(context->userData,
        PlayerRecordPath(context->recordPath,
            context->playerName));
    *context->redraw = 1;
}

void PlayerProfileOpenSelection(const PlayerProfileActions *context)
{
    int32_t selected;

    memset(context->playerName, 0, PlayerNameCapacity);
    context->loadProfiles(context->userData, context->profilePattern);
    selected = *context->selectedProfile;
    *context->currentWindowId = WindowPlayerSelection;
    *context->noticeCountdown = 0;
    *context->firstVisibleProfile = 0;
    *context->clickedRow = selected;
    PlayerProfileLoadClicked(context);
    *context->redraw = 1;
    if (context->profiles->count == 0)
        context->beginNewFamily(context->userData);
}

void PlayerProfileAcceptNew(const PlayerProfileActions *context)
{
    char name[PlayerNameCapacity];
    void *file;
    int32_t count;

    PlayerNameTrim(context->playerName);
    if (context->playerName[0] == '\0') {
        PlayerProfileOpenSelection(context);
        return;
    }
    file = context->openFile(context->userData,
        PlayerRecordPath(context->recordPath,
            context->playerName), profileOpenMode);
    if (file != NULL) {
        (void)context->closeFile(context->userData, file);
        context->openPopup(context->userData,
            PlayerMessageDuplicateFamily,
            PlayerPopupAcceptBeginNewFamily, 1);
        return;
    }
    (void)context->loadCampaign(context->userData, campaignFilename);
    (void)context->saveCampaignProfile(context->userData,
        PlayerRecordPath(context->recordPath,
            context->playerName));
    (void)context->createDirectory(context->userData,
        PlayerDirectoryPath(context->directoryPath,
            context->playerName), NULL);
    memcpy(name, context->playerName, strlen(context->playerName) + 1u);
    PlayerProfileOpenSelection(context);
    /* The native reads the count once and keeps the last matching row. */
    count = context->profiles->count;
    for (int32_t index = 0; index < count; ++index) {
        const char *const entry = context->profiles->strings +
            context->profiles->offsets[index];
        if (strcmp(entry, name) == 0) *context->selectedProfile = index;
    }
    memcpy(context->playerName, name, strlen(name) + 1u);
    PlayerProfileOpenSelection(context);
    PlayerProfileOpenMenu(context);
}
