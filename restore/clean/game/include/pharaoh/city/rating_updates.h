#ifndef PHARAOH_CITY_RATING_UPDATES_H
#define PHARAOH_CITY_RATING_UPDATES_H

#include <stdint.h>

/* Native state of the city rating updates 0x0046E180..0x0046EF50. Player
   records are 0x00EA1870 + player * 0x49D8; the ratings are DWORDs at
   +0x42CC culture, +0x42D0 prosperity, +0x42D4 monument, +0x42D8 kingdom. */
typedef struct PharaohCityRatingContext {
    uint8_t *players;                 /* 0x00EA1870 */
    const uint32_t *current_player;   /* 0x00EAAC28 */
    const int32_t *current_month;     /* 0x0078D7C0 */
    const int32_t *current_year;      /* 0x0078D7BC */
    const int16_t *start_year;        /* 0x007848D8 */
    const int16_t *kingdom_fixed;     /* 0x00784B60 */
    const int8_t *robber_warning;     /* 0x00E38EA8 */
    const int32_t *kingdom_penalty;   /* 0x00E38EBC */
    const int32_t *milestone_years;   /* 0x00784C98: 25%, 50%, 75% */
    const int32_t *goals;             /* 0x00784C24: culture, prosperity, monument, kingdom */
    const uint8_t *goal_enabled;      /* 0x00784C3C: four BYTE flags */
    const int32_t *population_enabled;/* 0x00784C58 */
    const int32_t *population_goal;   /* 0x00784C5C */
    void *user;
    void (*update_culture)(void *user);                        /* 0x0046E1C0 */
    void (*update_prosperity_cap)(void *user);                 /* 0x0046E7C0 */
    int32_t (*temple_wage_bonus)(void *user);                  /* 0x004C38F0 */
    uint8_t (*has_completed_monument)(void *user);             /* 0x00451B10 */
    void (*prosperity_explanation)(void *user);                /* 0x0046E410 */
    void (*kingdom_clear_yearly)(void *user);                  /* 0x0046E930 */
    void (*kingdom_explanation)(void *user);                   /* 0x0046EC70 */
    double (*monument_rating_value)(void *user, int32_t arg);  /* 0x004F78A0, ST(0) */
} PharaohCityRatingContext;

/* 0x0046E180: culture, kingdom, monument and prosperity cap; prosperity only in
   months 0, 3, 6 and 9. */
void pharaoh_city_ratings_update(PharaohCityRatingContext *c, int32_t yearly);
/* 0x0046E1E0: quarterly prosperity rating change. */
void pharaoh_city_ratings_update_prosperity(PharaohCityRatingContext *c);
/* 0x0046E970: kingdom rating update (yearly part when yearly != 0). */
void pharaoh_city_ratings_update_kingdom(PharaohCityRatingContext *c, int32_t yearly);
/* 0x0046EF50: monument rating from 0x004F78A0, clamped to 0..100. */
void pharaoh_city_ratings_update_monument(PharaohCityRatingContext *c);

#endif
