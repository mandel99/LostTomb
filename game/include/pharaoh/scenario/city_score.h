#ifndef PHARAOH_SCENARIO_CITY_SCORE_H
#define PHARAOH_SCENARIO_CITY_SCORE_H

#include <stdint.h>

typedef struct PharaohCityScoreOperations {
    void *user_data;
    /* 0x004F1310 report; the percentage is its DWORD +0x34. */
    int32_t (*pyramid_progress)(void *, int32_t building);
    /* (building, 0) progress percentages of the other monuments by type:
       0xD5 0x00542AD0, 0xDE 0x004DF040, 0xE1 0x0040D940 (0x006FD5D8),
       0xE3 0x00417050 (0x006FD368), 0xE4 0x004E6710 (0x006DE548),
       0xE5 0x00545740 (0x006F9320), 0xE6 0x00401540 (0x006DE650),
       0xEA 0x00558BE0 (0x006F5648), 0xEB 0x00555E80 (0x006DE9E0),
       0xEC 0x0054F470 (0x006E9188). */
    int32_t (*monument_progress)(void *, int32_t type, int32_t building);
} PharaohCityScoreOperations;

typedef struct PharaohCityScoreContext {
    const uint8_t *buildings;            /* 0x007999D8, stride 0x108: type WORD +0x10, BYTE +0x55 */
    const uint8_t *players;              /* 0x00EA1870, stride 0x49D8 */
    const uint32_t *current_player;      /* 0x00EAAC28 */
    const int16_t *monument_points;      /* 0x005D19D4, 16-byte rows by monument kind */
} PharaohCityScoreContext;

/* Complete typed C translation of Pharaoh.exe 0x0041C380: the city score
   from the three monument slots (points of completed monuments), the summed
   ratings, population, treasury per period and the player factor +0x47A8,
   minus the stored base +0x44A0. The native x87 expression order is kept;
   the result is truncated toward zero (0x0056133C). */
int32_t pharaoh_city_score(const PharaohCityScoreContext *c, const PharaohCityScoreOperations *o,
    int32_t periods);

#endif
