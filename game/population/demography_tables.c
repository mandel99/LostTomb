/* Native data from restore/metadata/population-demography-native.json,
   pinned Pharaoh.exe SHA-256 fde7cd6542ab00e3952d0366c0c5c52dde59a70160280f172e24d41406d33c8d.
   Evidence IDs: ev_8987a2654fbc8c3fd5a07bcb10ded72a8171f16864994b0348ed91e61445b0ea,
   ev_57e101a064125deb7531a0be2b2fbd43fd68d9a5fb2593daa026e7996185f9e2. */
#include "pharaoh/population/demography_tables.h"

const int32_t pharaoh_population_birth_rates[10] = {
    0, 3, 16, 9, 2, 0, 0, 0, 0, 0
};

const int32_t pharaoh_population_death_rates[11][10] = {
    {20, 10, 5, 10, 20, 30, 50, 85, 100, 100},
    {15, 8, 4, 8, 16, 25, 45, 70, 90, 100},
    {10, 6, 2, 6, 12, 20, 30, 55, 80, 90},
    {5, 4, 0, 4, 8, 15, 25, 40, 65, 80},
    {3, 2, 0, 2, 6, 12, 20, 30, 50, 70},
    {2, 0, 0, 0, 4, 8, 15, 25, 40, 60},
    {1, 0, 0, 0, 2, 6, 12, 20, 30, 50},
    {0, 0, 0, 0, 0, 4, 8, 15, 20, 40},
    {0, 0, 0, 0, 0, 2, 6, 10, 15, 30},
    {0, 0, 0, 0, 0, 0, 4, 5, 10, 20},
    {0, 0, 0, 0, 0, 0, 0, 2, 5, 10}
};
