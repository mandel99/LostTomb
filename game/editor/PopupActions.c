#include "editor/PopupActions.h"

#include <stddef.h>
#include "commerce/EmpireQueries.h"


void EditorConfirmCityPayment(EditorPopupState *state)
{
    if (state->familyExists != 1u) return;
    uint32_t selected = state->selectedCity;
    const int32_t amount = state->cities[selected].costToOpen;
    state->applyFinance(state->userData, (int32_t)state->selectedPlayer,
        amount);
    selected = state->selectedCity;
    state->cities[selected].isOpen = 1;
    state->refreshFinance(state->userData);
    state->refreshCity(state->userData);
    state->popupResult = 0x26;
    state->redrawRequested = 1;
}

void EditorRequestCityPayment(EditorPopupState *state)
{
    const EmpireCityRecord *city =
        &state->cities[state->selectedCity];
    if (city->isOpen >= 50u) return;
    if (state->players[state->selectedPlayer].treasury <= -5000) {
        state->showDialog(state->userData, 0x77,
            EditorDialogAcknowledge, 0);
        return;
    }
    state->showDialog(state->userData,
        state->routes[city->routeId].kind == EmpireRouteLand ? 2 : 4,
        EditorDialogConfirmCityPayment, 2);
}

static void OpenSelection(EditorPopupState *state,
    const SelectionPopupRequest *request)
{
    state->openSelection(state->userData, *request);
    state->redrawRequested = 1;
}

void EditorOpenWordChoice(EditorPopupState *state)
{
    const SelectionPopupRequest request = {
        20, 40, 11, 32, 0, NULL, &state->wordChoice, NULL,
        0, 2, 0, 0, 0, -1, 0
    };
    OpenSelection(state, &request);
}

void EditorOpenAlternateChoice(EditorPopupState *state)
{
    const int32_t alternate = state->alternateMode != 0u;
    state->selectionActive = 1;
    const SelectionPopupRequest request = {
        0, 0, alternate ? 62 : 63, 151, alternate ? 63 : 0,
        NULL, NULL, &state->alternateChoice, 0, 4, 0, 0, 0, 22, 0
    };
    OpenSelection(state, &request);
}

void EditorOpenCategoryChoice(EditorPopupState *state)
{
    const SelectionPopupRequest request = {
        0, 0, 31, 152, 0, NULL, NULL, &state->categoryChoice,
        0, 4, 0, 0, 0, 16, 0
    };
    OpenSelection(state, &request);
}

/* Natives 0x004092B0 and 0x00409300: return to the previous window and
   reopen the alternate choice list with mode 1 or 0. */
static void ReopenAlternateChoice(EditorPopupState *state,
    uint32_t mode)
{
    state->alternateMode = mode;
    state->currentWindow = state->previousWindow;
    const SelectionPopupRequest request = {
        0, 0, mode ? 62 : 63, 151, mode ? 63 : 0,
        NULL, NULL, &state->alternateChoice, 0, 4, 0, 0, 0, 22, 0
    };
    OpenSelection(state, &request);
}

void EditorOpenAlternateChoiceFromFirst(EditorPopupState *state)
{
    ReopenAlternateChoice(state, 1);
}

void EditorOpenAlternateChoiceFromSecond(EditorPopupState *state)
{
    ReopenAlternateChoice(state, 0);
}
