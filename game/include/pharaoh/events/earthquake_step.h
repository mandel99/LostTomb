#ifndef PHARAOH_EVENTS_EARTHQUAKE_STEP_H
#define PHARAOH_EVENTS_EARTHQUAKE_STEP_H

#include <stdint.h>

#include "pharaoh/events/event_queries.h"

typedef struct PharaohEarthquakeStepOperations {
    void *user_data;
    uint8_t (*due)(void *, PharaohScenarioEvent *event, int32_t mode);         /* 0x0044D680 AL */
    void (*break_tile)(void *, int32_t x, int32_t y);                          /* 0x0044BD50 */
    int32_t (*tile_free)(void *, int32_t x, int32_t y);                        /* 0x0044BD20 */
    int32_t (*announcement_text)(void *, PharaohScenarioEvent *event);         /* 0x0044F660 */
    void (*build_payload)(void *, PharaohScenarioEvent *event, PharaohEventMessagePayload *p); /* 0x0044E6F0 */
    void (*post)(void *, int32_t message, int32_t tile, PharaohEventMessagePayload *payload); /* 0x004E0CF0 (m, 0, tile, p, 0) */
} PharaohEarthquakeStepOperations;

typedef struct PharaohEarthquakeStepState {
    uint32_t *event_popup;          /* 0x00E950DC */
    const int32_t *map_grid_start;  /* 0x00BCA2D8 */
    const int32_t *map_width;       /* 0x00BCA2D0 */
    const int32_t *map_height;      /* 0x00BCA2D4 */
    const uint32_t *random;         /* 0x00D3B374 */
} PharaohEarthquakeStepState;

/* Complete typed C translation of Pharaoh.exe 0x0044BE30 (fastcall event):
   a due earthquake (type 3) starts at its first location and is announced
   (0x105); while active, every `delay` ticks one of the four crack fronts
   (chosen by random & 15) advances one tile while it stays free, until
   max(amount * 25, 25) advances. AL 1 while it runs. */
uint8_t pharaoh_earthquake_step(const PharaohEarthquakeStepState *s,
    const PharaohEarthquakeStepOperations *o, PharaohScenarioEvent *event);

#endif
