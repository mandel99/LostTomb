#include "runtime/SettingsDefaultNames.h"

#include <string.h>

enum {
    DefaultNameTextGroup = 9,
    DefaultNameFirstEntry = 5,
    DefaultNameSharedEntry = 6,
    DefaultNameLastEntry = 7
};

static void CopySelectedText(char *destination, const char *text)
{
    const size_t bytesIncludingTerminator = strlen(text) + 1;
    memcpy(destination, text, bytesIncludingTerminator);
}

void SettingsLoadDefaultNames(
    TextSelection *selection,
    const SettingsDefaultNameDestinations *destinations)
{
    TextSelect(selection, DefaultNameTextGroup,
        DefaultNameFirstEntry);
    CopySelectedText(destinations->playerName, selection->current);

    TextSelect(selection, DefaultNameTextGroup,
        DefaultNameSharedEntry);
    CopySelectedText(destinations->firstFileName,
        selection->current);
    CopySelectedText(destinations->secondFileName,
        selection->current);

    TextSelect(selection, DefaultNameTextGroup,
        DefaultNameLastEntry);
    CopySelectedText(destinations->mapName, selection->current);
}
