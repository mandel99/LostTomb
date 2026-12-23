#include "ui/BuildingInfoActionsLive.h"
#include "ui/MenuModalButtons.h"
#include "runtime/PlatformMeasureSpeed.h"
#include "scenario/PlayerRecord.h"

_Static_assert(sizeof(WalkerRecord) == 388 &&
    offsetof(WalkerRecord, phraseId) == 0x7d &&
    offsetof(WalkerRecord, phraseGroup) == 0x131,
    "native info action walker phrase bytes");

static int32_t SignedBits(uint32_t value)
{
    return value <= INT32_MAX ? (int32_t)value :
        (int32_t)((int64_t)value - INT64_C(0x100000000));
}

void BuildingInfoActionsSelectWalker(
    const BuildingInfoActionsLiveContext *c)
{
    c->window->selectedWalkerIndex = SignedBits(*c->buttonParameter);
    InfoWalkerSelectionVoice(c->selectionVoice);
    *c->redraw = 1;
}

static void ShowNativePopup(const BuildingInfoActionsLiveContext *c,
    uint32_t key)
{
    /*4264D0's normalized persistent owner borrows these three shared inputs.
      Publish its window/redraw results to the caller's actual scalar views.
      Its other popup fields remain in the same persistent owner used by the
      real popup renderer/input.51F780 is the genuine original RET callback. */
    c->popup->currentWindow = *c->currentWindow;
    c->popup->originX = *c->originX;
    c->popup->originY = *c->originY;
    PopupWindowOpen(c->popup, key,
        ActorWalkingNoOperation, 0);
    *c->currentWindow = c->popup->currentWindow;
    *c->redraw = c->popup->redrawRequested;
}

void BuildingInfoActionsHoldFestival(
    const BuildingInfoActionsLiveContext *c)
{
    const CityRecord *p = &c->players[*c->currentPlayer];
    if (p->festivalSize != 0) return;
    if (p->festivalSquarePlaced == 0) {
        ShowNativePopup(c, 0x58);
        return;
    }
    if (p->treasury <= -5000) {
        ShowNativePopup(c, 0x60);
        return;
    }
    const uint32_t parameter = *c->buttonParameter;
    *c->redraw = 1;
    *c->currentWindow = (uint8_t)(parameter != 0 ? 0x52 : 0x2b);
}

typedef struct ModalResetAdapter {
    const BuildingInfoActionsLiveContext *live;
    MenuModalState *modal;
} ModalResetAdapter;

static void ResetNativeModal(void *user)
{
    ModalResetAdapter *a = user;
    /* The existing whole40AD30 core has already assigned its saved scalar
       fields. Publish both DWORDs before the actual4CF1F0 reset child. */
    *a->live->panelX = a->modal->savedCursorX;
    *a->live->panelY = a->modal->savedCursorY;
    InputTransientReset(a->live->inputTransient);
}

void BuildingInfoActionsOpenSalary(
    const BuildingInfoActionsLiveContext *c)
{
    /* Reuse the existing complete normalized algorithm with one selected
       player/scalar view. This is not a player-bank or world copy. */
    MenuModalPlayer player = {0};
    player.gate = c->players[*c->currentPlayer].mansionPlaced;
    MenuModalState modal = {0};
    modal.player = &player;
    ModalResetAdapter adapter = {c, &modal};
    modal.resetModalState = ResetNativeModal;
    modal.userData = &adapter;
    if (player.gate != 0) {
        modal.buttonParameter = *c->buttonParameter;
        if (modal.buttonParameter != 0) {
            modal.cursorX = *c->uiOriginX;
            modal.cursorY = *c->uiOriginY;
        }
    }
    MenuModalOpenSalary(&modal);
    if (player.gate != 0) {
        *c->currentWindow = modal.currentScreen;
        *c->redraw = modal.redrawRequested;
    }
}

void BuildingInfoActionsShowMessageHelp(
    const BuildingInfoActionsLiveContext *c)
{
    MessageDialogCloseLive(c->dialogClose);
    CityMessageDialogShow(c->messages, 10, 0);
}

void BuildingInfoActionsNextPhrase(
    const BuildingInfoActionsLiveContext *c)
{
    static const uint8_t phraseGroups[8] = {8, 13, 2, 1, 11, 5, 1, 10};
    const uint32_t selected = (uint32_t)c->window->selectedWalkerIndex;
    WalkerRecord *walker =
        &c->walkers[c->window->walkerIds[selected]];
    const uint8_t categoryByte = walker->phraseId;
    const int32_t old = categoryByte <= INT8_MAX ? categoryByte :
        (int32_t)categoryByte - 256;
    if (old != 9) {
        /* old-1 clears F55BA3; old8 clears F55BAC. The typed16-byte bank
           retains both neighboring DWORDs and exposes their actual bytes. */
        volatile uint8_t *const bank = (volatile uint8_t *)c->phraseBank;
        bank[offsetof(BuildingInfoPhraseWeightBank, weights) + old] = 0;
        uint8_t candidate = 0;
        for (uint8_t index = 0; index < 8; ++index) {
            /* Native compares a BYTE weight to the candidate INDEX. */
            if (c->phraseBank->weights[index] > candidate) candidate = index;
        }
        if (c->phraseBank->weights[candidate] > 1) {
            c->phraseBank->weights[candidate] = 0;
            walker->phraseId = candidate;
            c->window->walkerPhrase = candidate;
            if (candidate != 9 && candidate != 8) {
                const uint8_t group = phraseGroups[candidate];
                *c->redraw = 1;
                walker->phraseGroup = group;
                return;
            }
            walker->phraseGroup = 13;
        }
    }
    *c->redraw = 1;
}
