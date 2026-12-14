#include "ui/EditorCityRouteActionsLive.h"
#include "runtime/DisplayModeIds.h"
#include "ui/WindowIds.h"

#include <stddef.h>
#include "ui/WarningIds.h"

/* The callback is the real442800 child of40A090. Both it and409FA0 use the
 * same actual scroll DWORDs through the shared complete C algorithm. */
static void RefreshMapPoint(void *userData)
{
    EmpireCheckScrollBoundariesBorrowed(
        (const EmpireScrollBorrowedBounds *)userData);
}

static void CommitMapView(const EditorCityRouteLiveContext *c)
{
    const SmallButtonMapViewBorrowedState state={
        c->editorActive,c->selectedMapPoint,
        c->scroll==NULL?NULL:c->scroll->x,
        c->scroll==NULL?NULL:c->scroll->y,
        c->committedMapPoint,c->mapPoints,c->currentWindow,c->redraw,
        RefreshMapPoint,c->scroll
    };
    SmallButtonCommitMapViewBorrowed(&state);
}

/* Whole Native00409FA0,57 instructions. Reused EditorCityRouteActions C;
 * DWORD gates, signed mission BYTE, and post-child stores remain in order. */
void EditorCityEnter(const EditorCityRouteLiveContext *c)
{
    const uint32_t editor=*c->editorActive;
    *c->selectedRoute=-1;
    *c->worldMarkerCount=0;
    if(editor==1u) {
        if(*c->displayMode==DisplayMode640x480) {
            TextSelect(c->primaryText,5,123);
            TextSelectSecondary(c->secondaryText,5,124);
            (void)MessageBoxShow(c->messageBox,
                c->messageBoxOperations,c->primaryText->current,
                c->secondaryText->current,0);
            *c->redraw=1;
            return;
        }
        *c->currentWindow=WindowEditorEmpireMap;
        *c->cityMapKind=4;
        *c->cityMapActive=1;
        EmpireCheckScrollBoundariesBorrowed(c->scroll);
        *c->redraw=1;
        return;
    }
    const int32_t custom=*c->customScenario;
    if(custom==0 && *c->tutorialCounter!=0u) {
        CityWarningPost(c->warnings,WarningNotAvailableInAssignment);
        return;
    }
    *c->currentWindow=WindowWorldMap;
    if(custom==0 && c->tutorialFlags[14]==0 &&
        (int32_t)*c->selectedMission==c->tutorialRules[14].missionThreshold) {
        *c->currentWindow=WindowCity;
        TutorialSetFlag(c->tutorial,14);
        *c->nextWindow=WindowWorldMap;
    }
    *c->redraw=1;
}

/* Whole Native0040B590,20 instructions including both tail calls. */
void EditorCityReturn(const EditorCityRouteLiveContext *c)
{
    if(*c->editorActive!=1u && *c->customScenario==0 &&
        *c->tutorialCounter!=0u) {
        CityWarningPost(c->warnings,WarningNotAvailableInAssignment);
        return;
    }
    if(*c->currentWindow==WindowCity)EditorCityEnter(c);
    else CommitMapView(c);
}
