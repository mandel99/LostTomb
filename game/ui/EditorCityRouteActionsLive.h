#pragma once

#include "commerce/EmpireQueries.h"
#include "runtime/CityWarning.h"
#include "scenario/TutorialComplete.h"
#include "ui/MessageBox.h"
#include "ui/SmallButtonCallbacks.h"

/* All fields borrow the actual scene/settings/UI owners. The two text
 * selections are distinct live pointer cells (E20768/E20764), sharing the
 * same loaded catalogue. Child contexts and their platform/drawing operations
 * must already be genuine, fully bound providers for the reached Native arm.
 * This module does not supply a modal loop, tutorial sidebar, or warning font.
 *
 * currentWindow/redraw alias the modal and tutorial message UI. In particular
 * tutorial->flags is tutorialFlags, tutorial->missionId is selectedMission,
 * tutorial->rules is tutorialRules, and tutorial->advisorOverride is
 * customScenario. The actual14th flag is
 * tutorialFlags[14]; it is not a private copy. warnings->editorActive and
 * warnings->selection share editorActive and primaryText respectively.
 *
 * scroll fields retain442800's actual DWORD owners. When editorActive==1,
 * selectedMapPoint is a valid index in the original 32-byte map-point bank;
 * the selected index is narrowed only at the real committed WORD store.
 * All data remain stable on the game thread except the documented Native
 * child stores. There are no substitute operations or private world/pool copies.
 */
typedef struct EditorCityRouteLiveContext {
    const uint32_t *editorActive;       /* 0x00605A3C, compare exactly 1 */
    const int32_t *customScenario;      /* 0x00E38EBC, full DWORD */
    const uint32_t *tutorialCounter;       /* 0x0078D828, full DWORD zero gate */
    const int32_t *displayMode;         /* 0x00E38E68 */
    uint8_t *currentWindow;             /* 0x00E38DDA */
    uint8_t *redraw;                     /* 0x00E38DCA */
    int32_t *selectedRoute;              /* 0x005D2E88, store -1 */
    uint32_t *worldMarkerCount;             /* 0x00F53FDC, store 0 */
    uint32_t *cityMapKind;             /* 0x00775928 */
    uint32_t *cityMapActive;           /* 0x00775920 */
    uint8_t *tutorialFlags;             /* 0x007027B8, 14th flag 0x007027C6 */
    const int8_t *selectedMission;      /* 0x00E38EA8, signed BYTE */
    const TutorialRule *tutorialRules; /* 0x005794B0, 28-byte
                                               records; rule 14 DWORD 0x00579638 */
    uint32_t *nextWindow;               /* 0x00D3B17C, store 20 */
    TextSelection *primaryText,*secondaryText;
    MessageBoxModalState *messageBox;
    const MessageBoxModalOperations *messageBoxOperations;
    CityWarningContext *warnings;
    const TutorialCompletionContext *tutorial;
    EmpireScrollBorrowedBounds *scroll;
    const uint32_t *selectedMapPoint;  /* 0x00784F10 */
    int16_t *committedMapPoint;        /* 0x007848DC */
    MapViewPoint *mapPoints;     /* 0x007843D8, native stride 32 */
} EditorCityRouteLiveContext;

/* Whole409FA0 and40B590. Required reached child providers are borrowed above;
 * the application must establish their contracts before calling either entry.
 * Native40B590's JMP409FA0 and JMP40A090 are complete calls to the genuine
 * shared C algorithms. Incidental EAX/flags are not logical API results. */
void EditorCityEnter(const EditorCityRouteLiveContext *);
void EditorCityReturn(const EditorCityRouteLiveContext *);
