#ifndef PHARAOH_SENTIMENT_UPDATE_LIVE_H
#define PHARAOH_SENTIMENT_UPDATE_LIVE_H
#include "pharaoh/building/model_types.h"
#include "pharaoh/building/type_queries.h"
#include <stdint.h>
typedef struct PharaohSentimentUpdateLive {
    uint8_t *players; /* EA1870, stride 49D8 */
    const int32_t *current_player; /* EAAC28 */
    PharaohBuildingTypeRecord *buildings; /* 7999D8, 4000 records */
    const PharaohHouseModel *models; /* 70CDCC */
    const int32_t *tax_mood; /* EA1384, 11 DWORDs per tax setting */
    const int32_t *base_mood; /* 5D199C, low bytes */
    const int32_t *difficulty; /* E39080 */
    const int8_t *warning_mode; /* E38EA8 */
    const int32_t *scenario_mode; /* E38EBC */
    void *user;
    int32_t (*wage_bonus)(void *); /* 4C38F0 */
    int32_t (*house_population)(void *,int32_t); /* 458F80 */
    void (*remove_census)(void *,int32_t,int32_t); /* 4E9350 */
    int32_t (*housing_mood)(void *); /* 4E8EC0 */
    void (*post_warning)(void *,int32_t,int32_t,int32_t); /* 4E2970 */
} PharaohSentimentUpdateLive;
void pharaoh_city_sentiment_update_live(const PharaohSentimentUpdateLive *); /* 004E8840 */
#endif
