#ifndef PHARAOH_CITY_HEALTH_RATING_LIVE_H
#define PHARAOH_CITY_HEALTH_RATING_LIVE_H
#include <stddef.h>
#include "pharaoh/building/house_health.h"
#include "pharaoh/simulation/disease.h"
#include "pharaoh/religion/god_effects.h"
typedef struct PharaohHealthPlayerLive {
    uint8_t reserved_00[0x14];
    int32_t target_health,health;
    uint8_t reserved_1c[8];
    int32_t population;
    uint8_t reserved_28[0x4478-0x28];
    int16_t temple_enabled;
    uint8_t reserved_447a[0x472c-0x447a];
    int32_t temple_id;
    uint8_t reserved_4730[0x4750-0x4730];
    int32_t plague_house_count;
    uint8_t reserved_4754[0x49d8-0x4754];
} PharaohHealthPlayerLive;
_Static_assert(sizeof(PharaohHealthPlayerLive)==0x49d8 && offsetof(PharaohHealthPlayerLive,plague_house_count)==0x4750 && offsetof(PharaohHealthPlayerLive,temple_id)==0x472c,"native player layout");
typedef struct PharaohHealthRatingLive {
    PharaohHealthPlayerLive *players; /* 0x00EA1870 */
    PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    const uint32_t *current_player; /* 0x00EAAC28 */
    const int8_t *robber_warning; /* 0x00E38EA8 */
    const int32_t *scenario_penalty; /* 0x00E38EBC */
    uint8_t *recalculate; /* 0x00EAAC2C */
    const int32_t (*population_bonus)[2]; /* 0x005E4B8C, 10 pairs, writable native table */
    PharaohHouseHealthContext *house;
    PharaohDiseaseUpdateContext *disease;
    PharaohGodEffectContext *gods;
    PharaohRandomGeneratorContext *random;
    void *user;
    void (*post_message)(void *,int32_t,int32_t,int32_t); /* 0x004E2970 */
    /* Preserve native IDIV exception if percentage status is overflow. */
    void (*divide_fault)(void *);
} PharaohHealthRatingLive;
void pharaoh_city_health_update_rating_live(PharaohHealthRatingLive *c); /* 004E81D0 */
#endif
