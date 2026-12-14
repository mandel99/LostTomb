#include "ui/SmallButtonCallbacks.h"
#include "ui/WindowIds.h"
#include "runtime/SettingsIni.h"

#include <stddef.h>
#include <string.h>
#include "ui/AdvisorIds.h"

_Static_assert(offsetof(SettingsFile, isCustomScenario) == 0x64,
    "native E38EBC is the full-DWORD custom-scenario settings field");

_Static_assert(sizeof(MapViewPoint) == 32 &&
    offsetof(MapViewPoint, x) == 0 &&
    offsetof(MapViewPoint, y) == 2,
    "native map-view point layout");

void SmallButtonShowMessage29(SmallButtonState *state)
{
    state->openMessage(state->userData, 29, 1, 0);
    state->redrawRequested = 1;
}

void SmallButtonSelectSecondaryWindow(
    SmallButtonState *state)
{
    const uint32_t secondary = state->secondaryParameter;
    state->redrawRequested = 1;
    state->currentWindow = secondary != 0u ? 9 : 7;
}

void SmallButtonShowMessage32(SmallButtonState *state)
{
    state->openMessage(state->userData, 32, 1, 0);
}

void SmallButtonStartTimer(SmallButtonState *state)
{
    if (state->customScenario != 0) return;
    state->startTimer(state->userData, 0, 59, 1000);
    state->timerFirst = 0;
    state->timerMode = 0;
    state->timerValue = 0;
    state->timerLast = 0;
    state->redrawRequested = 1;
}

/* Complete C translation of Pharaoh.exe 0x00511C50. */
void SmallButtonShowSelectedMessage(
    SmallButtonState *state)
{
    const int32_t message = state->messageId > 0 ? state->messageId : 10;
    state->openMessage(state->userData, message, 0, 0);
    state->redrawRequested = 1;
}

/* Complete C translation of duplicate native entries
 * Pharaoh.exe 0x00409520 and 0x0040A090. */
void SmallButtonCommitMapViewBorrowed(
    const SmallButtonMapViewBorrowedState *state)
{
    if(*state->enabled==1u) {
        const uint32_t index=*state->selectedMapPoint;
        int16_t x,y;
        memcpy(&x,state->scrollXWord,sizeof(x));
        memcpy(&y,state->scrollYWord,sizeof(y));
        *state->committedMapPoint=(int16_t)index;
        state->mapPoints[index].x=x;
        state->mapPoints[index].y=y;
        state->refreshMapPoint(state->userData);
    }
    *state->currentWindow=WindowCity;
    *state->redrawRequested=1;
}

/* Existing normalized API shares the whole40A090/409520 algorithm. */
void SmallButtonCommitMapView(SmallButtonState *state)
{
    const SmallButtonMapViewBorrowedState borrowed={
        &state->mapViewCommitEnabled,&state->selectedMapPoint,
        &state->hitScrollX,&state->hitScrollY,&state->committedMapPoint,
        state->mapPoints,&state->currentWindow,&state->redrawRequested,
        state->refreshMapPoint,state->userData
    };
    SmallButtonCommitMapViewBorrowed(&borrowed);
}

/* Complete C translation of the byte-identical native duplicate 0x0040A090. */
void SmallButtonCommitMapViewDuplicate(
    SmallButtonState *state)
{
    SmallButtonCommitMapView(state);
}

/* Complete C translation of native 0x00407290: the help message of the
   open advisor 1..14. */
void SmallButtonAdvisorHelp(SmallButtonState *state)
{
    const int32_t advisor = state->activeAdvisor;
    if (advisor <= AdvisorNone || advisor > AdvisorMonuments) return;
    state->openMessage(state->userData,
        state->advisorHelpTopics[advisor], 1, 0);
    state->redrawRequested = 1;
}

static void OpenWindow(SmallButtonState *state, uint8_t window)
{
    state->currentWindow = window;
    state->redrawRequested = 1;
}

/* Native 0x00409130. */
void SmallButtonOpenEditorEventList(SmallButtonState *state)
{
    OpenWindow(state, WindowEditorEventList);
}

/* Native 0x00409140. */
void SmallButtonOpenEditorGods(SmallButtonState *state)
{
    OpenWindow(state, WindowEditorGods);
}

/* Native 0x0040B4E0: parameter 0 leaves for the city; an advisor opens
   when it is available or the scenario is custom. */
void SmallButtonSelectAdvisor(SmallButtonState *state)
{
    const uint32_t advisor = state->buttonParameter;
    if (advisor == AdvisorNone) {
        state->currentWindow = WindowCity;
        state->redrawRequested = 1;
        return;
    }
    if (state->customScenario != 0 || state->advisorAvailable[advisor] != 0) {
        state->activeAdvisor = (int32_t)advisor;
        state->shownAdvisor = (int32_t)advisor;
        state->redrawRequested = 1;
    }
}

/* Native 0x0040CE60. */
void SmallButtonOpenEditorTradePrices(SmallButtonState *state)
{
    OpenWindow(state, WindowEditorTradePrices);
}

/* Native 0x00409530. */
void SmallButtonOpenWorldMap(SmallButtonState *state)
{
    OpenWindow(state, WindowWorldMap);
}

/* Native 0x00559DE0: the resource settings help message 46. */
void SmallButtonResourceSettingsHelp(SmallButtonState *state)
{
    state->openMessage(state->userData, 46, 1, 0);
    state->redrawRequested = 1;
}
