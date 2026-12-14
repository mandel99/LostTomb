#pragma once
#include <stdint.h>
#include "scenario/PlayerRecord.h"
#include "building/TypeQueries.h"
#include "population/AgeCounts.h"
typedef struct PlayerCensusLive {
    ScenarioPlayerRuntime *players; /* 0x00EA1870 */
    const int32_t *currentPlayer; /* 0x00EAAC28 */
    /* peopleAtAge of players 0 and 1 */
    int16_t *peopleAtAge[2];      /* 0x00EA3E34 0x00EA880C */
    const uint32_t *randomPool;    /* 0x00D3B1C8 */
    const int32_t *randomPoolIndex; /* 0x00D3B1C4 */
    BuildingTypeRecord *buildings; /* 0x007999D8 */
} PlayerCensusLive;
/* 0x004E91E0 */
void PopulationAddDisplacedToCensus(const PlayerCensusLive *c,int32_t player,int32_t people);
/* 0x004E8EC0; provisional name, thresholds are native */
int32_t PopulationRatioPenalty(const PlayerCensusLive *c);
/* 0x004E8DB0 */
void PopulationUpdateHouseNativeE4(const PlayerCensusLive *c);
