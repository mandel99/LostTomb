#ifndef PHARAOH_UI_EDITOR_CITY_ROUTE_ACTIONS_LIVE_H
#define PHARAOH_UI_EDITOR_CITY_ROUTE_ACTIONS_LIVE_H

#include "pharaoh/commerce/empire_queries.h"
#include "pharaoh/runtime/city_warning.h"
#include "pharaoh/scenario/tutorial_complete.h"
#include "pharaoh/ui/message_box.h"
#include "pharaoh/ui/small_button_callbacks.h"

/* All fields borrow the actual scene/settings/UI owners. The two text
 * selections are distinct live pointer cells (E20768/E20764), sharing the
 * same loaded catalogue. Child contexts and their platform/drawing operations
 * must already be genuine, fully bound providers for the reached Native arm.
 * This module does not supply a modal loop, tutorial sidebar, or warning font.
 *
 * current_window/redraw alias the modal and tutorial message UI. In particular
 * tutorial->flags is tutorial_flags, tutorial->mission_id is selected_mission,
 * tutorial->rules is tutorial_rules, and tutorial->advisor_override is
 * custom_scenario. The actual14th flag is
 * tutorial_flags[14]; it is not a private copy. warnings->editor_active and
 * warnings->selection share editor_active and primary_text respectively.
 *
 * scroll fields retain442800's actual DWORD owners. When editor_active==1,
 * selected_map_point is a valid index in the original 32-byte map-point bank;
 * the selected index is narrowed only at the real committed WORD store.
 * All data remain stable on the game thread except the documented Native
 * child stores. There are no substitute operations or private world/pool copies.
 */
typedef struct PharaohEditorCityRouteLiveContext {
    const uint32_t *editor_active;       /* 0x00605A3C, compare exactly 1 */
    const int32_t *custom_scenario;      /* 0x00E38EBC, full DWORD */
    const uint32_t *native_78d828;       /* 0x0078D828, full DWORD zero gate */
    const int32_t *display_mode;         /* 0x00E38E68 */
    uint8_t *current_window;             /* 0x00E38DDA */
    uint8_t *redraw;                     /* 0x00E38DCA */
    int32_t *native_5d2e88;              /* 0x005D2E88, store -1 */
    uint32_t *native_f53fdc;             /* 0x00F53FDC, store 0 */
    uint32_t *city_map_kind;             /* 0x00775928 */
    uint32_t *city_map_active;           /* 0x00775920 */
    uint8_t *tutorial_flags;             /* 0x007027B8, 14th flag 0x007027C6 */
    const int8_t *selected_mission;      /* 0x00E38EA8, signed BYTE */
    const PharaohTutorialRule *tutorial_rules; /* 0x005794B0, 28-byte
                                               records; rule 14 DWORD 0x00579638 */
    uint32_t *next_window;               /* 0x00D3B17C, store 20 */
    PharaohTextSelection *primary_text,*secondary_text;
    PharaohMessageBoxModalState *message_box;
    const PharaohMessageBoxModalOperations *message_box_operations;
    PharaohCityWarningContext *warnings;
    const PharaohTutorialCompletionContext *tutorial;
    PharaohEmpireScrollBorrowedBounds *scroll;
    const uint32_t *selected_map_point;  /* 0x00784F10 */
    int16_t *committed_map_point;        /* 0x007848DC */
    PharaohMapViewPoint *map_points;     /* 0x007843D8, native stride 32 */
} PharaohEditorCityRouteLiveContext;

/* Whole409FA0 and40B590. Required reached child providers are borrowed above;
 * the application must establish their contracts before calling either entry.
 * Native40B590's JMP409FA0 and JMP40A090 are complete calls to the genuine
 * shared C algorithms. Incidental EAX/flags are not logical API results. */
void pharaoh_editor_city_enter(const PharaohEditorCityRouteLiveContext *);
void pharaoh_editor_city_return(const PharaohEditorCityRouteLiveContext *);

#endif
