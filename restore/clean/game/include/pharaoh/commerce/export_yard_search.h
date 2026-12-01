#ifndef PHARAOH_COMMERCE_EXPORT_YARD_SEARCH_H
#define PHARAOH_COMMERCE_EXPORT_YARD_SEARCH_H

#include <stdint.h>

typedef struct PharaohExportYardOperations {
    void *user_data;
    uint32_t (*can_export)(void *, uint32_t player, int32_t trader, int32_t resource); /* 0x004434E0 */
    int32_t (*storage_amount)(void *, int32_t building, int32_t resource);            /* 0x0045D510 */
    int32_t (*distance)(void *, int32_t x1, int32_t y1, int32_t x2, int32_t y2,
        int32_t region1, int32_t region2);                                            /* 0x0045DC50 */
    int32_t (*road_access)(void *, int32_t x, int32_t y, int32_t size);               /* 0x00480180 */
} PharaohExportYardOperations;

typedef struct PharaohExportYardContext {
    const uint8_t *buildings;            /* 0x007999D8, stride 0x108, ids 1..3999 */
    uint8_t *players;                    /* 0x00EA1870, stride 0x49D8, resource +0x4494 */
    const uint32_t *current_player;      /* 0x00EAAC28 */
    int32_t *exportable;                 /* 0x00775780, [1..35] */
    int32_t *road_x, *road_y;            /* 0x00D3B4E4/0x00D3B4E0 */
} PharaohExportYardContext;

/* Complete typed C translation of Pharaoh.exe 0x00445AC0: rotates the
   player's export resource (+0x4494, 1..35) to the next one `trader`
   buys, then picks the storage yard (0x48/0xC1, in `network`) holding at
   least 100 of it with the best 32 - parts-holding-it + distance score.
   EAX is the yard (0 none); the road tile goes to 0x00D3B4E4/0x00D3B4E0. */
int32_t pharaoh_export_yard_search(const PharaohExportYardContext *c,
    const PharaohExportYardOperations *o, int32_t x, int32_t y, int32_t trader,
    int32_t region, uint32_t network);

#endif
