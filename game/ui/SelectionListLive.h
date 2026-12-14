#pragma once
#include "ui/GenericButtonInput.h"
#include "ui/EmpireHitTesting.h"
#include "ui/ScenarioPanelsLive.h"
#include "commerce/EmpireQueries.h"
typedef struct SelectionListLive {
    ScenarioPanelDrawLive draw;
    const int32_t *count; /* 0x00605948 */
    const int32_t *columns; /* 0x006057EC */
    const int32_t *hasFooter; /* 0x00605A58 */
    const int32_t *footerEntry; /* 0x00605A54 */
    const int32_t *group; /* 0x00605944 */
    const int32_t *baseEntry; /* 0x00605940 */
    const int32_t *specialMode; /* 0x00605A3C */
    const int32_t *empireIndex; /* 0x0077591C */
    const uint8_t *suppressHighlight; /* 0x006057F0 */
    const int32_t *entries; /* 0x006057F4 */
    const GenericButton *entryButtons; /* 0x00704DC8 */
    GenericButton *footerButton; /* 0x005C5E78 */
    GenericButtonAction footerOn,footerOff; /* native 409300/4092B0 */
    const EmpireObjectRecord *empireObjects; /* 0x0077F748 */
    const int32_t (*specialEntries)[2]; /* 0x005D2A3C, stride 8 */
    int32_t (*focusButton)(void *,int32_t,int32_t,GenericButton *,int32_t,int32_t,int32_t); /* 0x00426450 */
    int32_t (*layoutButton)(void *,int32_t,int32_t,GenericButton *,int32_t,int32_t); /* 0x004D6740 */
    int32_t (*handleButton)(void *,int32_t,int32_t,GenericButton *,int32_t); /* 0x004261D0 */
    void (*border)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0x004D63D0 */
    void (*centeredRect)(void *,int32_t,int32_t,const int16_t *,int32_t,uint16_t,int32_t,int32_t,int32_t,int32_t); /* 0x004D6380 */
} SelectionListLive;
void UiSelectionListLive(const SelectionListLive *,int32_t,int32_t,int32_t); /*00530D70*/
