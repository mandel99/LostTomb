#ifndef PHARAOH_POPULATION_HOUSE_FOOD_CONSUMPTION_H
#define PHARAOH_POPULATION_HOUSE_FOOD_CONSUMPTION_H

#include <stdint.h>

typedef struct PharaohHouseFoodOperations {
    void *user_data;
    void (*rebuild_food)(void *, uint32_t player);              /* 0x0045D630 */
    int32_t (*consumption_rate)(void *, uint32_t player);       /* 0x004C5340 */
} PharaohHouseFoodOperations;

typedef struct PharaohHouseFoodContext {
    uint8_t *buildings;                  /* 0x007999D8, stride 0x108 */
    const int32_t *highest_building;     /* 0x0078D790 */
    uint8_t *players;                    /* 0x00EA1870, stride 0x49D8 */
    const uint32_t *current_player;      /* 0x00EAAC28 */
    const uint8_t *house_food_types;     /* 0x0070CDF4, DWORD per house model, stride 0x58 */
    const uint32_t *editor_active;       /* 0x00784BBC */
    const int32_t *food_count;           /* 0x00F53DD8 */
    const int32_t *food_resources;       /* 0x00F53DDC */
} PharaohHouseFoodContext;

/* Complete typed C translation of Pharaoh.exe 0x0045E420: houses eat their
   population's share (consumption rate percent, split over the model's food
   types) from each available food in the granary food list; the eaten food
   type count goes to BYTE +0x7F and the city maximum to +0x2974. The total
   becomes +0x45DC and +0x45E4 rolls into +0x45E0. In the editor houses are
   simply fed. */
void pharaoh_house_food_consumption(const PharaohHouseFoodContext *c,
    const PharaohHouseFoodOperations *o);

#endif
