#include "simulation/FloodSettings.h"

#include <stddef.h>

_Static_assert(sizeof(FloodplainSettings) == 0x24 &&
    offsetof(FloodplainSettings, quality) == 0x14 &&
    offsetof(FloodplainSettings, nextQuality) == 0x1c &&
    offsetof(FloodplainSettings, lastQuality) == 0x20,
    "native flood settings layout");

/* Existing completed leaves moved from FloodSimulation.c without changing
 * their algorithms. Native entries004BD330,004BD360,004BD580,004BD5D0. */
void FloodplainSettingsSetDefaults(FloodplainSettings *s)
{
    s->initialSeason = 180;
    s->initialDuration = 70;
    s->initialQuality = 100;
    s->season = 180;
    s->duration = 70;
    s->quality = 100;
    s->reserved = 0;
    s->nextQuality = 100;
}

void FloodplainSettingsInitialize(FloodplainSettings *s)
{
    s->season = s->initialSeason;
    s->duration = s->initialDuration;
    s->quality = s->initialQuality;
    s->nextQuality = s->initialQuality;
    s->reserved = 0;
}

void FloodplainSettingsResetSeason(FloodplainSettings *s)
{
    s->season = s->initialSeason;
    s->duration = s->initialDuration;
}

void FloodplainSettingsResetNextQuality(FloodplainSettings *s)
{
    s->nextQuality = s->initialQuality;
}
