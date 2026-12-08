#ifndef PHARAOH_SELECTION_LIST_LIVE_H
#define PHARAOH_SELECTION_LIST_LIVE_H
#include "pharaoh/ui/generic_button_input.h"
#include "pharaoh/ui/empire_hit_testing.h"
#include "pharaoh/ui/scenario_panels_live.h"
typedef struct PharaohSelectionListLive {
    PharaohScenarioPanelDrawLive draw;
    const int32_t *count; /* 0x00605948 */
    const int32_t *columns; /* 0x006057EC */
    const int32_t *has_footer; /* 0x00605A58 */
    const int32_t *footer_entry; /* 0x00605A54 */
    const int32_t *group; /* 0x00605944 */
    const int32_t *base_entry; /* 0x00605940 */
    const int32_t *special_mode; /* 0x00605A3C */
    const int32_t *empire_index; /* 0x0077591C */
    const uint8_t *suppress_highlight; /* 0x006057F0 */
    const int32_t *entries; /* 0x006057F4 */
    const PharaohGenericButton *entry_buttons; /* 0x00704DC8 */
    PharaohGenericButton *footer_button; /* 0x005C5E78 */
    PharaohGenericButtonAction footer_on,footer_off; /* native 409300/4092B0 */
    const PharaohEmpireHitObject *empire_objects; /* 0x0077F748 */
    const int32_t (*special_entries)[2]; /* 0x005D2A3C, stride 8 */
    int32_t (*focus_button)(void *,int32_t,int32_t,PharaohGenericButton *,int32_t,int32_t,int32_t); /* 0x00426450 */
    int32_t (*layout_button)(void *,int32_t,int32_t,PharaohGenericButton *,int32_t,int32_t); /* 0x004D6740 */
    int32_t (*handle_button)(void *,int32_t,int32_t,PharaohGenericButton *,int32_t); /* 0x004261D0 */
    void (*border)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0x004D63D0 */
    void (*centered_rect)(void *,int32_t,int32_t,const int16_t *,int32_t,uint16_t,int32_t,int32_t,int32_t,int32_t); /* 0x004D6380 */
} PharaohSelectionListLive;
void pharaoh_ui_selection_list_live(const PharaohSelectionListLive *,int32_t,int32_t,int32_t); /*00530D70*/
#endif
