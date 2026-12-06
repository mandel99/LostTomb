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

typedef struct PharaohYardDispatchOperations {
    void *user_data;
    int32_t (*storage_amount)(void *, int32_t building, int32_t resource);      /* 0x0045D510 */
    uint32_t (*resource_blocked)(void *, int32_t building);                     /* 0x00459240 */
} PharaohYardDispatchOperations;

typedef struct PharaohYardDispatchContext {
    const uint8_t *buildings;            /* 0x007999D8, stride 0x108 */
    const int32_t *highest_building;     /* 0x0078D790 */
    const uint8_t *storage_policies;     /* 0x007900C2, 0xC4 per slot BYTE +0xC1 */
    const int32_t *model_workers;        /* 0x00705EB8 DWORD, stride 0x28 */
    const uint8_t *players;              /* 0x00EA1870, stride 0x49D8 */
    const uint32_t *current_player;      /* 0x00EAAC28 */
    const uint8_t *road_networks;        /* 0x00A76AEC, per tile */
    const int32_t *map_grid_start;       /* 0x00BCA2D8 */
    const int32_t *workshop_count;       /* 0x007058B8 */
    const int32_t *monument_sites;       /* 0x00BCB9B4 */
    int32_t *gather_resource;            /* 0x0078D58C */
} PharaohYardDispatchContext;

/* Complete typed C translation of Pharaoh.exe 0x0045BF00: what a storage
   yard staffed at least 50 % does next. With `gather`, the first resource
   it is set to get (policy 2) below its limit goes to 0x0078D58C (EAX 0).
   Otherwise EAX is a held resource to deliver: stone/limestone (0x1C, 10)
   to the monument site, raw material to a workshop on the same road
   network with demand (+0x3D04) and room, or one set to empty (policy 3);
   -1 when nothing applies. */
int32_t pharaoh_storage_yard_dispatch(const PharaohYardDispatchContext *c,
    const PharaohYardDispatchOperations *o, int32_t yard, int32_t gather);

#endif
