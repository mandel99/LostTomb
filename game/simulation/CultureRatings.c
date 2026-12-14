#include "simulation/CultureRatings.h"
#include "ui/WindowStateActions.h"

static int32_t SignedDword(uint32_t bits)
{
    return bits <= INT32_MAX ? (int32_t)bits :
        (int32_t)((int64_t)bits - INT64_C(0x100000000));
}

static int32_t AddDword(int32_t first, int32_t second)
{
    return SignedDword((uint32_t)first + (uint32_t)second);
}

_Static_assert(sizeof(CultureRatingRecord) == 56,
    "native culture-rating record size changed");

/* Complete C translation of Pharaoh.exe 0x00426A00. */
void CityRatingsCultureLowest(
    const CultureRatingRecord records[CultureRatingRecordCount],
    const int32_t *coverage, int32_t *lowestPoints, int32_t *lowestIndex)
{
    int32_t index;

    int32_t lowest = 100;
    for (index = 0; index < CultureRatingRecordCount; ++index) {
        const CultureRatingRecord *record = &records[index];
        const int32_t value = coverage[record->coverageIndex];
        int32_t points;

        if (value <= record->limits[0]) points = record->points[0];
        else if (value < record->limits[1]) points = record->points[1];
        else if (value < record->limits[2]) points = record->points[2];
        else if (value < record->limits[3]) points = record->points[3];
        else if (value < record->limits[4]) points = record->points[4];
        else if (value < record->limits[5]) points = record->points[5];
        else points = record->points[6];

        if (points < lowest) {
            *lowestIndex = index;
            lowest = points;
        }
    }
    *lowestPoints = lowest;
}

/* Complete C translation of Pharaoh.exe 0x00426A80. */
void CityRatingsCultureBonus(
    const CultureRatingRecord records[CultureRatingRecordCount],
    const int32_t *coverage, int32_t lowestPoints, int32_t *bonus)
{
    static const int32_t upperBounds[6] = {1, 20, 40, 60, 80, 100};
    int32_t index;

    int32_t total = 0;
    for (index = 0; index < CultureRatingRecordCount; ++index) {
        const CultureRatingRecord *record = &records[index];
        const int32_t value = coverage[record->coverageIndex];
        int32_t band = 0;

        while (band < 6 && value >= upperBounds[band]) ++band;
        if (AddDword(record->points[band], 30) < lowestPoints) total += 5;
    }
    *bonus = total;
}

/* Complete C translation of Pharaoh.exe 0x0046E840. */
void CityRatingsReduceProsperityAfterBailout(
    int32_t *prosperity, int32_t *explanation)
{
    const uint32_t reduced = (uint32_t)*prosperity - 3u;
    *prosperity = SignedDword(reduced);
    if (*prosperity < 0) *prosperity = 0;
    *explanation = 8;
}

/* Complete C translation of Pharaoh.exe 0x0046E880. */
void CityRatingsPeaceExplanation(
    int32_t enemiesInCity, int32_t kingdomSoldiersPresent, int32_t rioters,
    int32_t peaceRating, int32_t *explanation)
{
    if (enemiesInCity != 0) *explanation = 8;
    else if (kingdomSoldiersPresent != 0) *explanation = 7;
    else if (rioters != 0) *explanation = 6;
    else if (peaceRating < 10) *explanation = 0;
    else if (peaceRating < 30) *explanation = 1;
    else if (peaceRating < 60) *explanation = 2;
    else if (peaceRating < 90) *explanation = 3;
    else if (peaceRating < 100) *explanation = 4;
    else *explanation = 5;
}

/* Complete C translation of Pharaoh.exe 0x0046E930. */
void CityRatingsKingdomClearYearly(
    int32_t *value0, int32_t *value1, int32_t *value2,
    int32_t *value3, int32_t *value4, int32_t *value5,
    int32_t *value6)
{
    *value0 = 0;
    *value1 = 0;
    *value2 = 0;
    *value3 = 0;
    *value4 = 0;
    *value5 = 0;
    *value6 = 0;
}

/* Complete C translation of Pharaoh.exe 0x004E96C0. */
void CityRatingsChangeKingdom(int32_t *value, int32_t delta)
{
    *value = AddDword(*value, delta);
    if (*value < 0) *value = 0;
    if (*value > 100) *value = 100;
}

void CityRatingsUpdateCulture(const CultureRatingContext *c)
{
    CityRatingsCultureLowest(c->records, c->coverage,
        c->lowestPoints, c->lowestIndex);
    CityRatingsCultureBonus(c->records, c->coverage,
        *c->lowestPoints, c->bonus);
    int32_t rating = AddDword(*c->lowestPoints, *c->bonus);
    if (rating >= 100) rating = 100;
    else if (rating < 0) rating = 0;
    const int32_t lowestIndex = *c->lowestIndex;
    *c->cityRating = rating;
    *c->cityExplanation = lowestIndex;
}

void CityRatingsUpdateCultureThunk(
    const CultureRatingContext *c)
{
    CityRatingsUpdateCulture(c);
}

void CityRatingsUpdateCultureAdvisor(
    const CultureRatingContext *c)
{
    CityRatingsUpdateCultureThunk(c);
    CityRatingsStoreCultureLowest(c->cityExplanation,
        *c->lowestIndex);
}

void CityRatingsKingdomExplanation(
    const KingdomExplanationContext *c)
{
    *c->salaryPenalty = 0;
    const int32_t subtrahend = *c->playerRank;
    int32_t difference = SignedDword(
        (uint32_t)*c->salaryRank - (uint32_t)subtrahend);
    if (difference > 0) {
        if (subtrahend != 0) difference = AddDword(difference, 1);
        *c->salaryPenalty = difference;
    }
    CityRatingsPeaceExplanation(*c->enemiesInCity,
        *c->kingdomSoldiersPresent, *c->rioters,
        *c->peaceRating, c->peaceExplanation);
    difference = *c->salaryPenalty;
    int32_t reason;
    if (difference >= 8) reason = 1;
    else {
        const int32_t first = *c->tributeUnpaidYears;
        if (first >= 3) reason = 2;
        else {
            const int32_t second = *c->ignoredRequestPenalty;
            if (second >= 5) reason = 3;
            else if (difference >= 5) reason = 4;
            else if (first >= 2) reason = 5;
            else if (second >= 3) reason = 6;
            else if (difference >= 3) reason = 7;
            else if (*c->tributeUnpaid != 0) reason = 8;
            else if (difference >= 2) reason = 9;
            else if (*c->milestonePenalty != 0) reason = 10;
            else if (difference != 0) reason = 11;
            else {
                const int32_t last = *c->kingdomChange;
                if (last == 2) reason = 12;
                else if (last == 1) reason = 13;
                else reason = 0;
            }
        }
    }
    *c->kingdomExplanation = reason;
}
