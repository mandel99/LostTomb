#pragma once

#include "ui/BuildingInfoInitSupport.h"
#include "ui/CityMessageQueue.h"
#include "ui/MessageDialogLive.h"
#include "ui/WindowStateActions.h"
#include "runtime/InputTransientReset.h"
#include <stddef.h>
#include "scenario/PlayerRecord.h"


/* The signed old phrase clears BYTE weights[-1..8] in Native53D730.
   Those two neighboring bytes belong to these actual DWORD fields. */
typedef struct BuildingInfoPhraseWeightBank {
    uint32_t wasInInt; /* F55BA0 */
    uint8_t weights[8]; /* F55BA4, shared with info/phrase readers */
    uint32_t extraScriptMonument; /* F55BAC, shared scene extra_monument */
} BuildingInfoPhraseWeightBank;

_Static_assert(sizeof(BuildingInfoPhraseWeightBank) == 16 &&
    offsetof(BuildingInfoPhraseWeightBank, weights) == 4 &&
    offsetof(BuildingInfoPhraseWeightBank, extraScriptMonument) == 12,
    "native F55BA0 phrase bank and neighboring DWORDs");

typedef struct BuildingInfoActionsLiveContext {
    BuildingInfoLiveState *window; /* actual 0x00EADCB8 info state */
    WalkerQueryRecord *walkers; /* actual 0x00BCD5F8,388-byte rows */
    const CityRecord *players; /* actual 0x00EA1870 */
    const uint32_t *currentPlayer; /* 0x00EAAC28 */
    const uint32_t *buttonParameter; /* actual 0x00D3B198 */
    uint8_t *currentWindow, *redraw; /* 0x00E38DDA/E38DCA */
    const InfoWalkerSelectionVoiceContext *selectionVoice;
    PopupWindowState *popup; /* persistent real4264D0 state */
    const int32_t *originX, *originY; /* 0x00E38DA8/E38DA4, read by 0x004264D0 */
    const uint32_t *uiOriginX, *uiOriginY;
    uint32_t *panelX, *panelY;
    InputTransientResetState *inputTransient; /* actual4CF1F0 state */
    const MessageDialogLiveCloseContext *dialogClose;
    const CityMessageQueueContext *messages; /* real catalogue/dialog */
    volatile BuildingInfoPhraseWeightBank *phraseBank;
} BuildingInfoActionsLiveContext;

void BuildingInfoActionsSelectWalker(
    const BuildingInfoActionsLiveContext *); /*00406700*/
void BuildingInfoActionsHoldFestival(
    const BuildingInfoActionsLiveContext *); /*0040AA50*/
void BuildingInfoActionsOpenSalary(
    const BuildingInfoActionsLiveContext *); /*0040AD30*/
void BuildingInfoActionsShowMessageHelp(
    const BuildingInfoActionsLiveContext *); /*004E2360*/
void BuildingInfoActionsNextPhrase(
    const BuildingInfoActionsLiveContext *); /*0053D730*/

/* Call only with the actual providers selected by the Native branch.
   selectionVoice->ui shares window/walkers/redraw. The popup record owns
   its persistent popup fields; its shared window/mouse/redraw scalars are
   published by the concrete adapter. The transient reset record is the
   shared E38DFC DWORD and E38E02/E38DF6 click-latch owner.
   Dialog close/show contexts share the live window/redraw and catalogue.
   info.phraseCounts and phrase.weights both point to phraseBank->weights;
   scene extra_monument must alias phraseBank->extraScriptMonument.
   No separate8-byte scratch or pool copy is valid. The original signed
   category producer domain is-1..9; old9 skips clearing. Malformed indices
   and incidental GPR/flags/fault behavior are not generalized by this API. */
