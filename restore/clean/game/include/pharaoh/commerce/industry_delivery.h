#ifndef PHARAOH_COMMERCE_INDUSTRY_DELIVERY_H
#define PHARAOH_COMMERCE_INDUSTRY_DELIVERY_H

#include <stdint.h>

typedef struct PharaohIndustryDeliveryOperations {
    void *user_data;
    uint32_t (*resource_blocked)(void *, int32_t building);                     /* 0x00459240 */
    int32_t (*nearest)(void *, uint32_t walker, const int32_t *tiles, int32_t count); /* 0x004B28F0 */
    int32_t (*road_access)(void *, int32_t x, int32_t y, int32_t size);         /* 0x00480180 */
} PharaohIndustryDeliveryOperations;

typedef struct PharaohIndustryDeliveryContext {
    uint8_t *buildings;                  /* 0x007999D8, stride 0x108 */
    const int32_t *highest_building;     /* 0x0078D790 */
    const uint8_t *players;              /* 0x00EA1870, stride 0x49D8 */
    const uint32_t *current_player;      /* 0x00EAAC28 */
    const int32_t *map_grid_start;       /* 0x00BCA2D8 */
    int32_t *candidate_count;            /* 0x0096E6B0 */
    int32_t *candidate_tiles;            /* 0x0096E6B4 */
    int32_t *candidate_buildings;        /* 0x00972534 */
    int32_t *road_x, *road_y;            /* 0x00D3B4E4/0x00D3B4E0 */
    const int32_t *workshop_count;       /* 0x007058B8 */
    const int32_t *monument_sites;       /* 0x00BCB9B4 */
} PharaohIndustryDeliveryContext;

/* Complete typed C translations of Pharaoh.exe entries. Raw goods map to
   the material type the workshop or monument stores (WORD +0x12 / +0xCE). */
int32_t pharaoh_industry_material_type(int32_t resource);
int32_t pharaoh_industry_material_resource(int32_t type);
int32_t pharaoh_industry_capacity(int32_t building_type);
int pharaoh_industry_accepts_goods(int32_t building_type);
/* 0x0045EAB0: the least stocked, least booked accepting building in
   `network`, nearest to the walker among ties; the delivery is booked. */
int32_t pharaoh_industry_delivery_destination(const PharaohIndustryDeliveryContext *c,
    const PharaohIndustryDeliveryOperations *o, uint32_t walker, int32_t resource,
    uint32_t network);
/* 0x0045F7B0: the player's current monument site (+0x44AC) for resources
   10 and 28 when it has room and road access in `network`. */
int32_t pharaoh_industry_monument_destination(const PharaohIndustryDeliveryContext *c,
    const PharaohIndustryDeliveryOperations *o, uint32_t unused_walker, uint32_t unused,
    int32_t resource, uint32_t network);

#endif
