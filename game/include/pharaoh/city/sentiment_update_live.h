#ifndef PHARAOH_SENTIMENT_UPDATE_LIVE_H
#define PHARAOH_SENTIMENT_UPDATE_LIVE_H
#include "pharaoh/building/model_types.h"
#include "pharaoh/building/type_queries.h"
#include <stdint.h>
typedef struct PharaohSentimentUpdateLive {
    uint8_t *players; /* 0x00EA1870, stride 49D8 */
    const int32_t *current_player; /* 0x00EAAC28 */
    PharaohBuildingTypeRecord *buildings; /* 0x007999D8, 4000 records */
    const PharaohHouseModel *models; /* 0x0070CDCC */
    const int32_t *tax_mood; /* 0x00EA1384, 11 DWORDs per tax setting */
    const int32_t *base_mood; /* 0x005D199C, low bytes */
    const int32_t *difficulty; /* 0x00E39080 */
    const int8_t *warning_mode; /* 0x00E38EA8 */
    const int32_t *scenario_mode; /* 0x00E38EBC */
    void *user;
    int32_t (*wage_bonus)(void *); /* 0x004C38F0 */
    int32_t (*house_population)(void *,int32_t); /* 0x00458F80 */
    void (*remove_census)(void *,int32_t,int32_t); /* 0x004E9350 */
    int32_t (*housing_mood)(void *); /* 0x004E8EC0 */
    void (*post_warning)(void *,int32_t,int32_t,int32_t); /* 0x004E2970 */
} PharaohSentimentUpdateLive;
void pharaoh_city_sentiment_update_live(const PharaohSentimentUpdateLive *); /* 004E8840 */
#endif
