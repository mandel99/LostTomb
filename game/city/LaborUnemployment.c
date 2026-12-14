#include "city/LaborUnemployment.h"
#include "ui/MessageIds.h"
#include "scenario/PlayerRecord.h"

enum {
    SenateIncreaseLimit = 5,
    PercentScale = 100,
    WorkersMessageDelay = 6
};

/* 0x00459350: allocate labor, smooth the senate unemployment figure and
   announce a new worker shortage once the scenario has started. */
void CityLaborUpdateUnemployment(const UnemploymentContext *context)
{
    const int32_t priorShortage = context->cities[*context->currentPlayer].laborUnfilled;
    CityRecord *city;
    int32_t current, previous;

    (void)CityLaborAllocateCategories(context->labor);
    city = &context->cities[*context->currentPlayer];
    current = city->unemploymentRate;
    previous = city->unemploymentPercentageForSenate;
    if (current < previous || current - SenateIncreaseLimit < previous) {
        city->unemploymentPercentageForSenate = current;
    } else {
        city->unemploymentPercentageForSenate = previous + SenateIncreaseLimit;
    }
    if (city->unemploymentPercentageForSenate > PercentScale) {
        city->unemploymentPercentageForSenate = PercentScale;
    }
    if (priorShortage == 0 && city->laborUnfilled > 0 &&
        (int32_t)*context->scenarioStartYear <= *context->currentYear &&
        *context->workersMessageDelay < 1) {
        *context->workersMessageDelay = WorkersMessageDelay;
        CityMessagePost(context->messages, MessageEmployeesNeeded, 0, 0, NULL, 0);
    }
}
