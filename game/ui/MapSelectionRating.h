#pragma once

#include <stddef.h>
#include <stdint.h>

typedef struct MapSelectionRatingEvent {
    uint8_t reserved00[2];
    uint8_t kind;
    uint8_t reserved03[0x79];
} MapSelectionRatingEvent;

_Static_assert(offsetof(MapSelectionRatingEvent, kind) == 2 &&
               sizeof(MapSelectionRatingEvent) == 0x7c,
               "scenario event rating view");

typedef struct MapSelectionRatingInput {
    /* Native WORD/DWORD fields at 0x784C24, 0x784C28, 0x784C2C, 0x784C30. */
    int32_t ratingTerms[4];                      /* 0x00784C24 */
    int32_t populationRatingEnabled;            /* 0x00784C58 */
    int32_t population;                           /* 0x00784C5C */
    int32_t invasionCount; /* the result of 0x0041E3B0 */
    const MapSelectionRatingEvent *events; /* 0x00785D74 */
    int32_t eventCount;                          /* 0x00785D70 */
    const int16_t *godSettings;                  /* 0x007848E2 */
} MapSelectionRatingInput;

/* Native 0x0041E470. */
int32_t MapSelectionRating(
    const MapSelectionRatingInput *input);
