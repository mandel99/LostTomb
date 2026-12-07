#ifndef PHARAOH_SIMULATION_CULTURE_RATINGS_H
#define PHARAOH_SIMULATION_CULTURE_RATINGS_H

#include <stdint.h>

enum {
    PHARAOH_CULTURE_RATING_RECORD_COUNT = 11,
    PHARAOH_CULTURE_RATING_BAND_COUNT = 7
};

typedef struct PharaohCultureRatingRecord {
    int32_t coverage_index;
    int32_t points[PHARAOH_CULTURE_RATING_BAND_COUNT];
    int32_t limits[PHARAOH_CULTURE_RATING_BAND_COUNT - 1];
} PharaohCultureRatingRecord;

void pharaoh_city_ratings_culture_lowest(
    const PharaohCultureRatingRecord records[PHARAOH_CULTURE_RATING_RECORD_COUNT],
    const int32_t *coverage, int32_t *lowest_points, int32_t *lowest_index);

void pharaoh_city_ratings_culture_bonus(
    const PharaohCultureRatingRecord records[PHARAOH_CULTURE_RATING_RECORD_COUNT],
    const int32_t *coverage, int32_t lowest_points, int32_t *bonus);
void pharaoh_city_ratings_reduce_prosperity_after_bailout(
    int32_t *prosperity, int32_t *explanation);
void pharaoh_city_ratings_peace_explanation(
    int32_t condition_8, int32_t condition_7, int32_t condition_6,
    int32_t peace_rating, int32_t *explanation);
void pharaoh_city_ratings_kingdom_clear_yearly(
    int32_t *value_0, int32_t *value_1, int32_t *value_2,
    int32_t *value_3, int32_t *value_4, int32_t *value_5,
    int32_t *value_6);
void pharaoh_city_ratings_change_kingdom(int32_t *value, int32_t delta);

typedef struct PharaohCultureRatingContext {
    const PharaohCultureRatingRecord *records; /* 0x005C9350, eleven 56-byte records */
    const int32_t *coverage;           /* 0x0078D5F0 array */
    int32_t *lowest_points;            /* 0x005C9348 */
    int32_t *lowest_index;             /* 0x00705738 */
    int32_t *bonus;                    /* 0x00705734 */
    /* Player cells at +player*0x49D8; the addresses are those of player 0. */
    int32_t *city_rating;              /* 0x00EA5B3C */
    int32_t *city_explanation;         /* 0x00EA5CA4 */
} PharaohCultureRatingContext;

/* Complete004269B0, its native jump entry0046E1C0 and parent0046E1D0.
   Bind current-player fields and genuine shared scratch cells. Their children
   do not change the current player. No native code-pointer forwarding. */
void pharaoh_city_ratings_update_culture(const PharaohCultureRatingContext *);
void pharaoh_city_ratings_update_culture_thunk(
    const PharaohCultureRatingContext *);
void pharaoh_city_ratings_update_culture_advisor(
    const PharaohCultureRatingContext *);

typedef struct PharaohKingdomExplanationContext {
    /* Cells of the current player; the addresses are player 0's, each
       player record is 0x49D8 bytes further. */
    const int32_t *salary_rank;             /* 0x00EA450C */
    const int32_t *player_rank;             /* 0x00EA5CBC */
    int32_t *salary_penalty;                /* 0x00EA5DF0 */
    const int32_t *tribute_unpaid_years;    /* 0x00EA5D5C */
    const int32_t *ignored_request_penalty; /* 0x00EA5DF8 */
    const int32_t *tribute_unpaid;          /* 0x00EA5D58 */
    const int32_t *milestone_penalty;       /* 0x00EA5DF4 */
    const int32_t *kingdom_change;          /* 0x00EA5E00 */
    int32_t *kingdom_explanation;           /* 0x00EA5CB0 */
    const int32_t *peace_condition_8;       /* 0x00EA5EA4 */
    const int32_t *peace_condition_7;       /* 0x00EA5EB4 */
    const int32_t *peace_condition_6;       /* 0x00EA5C9C */
    const int32_t *peace_rating;            /* 0x00EA5B4C */
    int32_t *peace_explanation;             /* 0x00EA5CB4 */
} PharaohKingdomExplanationContext;

/* Complete0046EC70, using the actual0046E880 C child and wrapped DWORD
   subtraction/increment. All pointers must bind the same actual player. */
void pharaoh_city_ratings_kingdom_explanation(
    const PharaohKingdomExplanationContext *);

#endif
