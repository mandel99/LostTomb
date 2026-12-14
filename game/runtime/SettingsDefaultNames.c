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
    CopySelectedText(destinations->group9Entry5, selection->current);

    TextSelect(selection, DefaultNameTextGroup,
        DefaultNameSharedEntry);
    CopySelectedText(destinations->group9Entry6FirstCopy,
        selection->current);
    CopySelectedText(destinations->group9Entry6SecondCopy,
        selection->current);

    TextSelect(selection, DefaultNameTextGroup,
        DefaultNameLastEntry);
    CopySelectedText(destinations->group9Entry7, selection->current);
}
