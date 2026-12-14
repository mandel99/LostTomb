/* City rating updates (Pharaoh.exe 0x0046E180, 0x0046E1E0, 0x0046E970, 0x0046EF50). */
#include "city/RatingUpdates.h"

#include "scenario/PlayerRecord.h"
#include "core/PercentageAdjust.h"
#include "core/PercentageScale.h"

static ScenarioPlayerRuntime *Player(CityRatingContext *c)
{
    return (ScenarioPlayerRuntime *)(void *)c->players + *c->currentPlayer;
}

static void ClampRating(int32_t *rating)
{
    if (*rating < 0)
        *rating = 0;
    if (*rating > 100)
        *rating = 100;
}

void CityRatingsUpdate(CityRatingContext *c, int32_t yearly)
{
    c->updateCulture(c->user);
    CityRatingsUpdateKingdom(c, yearly);
    CityRatingsUpdateMonument(c);
    c->updateProsperityCap(c->user);
    if (*c->currentMonth == 0 || *c->currentMonth == 3 || *c->currentMonth == 6 ||
        *c->currentMonth == 9)
        CityRatingsUpdateProsperity(c);
}

void CityRatingsUpdateProsperity(CityRatingContext *c)
{
    const int32_t bonus = c->templeWageBonus(c->user);
    int32_t change = 0, value, workersNeeded, workersIdle;
    const int32_t salaries = (int32_t)Player(c)->constructionPreviousYear;
    const int32_t income = (int32_t)Player(c)->goldIncomePreviousYear + (int32_t)Player(c)->carriedIncomePreviousYear + (int32_t)Player(c)->taxesPreviousYear +
        (int32_t)Player(c)->tradeIncomePreviousYear;
    const int32_t expenses = (int32_t)Player(c)->salaryPreviousYear + (int32_t)Player(c)->interestPreviousYear + (int32_t)Player(c)->wagesPreviousYear +
        (int32_t)Player(c)->tradeExpensePreviousYear + salaries;
    if (income - expenses > 0)
        change = 5;
    else if (salaries / 2 - expenses + income > 0)
        change = 3;
    else if (income - expenses < 0)
        change = -8;
    else if (salaries - expenses + income < 0)
        change = -5;
    if ((int32_t)Player(c)->tradeIncomePreviousYear > (int32_t)Player(c)->tradeExpensePreviousYear)
        ++change;
    else if ((int32_t)Player(c)->tradeIncomePreviousYear < (int32_t)Player(c)->tradeExpensePreviousYear)
        --change;
    if (Player(c)->laborUnfilled < 1) {
        value = Player(c)->unemploymentRate;
        if (value < 5)
            change += 2;
        else if (value > 9)
            change -= value < 15 ? 1 : value < 20 ? 2 : 3;
    } else {
        --change;
    }
    if (Player(c)->prosperitySupplyLevel >= 0 && Player(c)->prosperitySupplyLevel < 2)
        --change;
    value = Player(c)->wageUnitsPreviousYear / 12 - Player(c)->wageRateKingdom - bonus;
    if (value >= 6)
        change += 2;
    else if (value >= 1)
        ++change;
    else if (value < -10)
        change -= 3;
    else if (value < -5)
        change -= 2;
    else if (value < 0)
        --change;
    workersNeeded = ScaleValueToPercent(Player(c)->populationInPoorHousing,
        Player(c)->population).value;
    workersIdle = ScaleValueToPercent(Player(c)->populationInFineHousing,
        Player(c)->population).value;
    if (workersNeeded > 0x5f)
        --change;
    if (workersIdle > 10)
        change += 2;
    if (Player(c)->tributeUnpaid != 0)
        --change;
    if (Player(c)->venueShows[3][0] > 0)
        ++change;
    if (c->hasCompletedMonument(c->user) != 0)
        ++change;
    change += Player(c)->prosperityRating;
    Player(c)->prosperityRating = change;
    if (Player(c)->prosperityCap < change)
        Player(c)->prosperityRating = Player(c)->prosperityCap;
    ClampRating(&Player(c)->prosperityRating);
    c->prosperityExplanation(c->user);
}

