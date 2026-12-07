#ifndef PHARAOH_RENDERING_BUILDING_ANIMATION_OFFSET_H
#define PHARAOH_RENDERING_BUILDING_ANIMATION_OFFSET_H

#include "pharaoh/assets/sprite_libraries.h"
#include "pharaoh/building/model_types.h"
#include "pharaoh/building/type_queries.h"

typedef struct PharaohBuildingAnimationOffsetContext {
    const int16_t *building_ids; /* 0x00B4E6FC */
    uint8_t *sprites; /* 0x00ADC36C */
    const PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    const PharaohBuildingModelRecord *models; /* 0x00705EA4 */
    const PharaohSpriteImageRecord *images; /* 0x010D69F8 */
    int32_t image_count; /* 0x0126517C */
    const uint8_t *animation_should_advance; /* 0x00605B38 */
    int32_t cheat_allow_all; /* 0x00605A0C */
    void *user_data;
    uint8_t (*is_floodplain_farm)(void *,int32_t building); /* 0x00488050 */
    int32_t (*houses_water_in_radius)(void *,int32_t building,int32_t radius); /* 0x0047FD30 */
    int32_t (*is_palace)(void *,int32_t building); /* 0x00459EF0 */
    int32_t (*main_building)(void *,int32_t building); /* 0x00475B50 */
} PharaohBuildingAnimationOffsetContext;

int32_t pharaoh_building_animation_offset(
    PharaohBuildingAnimationOffsetContext *context,
    int32_t image,int32_t tile); /*0040F2C0*/

#endif
