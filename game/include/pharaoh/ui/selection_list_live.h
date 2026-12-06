#ifndef PHARAOH_SELECTION_LIST_LIVE_H
#define PHARAOH_SELECTION_LIST_LIVE_H
#include "pharaoh/ui/generic_button_input.h"
#include "pharaoh/ui/empire_hit_testing.h"
#include "pharaoh/ui/scenario_panels_live.h"
typedef struct PharaohSelectionListLive {
    PharaohScenarioPanelDrawLive draw;
    const int32_t *count,*columns,*has_footer,*footer_entry,*group,*base_entry,*special_mode,*empire_index;
    const uint8_t *suppress_highlight;
    const int32_t *entries;
    const PharaohGenericButton *entry_buttons;
    PharaohGenericButton *footer_button;
    PharaohGenericButtonAction footer_on,footer_off;
    const PharaohEmpireHitObject *empire_objects;
    const int32_t (*special_entries)[2]; /* 005D2A3C, stride 8 */
    int32_t (*focus_button)(void *,int32_t,int32_t,PharaohGenericButton *,int32_t,int32_t,int32_t);
    int32_t (*layout_button)(void *,int32_t,int32_t,PharaohGenericButton *,int32_t,int32_t);
    int32_t (*handle_button)(void *,int32_t,int32_t,PharaohGenericButton *,int32_t);
    void (*border)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t);
    void (*centered_rect)(void *,int32_t,int32_t,const int16_t *,int32_t,uint16_t,int32_t,int32_t,int32_t,int32_t);
} PharaohSelectionListLive;
void pharaoh_ui_selection_list_live(const PharaohSelectionListLive *,int32_t,int32_t,int32_t); /*00530D70*/
#endif
