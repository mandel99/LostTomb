#pragma once
#include <stdint.h>
#include "runtime/GameFileUpgrade.h"
#include "rendering/ImageDraw.h"
typedef struct ListScrollInput {
    const int32_t *count, *originX, *originY;
    const int32_t *mouseX; /* 0x00E38E34 */
    const int32_t *mouseY; /* 0x00E38E30 */
    const uint8_t *mouseActive; /* 0x00E38E00 */
    uint8_t *redraw; /* 0x00E38DCA */
} ListScrollInput;
typedef struct PlayerListScroll {
    ListScrollInput input; /* count F53E6C, x F53F0C, y F53F08 */
    const int32_t *currentPlayer; /* 0x00EAAC28 */
    UpgradePlayerRecord *players; /* 0x00EA1870 */
    const int32_t *imageBase; /* 0x00F56494 */
    ImageDrawContext *drawing; /* 0x00F55BB0 */
} PlayerListScroll;
/* 0x0055BB90 */
uint32_t UiPlayerListScrollClick(const PlayerListScroll *c);
/* 0x0055A060 */
void UiPlayerListScrollDraw(const PlayerListScroll *c);
/* 0x005168E0; count EADFB0, x E38DA8, y E38DA4, scroll EADFC8 */
uint32_t UiProfileListScrollClick(const ListScrollInput *c,int32_t *scroll);
