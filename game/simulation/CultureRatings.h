#pragma once

#include <stdint.h>

enum {
    CultureRatingRecordCount = 11,
    CultureRatingBandCount = 7
};

typedef struct CultureRatingRecord {
    int32_t coverageIndex;
    int32_t points[CultureRatingBandCount];
    int32_t limits[CultureRatingBandCount - 1];
} CultureRatingRecord;

void CityRatingsCultureLowest(
    const CultureRatingRecord records[CultureRatingRecordCount],
    const int32_t *coverage, int32_t *lowestPoints, int32_t *lowestIndex);

void CityRatingsCultureBonus(
    const CultureRatingRecord records[CultureRatingRecordCount],
    const int32_t *coverage, int32_t lowestPoints, int32_t *bonus);
void CityRatingsReduceProsperityAfterBailout(
    int32_t *prosperity, int32_t *explanation);
void CityRatingsPeaceExplanation(
    int32_t enemiesInCity, int32_t kingdomSoldiersPresent, int32_t rioters,
    int32_t peaceRating, int32_t *explanation);
void CityRatingsKingdomClearYearly(
    int32_t *value0, int32_t *value1, int32_t *value2,
    int32_t *value3, int32_t *value4, int32_t *value5,
    int32_t *value6);
void CityRatingsChangeKingdom(int32_t *value, int32_t delta);

typedef struct CultureRatingContext {
    const CultureRatingRecord *records; /* 0x005C9350, eleven 56-byte records */
    const int32_t *coverage;           /* 0x0078D5F0 array */
    int32_t *lowestPoints;            /* 0x005C9348 */
    int32_t *lowestIndex;             /* 0x00705738 */
    int32_t *bonus;                    /* 0x00705734 */
    /* Player cells at +player*0x49D8; the addresses are those of player 0. */
    int32_t *cityRating;              /* 0x00EA5B3C */
    int32_t *cityExplanation;         /* 0x00EA5CA4 */
} CultureRatingContext;

/* Complete004269B0, its native jump entry0046E1C0 and parent0046E1D0.
   Bind current-player fields and genuine shared scratch cells. Their children
   do not change the current player. No native code-pointer forwarding. */
void CityRatingsUpdateCulture(const CultureRatingContext *);
void CityRatingsUpdateCultureThunk(
    const CultureRatingContext *);
void CityRatingsUpdateCultureAdvisor(
    const CultureRatingContext *);

typedef struct KingdomExplanationContext {
    /* Cells of the current player; the addresses are player 0's, each
       player record is 0x49D8 bytes further. */
    const int32_t *salaryRank;             /* 0x00EA450C */
    const int32_t *playerRank;             /* 0x00EA5CBC */
    int32_t *salaryPenalty;                /* 0x00EA5DF0 */
    const int32_t *tributeUnpaidYears;    /* 0x00EA5D5C */
    const int32_t *ignoredRequestPenalty; /* 0x00EA5DF8 */
    const int32_t *tributeUnpaid;          /* 0x00EA5D58 */
    const int32_t *milestonePenalty;       /* 0x00EA5DF4 */
    const int32_t *kingdomChange;          /* 0x00EA5E00 */
    int32_t *kingdomExplanation;           /* 0x00EA5CB0 */
    const int32_t *enemiesInCity;       /* 0x00EA5EA4 */
    const int32_t *kingdomSoldiersPresent;       /* 0x00EA5EB4 */
    const int32_t *rioters;       /* 0x00EA5C9C */
    const int32_t *peaceRating;            /* 0x00EA5B4C */
    int32_t *peaceExplanation;             /* 0x00EA5CB4 */
} KingdomExplanationContext;

/* Complete0046EC70, using the actual0046E880 C child and wrapped DWORD
   subtraction/increment. All pointers must bind the same actual player. */
void CityRatingsKingdomExplanation(
    const KingdomExplanationContext *);
