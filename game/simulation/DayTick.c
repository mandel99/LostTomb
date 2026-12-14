/* Game calendar: day, month and year tick. */
#include "simulation/DayTick.h"

#include "scenario/PlayerRecord.h"
#include <stddef.h>
#include "ui/MessageIds.h"

static ScenarioPlayerRuntime *Player(const DayTickContext *c)
{
    return (ScenarioPlayerRuntime *)(void *)c->players + *c->currentPlayer;
}

static void Run(const DayTickOperations *o, DayTickStep first, DayTickStep last)
{
    for (int32_t s = (int32_t)first; s <= (int32_t)last; ++s) {
        o->step(o->userData, (DayTickStep)s);
    }
}

void GameDayTick(const DayTickContext *c, const DayTickOperations *o)
{
    ScenarioPlayerRuntime *p;

    ++*c->totalDays;
    if (++*c->day > 0x0f) {
        *c->day = 0;
        p = Player(c);
        p->migrationNewcomersPrevious = p->migrationNewcomers;
        p->migrationNewcomers = 0;
        p->crimeLevel = 0;
        p->criminals = 0;
        p->monthsSinceFestival = p->monthsSinceFestival + 1;
        Run(o, DayStepHealthRating, DayStepRoads);
        o->refreshWater(o->userData, 0, 0, *c->mapWidth - 1, *c->mapHeight - 1, 0);
        Run(o, DayStepLandRoutes, DayStepSortMessages);
        ++*c->month;
        Run(o, DayStepLocusts, DayStepTombMaterials);
        if (*c->month <= 0x0b) {
            o->updateRatings(o->userData, 0);
        } else {
            *c->month = 0;
            *c->autosaveDone = 0;
            ++*c->year;
            *c->yearlyCounter = 0;
            Run(o, DayStepYearHousePopulation, DayStepFireDirection);
            o->updateRatings(o->userData, 1);
            o->step(o->userData, DayStepKingdomGroup);
        }
        if (*c->month == 0 || *c->month == 6) {
            Player(c)->cityStateWord = 2;
        }
        Run(o, DayStepPopulationHistory, DayStepFestivals);
        if (*c->autosaveDone == 0 && *c->autosaveEnabled == 1) {
            o->autosave(o->userData, c->autosaveFile);
        }
    }
    if (*c->day == 0 || *c->day == 8) {
        o->step(o->userData, DayStepSentiment);
        if (*c->day == 8) {
            o->step(o->userData, DayStepFloodPrediction);
        }
    }
    o->step(o->userData, DayStepHousePopulation);
    p = Player(c);
    if (*c->tutorialA != 0 && p->tutorialActiveA == 0) {
        p->tutorialActiveA = 1;
        *c->eventPopup = 1;
    }
    if (*c->tutorialB != 0 && p->tutorialActiveB == 0) {
        p->tutorialActiveB = 1;
        *c->eventPopup = 1;
        o->post(o->userData, MessageHealth);
    }
    if (*c->tutorialC == 0 && Player(c)->population >= 0x96) {
        o->tutorialFlag(o->userData, 1);
    }
}