static void Milestone(CityRatingContext *c, int32_t percent)
{
    const ScenarioPlayerRuntime *p = Player(c);
    const int32_t rating[4] = { p->cultureRating, p->prosperityRating, p->monumentRating, p->kingdomRating };
    int met = 1, i;
    for (i = 0; i < 3; ++i) {
        if (c->goalEnabled[i] != 0 &&
            rating[i] < AdjustByPercentage(c->goals[i], percent))
            met = 0;
        if (i == 1 && *c->populationEnabled != 0 &&
            Player(c)->population < AdjustByPercentage(*c->populationGoal, percent))
            met = 0;
    }
    if (c->goalEnabled[3] != 0 &&
        Player(c)->kingdomRating < AdjustByPercentage(c->goals[3], percent))
        met = 0;
    if (met) {
        Player(c)->kingdomRating += 5;
    } else {
        Player(c)->kingdomRating += -2;
        Player(c)->milestonePenalty = 2;
    }
}

void CityRatingsUpdateKingdom(CityRatingContext *c, int32_t yearly)
{
    int32_t months, missing, start;
    if (*c->kingdomFixed != 0) {
        Player(c)->kingdomRating = 0x32;
        return;
    }
    months = Player(c)->giftSent + 1;
    Player(c)->giftSent = months;
    if (months > 0xb)
        Player(c)->giftCount = 0;
    if (yearly != 0) {
        Player(c)->salaryPenalty = 0;
        Player(c)->milestonePenalty = 0;
        Player(c)->ignoredRequestPenalty = 0;
        if (*c->robberWarning > 1 || *c->kingdomPenalty != 0)
            Player(c)->kingdomRating += -1;
        if (Player(c)->tributeUnpaid == 0) {
            if ((int32_t)Player(c)->expensesPreviousYear < (int32_t)Player(c)->incomePreviousYear)
                Player(c)->kingdomRating += 1;
        } else {
            const int32_t years = Player(c)->tributeUnpaidYears;
            Player(c)->kingdomRating += years < 2 ? -3 : years < 3 ? -5 : -8;
        }
        missing = Player(c)->rankClamped - Player(c)->initialRank;
        if (Player(c)->initialRank == 0) {
            if (missing > 0) {
                Player(c)->kingdomRating += -missing;
                Player(c)->salaryPenalty = missing;
            }
        } else if (missing > 0) {
            Player(c)->kingdomRating += -missing;
            Player(c)->salaryPenalty = missing + 1;
        } else if (missing < 0) {
            Player(c)->kingdomRating += 1;
        }
        start = *c->startYear;
        if (*c->currentYear == start + c->milestoneYears[0])
            Milestone(c, 0x19);
        else if (*c->currentYear == c->milestoneYears[1] + start)
            Milestone(c, 0x32);
        else if (*c->currentYear == start + c->milestoneYears[2])
            Milestone(c, 0x4b);
        c->kingdomClearYearly(c->user);
        {
            const int32_t last = Player(c)->kingdomRatingLast, now = Player(c)->kingdomRating;
            if (last < now)
                Player(c)->kingdomChange = 2;
            else if (last == now)
                Player(c)->kingdomChange = 1;
            else
                Player(c)->kingdomChange = 0;
            Player(c)->kingdomRatingLast = Player(c)->kingdomRating;
        }
    }
    ClampRating(&Player(c)->kingdomRating);
    c->kingdomExplanation(c->user);
}

/* __ftol 0x0056133C: 64-bit truncation, low DWORD returned in EAX. */
static int32_t FtolLow(double v)
{
    if (!(v > -9223372036854775808.0 && v < 9223372036854775808.0))
        return 0;
    return (int32_t)(uint32_t)(uint64_t)(int64_t)v;
}

void CityRatingsUpdateMonument(CityRatingContext *c)
{
    const int32_t value = FtolLow(c->monumentRatingValue(c->user, 0));
    Player(c)->monumentRating = value;
    if (value < 0)
        Player(c)->monumentRating = 0;
    if (Player(c)->monumentRating > 100)
        Player(c)->monumentRating = 100;
    Player(c)->monumentRatingReset = 0;
}
