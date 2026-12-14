#pragma once

#include <stdint.h>

#include "events/EventQueries.h"

typedef struct EarthquakeStepOperations {
    void *userData;
    uint8_t (*due)(void *, ScenarioEvent *event, int32_t mode);         /* 0x0044D680 AL */
    void (*breakTile)(void *, int32_t x, int32_t y);                          /* 0x0044BD50 */
    int32_t (*tileFree)(void *, int32_t x, int32_t y);                        /* 0x0044BD20 */
    int32_t (*announcementText)(void *, ScenarioEvent *event);         /* 0x0044F660 */
    void (*buildPayload)(void *, ScenarioEvent *event, EventMessagePayload *p); /* 0x0044E6F0 */
    void (*post)(void *, int32_t message, int32_t tile, EventMessagePayload *payload); /* 0x004E0CF0 (m, 0, tile, p, 0) */
} EarthquakeStepOperations;

typedef struct EarthquakeStepState {
    uint32_t *eventPopup;          /* 0x00E950DC */
    const int32_t *mapGridStart;  /* 0x00BCA2D8 */
    const int32_t *mapWidth;       /* 0x00BCA2D0 */
    const int32_t *mapHeight;      /* 0x00BCA2D4 */
    const uint32_t *random;         /* 0x00D3B374 */
} EarthquakeStepState;

/* Complete typed C translation of Pharaoh.exe 0x0044BE30 (fastcall event):
   a due earthquake (type 3) starts at its first location and is announced
   (0x105); while active, every `delay` ticks one of the four crack fronts
   (chosen by random & 15) advances one tile while it stays free, until
   max(amount * 25, 25) advances. AL 1 while it runs. */
uint8_t EarthquakeStep(const EarthquakeStepState *s,
    const EarthquakeStepOperations *o, ScenarioEvent *event);
