#ifndef PHARAOH_COMMERCE_EMPIRE_QUERIES_H
#define PHARAOH_COMMERCE_EMPIRE_QUERIES_H

#include <stdbool.h>
#include <stdint.h>

enum {
    PHARAOH_EMPIRE_OBJECT_SIZE = 98,
    PHARAOH_EMPIRE_ROUTE_SIZE = 324,
    PHARAOH_EMPIRE_CITY_RESOURCE_SLOTS = 8,
    PHARAOH_EMPIRE_CITY_SOLD_RESOURCE_SLOTS = 14,
    PHARAOH_EMPIRE_OBJECT_COUNT = 200,
    PHARAOH_EMPIRE_CITY_COUNT = 61,
    PHARAOH_EMPIRE_RESOURCE_COUNT = 36,
    PHARAOH_EMPIRE_ROUTE_COUNT = 50,
    PHARAOH_EMPIRE_ROUTE_POINT_COUNT = 50
};

/* PharaohEmpireObjectRecord.kind. The image refresh gives a city (1) its
   city image and an ornament (0) its own image offset; the map draw writes
   a label (2) as its name text and, in the editor only, an invasion
   point (3) as its path number, and skips kinds from 4 up. */
typedef enum PharaohEmpireObjectKind {
    EmpireObjectOrnament = 0,
    EmpireObjectCity = 1,
    EmpireObjectLabel = 2,
    EmpireObjectInvasionPoint = 3
} PharaohEmpireObjectKind;

/* The empire city type (PharaohEmpireObjectRecord.city_type, copied to the
   city record's kind). The empire editor names them in order "Our city",
   "Pharaoh Trade City", "Pharaoh City", "Egyptian Trade City",
   "Egyptian City", "Foreign Trade City" and "Foreign City"; the trade
   code accepts 1, 3 and 5, the editor keeps one city of type 0 (others
   become 4) and one of 1 or 2 (others become 3 or 4), and the food count
   skips types above 6. */
typedef enum PharaohEmpireCityType {
    EmpireCityOurs = 0,
    EmpireCityPharaohTrade = 1,
    EmpireCityPharaoh = 2,
    EmpireCityEgyptianTrade = 3,
    EmpireCityEgyptian = 4,
    EmpireCityForeignTrade = 5,
    EmpireCityForeign = 6
} PharaohEmpireCityType;

/* PharaohEmpireRouteRecord.kind: the map moves a ship sprite along a sea
   route (2) and a land sprite along any other. */
typedef enum PharaohEmpireRouteKind {
    EmpireRouteLand = 1,
    EmpireRouteSea = 2
} PharaohEmpireRouteKind;

typedef struct PharaohEmpireObjectRecord {
    uint8_t kind;
    uint8_t in_use;
    uint8_t reserved_02[2];
    int16_t x;
    int16_t y;
    uint16_t image_width;
    uint16_t image_height;
    uint16_t image_id;
    uint16_t image_offset;
    uint8_t reserved_10[3];
    /* Text 86 Left/Top/Right/Bottom: the editor button 0x004083F0 cycles it
       0..3 (0x00408411-0x0040842A); 0052EC50 shows it (0x0052F295). */
    uint8_t text_align;
    int16_t secondary_x; /* moved instead of x/y while the editor edits the second position */
    int16_t secondary_y;
    uint8_t city_type;
    uint8_t name_id;
    uint8_t route_id;
    uint8_t is_open;
    int16_t cost_to_open;
    uint8_t sold_resources[PHARAOH_EMPIRE_CITY_SOLD_RESOURCE_SLOTS];
    uint8_t reserved_2c[7];
    uint8_t city_type_countdown;
    uint8_t bought_resources[PHARAOH_EMPIRE_CITY_RESOURCE_SLOTS];
    uint8_t invasion_path_id;
    uint8_t invasion_years;
    uint8_t trade_amounts[36];
} PharaohEmpireObjectRecord;

typedef struct PharaohEmpireCityRecord {
    uint8_t in_use;
    uint8_t reserved_01;
    uint8_t kind;
    uint8_t name_id;
    uint8_t route_id;
    uint8_t is_open;
    uint8_t buys[PHARAOH_EMPIRE_RESOURCE_COUNT];
    uint8_t sells[PHARAOH_EMPIRE_RESOURCE_COUNT];
    int16_t cost_to_open;
    int16_t unread_default;
    int16_t trader_entry_delay;
    int16_t trader_blocked;
    int16_t map_object;
    uint8_t is_sea_trade;
    uint8_t reserved_59;
    int16_t trader_walkers[8];
} PharaohEmpireCityRecord;

typedef struct PharaohEmpireTradeAmounts {
    int32_t resource[PHARAOH_EMPIRE_RESOURCE_COUNT];
} PharaohEmpireTradeAmounts;

typedef struct PharaohEmpireRouteRecord {
    uint8_t step;
    uint8_t reserved_01[3];
    uint32_t path;
    uint8_t points[PHARAOH_EMPIRE_ROUTE_POINT_COUNT * 6];
    int32_t path_length;
    int32_t path_capacity;
    int16_t first_object;
    int16_t last_object;
    uint8_t kind;
    uint8_t point_count;
    uint8_t in_use;
    uint8_t reserved_143;
} PharaohEmpireRouteRecord;

typedef struct PharaohEmpireScrollBounds {
    int32_t x;
    int32_t y;
    int32_t content_width;
    int32_t content_height;
    int32_t horizontal_inset;
    int32_t top_inset;
    int32_t bottom_inset;
    int32_t window_width;
    int32_t window_height;
} PharaohEmpireScrollBounds;

typedef struct PharaohEmpireCityImageCatalog {
    int32_t default_city_group;      /* 0x00F56444 */
    int32_t rank_ten_city_group;     /* 0x00F56954 */
    int32_t type_two_city_group;     /* 0x00F5693C */
    int32_t type_four_city_group;    /* 0x00F56964 */
    const int32_t (*name_offsets)[2]; /* 0x005D2A38 */
} PharaohEmpireCityImageCatalog;

bool pharaoh_empire_city_has_trade_limit(
    const PharaohEmpireCityRecord *cities,
    const PharaohEmpireTradeAmounts *route_limits,
    int32_t city_id, int32_t resource_kind,
    int16_t ra_bonus, int16_t ra_penalty, int16_t ra_minor_penalty);
uint32_t pharaoh_empire_can_import_resource(
    const PharaohEmpireCityRecord cities[PHARAOH_EMPIRE_CITY_COUNT],
    const PharaohEmpireTradeAmounts *route_limits, int32_t resource_kind,
    int16_t ra_bonus, int16_t ra_penalty, int16_t ra_minor_penalty);
uint32_t pharaoh_empire_can_import_resource_potentially(
    const PharaohEmpireCityRecord cities[PHARAOH_EMPIRE_CITY_COUNT],
    const PharaohEmpireTradeAmounts *route_limits, int32_t resource_kind,
    int16_t ra_bonus, int16_t ra_penalty, int16_t ra_minor_penalty);
uint32_t pharaoh_empire_can_export_resource_potentially(
    const PharaohEmpireCityRecord cities[PHARAOH_EMPIRE_CITY_COUNT],
    const PharaohEmpireTradeAmounts *route_limits, int32_t resource_kind,
    int16_t ra_bonus, int16_t ra_penalty, int16_t ra_minor_penalty);
uint32_t pharaoh_empire_can_export_resource(
    const PharaohEmpireCityRecord cities[PHARAOH_EMPIRE_CITY_COUNT],
    const PharaohEmpireTradeAmounts *route_limits, int32_t resource_kind,
    int16_t ra_bonus, int16_t ra_penalty, int16_t ra_minor_penalty);

/* Complete typed translations of native 0x00443040, 0x00444950 and
   0x00444A00. Native callers guarantee valid record and resource indices. */
uint32_t pharaoh_empire_object_city_buys_resource(
    const PharaohEmpireObjectRecord *objects, int32_t object_index,
    uint32_t resource_kind);
uint32_t pharaoh_empire_object_city_sells_resource(
    const PharaohEmpireObjectRecord *objects, int32_t object_index,
    uint32_t resource_kind);
uint32_t pharaoh_empire_trade_city_sells_resource(
    const PharaohEmpireObjectRecord *objects, uint32_t resource_kind);
uint32_t pharaoh_empire_any_city_sells_resource(
    const PharaohEmpireObjectRecord *objects, uint32_t resource_kind);
int32_t pharaoh_empire_object_city_image(
    const PharaohEmpireObjectRecord *objects, int32_t object_index,
    int32_t scenario_rank,
    const PharaohEmpireCityImageCatalog *catalog);
uint32_t pharaoh_empire_our_city_sells_resource(
    const PharaohEmpireObjectRecord *objects, uint32_t resource_kind);
uint32_t pharaoh_empire_any_city_buys_resource(
    const PharaohEmpireObjectRecord *objects, uint32_t resource_kind);
void pharaoh_empire_city_reset_yearly_trade_amounts(
    const PharaohEmpireCityRecord *cities,
    PharaohEmpireTradeAmounts *trade_amounts);
/* 0x00444920: the empire city (0x0077DE00, 61 records of 0x6A bytes) whose
   map object (+0x56) is `object`; 0 when none is in use with it. */
int32_t WorldMapGetCityForObject(const PharaohEmpireCityRecord *cities, int32_t object);
bool pharaoh_empire_city_is_trade_route_open(
    const PharaohEmpireCityRecord *cities, uint32_t route_id);
int32_t pharaoh_empire_city_for_trade_route(
    const PharaohEmpireCityRecord *cities, uint32_t route_id);
void pharaoh_empire_editor_objects_start(
    PharaohEmpireObjectRecord objects[PHARAOH_EMPIRE_OBJECT_COUNT],
    int16_t *selected_scenario_flag);
void pharaoh_empire_editor_update_city_kinds(
    PharaohEmpireObjectRecord objects[PHARAOH_EMPIRE_OBJECT_COUNT]);
int32_t pharaoh_empire_count_food_kinds(
    const PharaohEmpireObjectRecord *objects);
bool pharaoh_empire_editor_food_kinds_valid(
    const PharaohEmpireObjectRecord *objects);
int32_t pharaoh_empire_route_find_for_city(
    const PharaohEmpireObjectRecord *objects,
    const PharaohEmpireCityRecord *cities,
    PharaohEmpireRouteRecord *routes, int32_t city_id,
    uint8_t *ours_first);
uint32_t pharaoh_empire_route_is_sea(
    const PharaohEmpireRouteRecord *routes, int32_t route_kind);
int32_t pharaoh_empire_route_travel_months(
    const PharaohEmpireRouteRecord *route);
uint8_t pharaoh_empire_object_trade_amount(
    const PharaohEmpireObjectRecord *objects, int32_t object_index,
    int32_t resource_kind);
void pharaoh_empire_check_scroll_boundaries(
    PharaohEmpireScrollBounds *bounds);

/* Actual442800 scalar view. Each pointer borrows its Native DWORD cell;
 * x/y stores publish immediately, rather than through a copied bounds owner.
 * Fields have their actual distinct Native storage and remain game-thread
 * stable between the original loads. Native arithmetic wraps32 bits before
 * each signed comparison. */
typedef struct PharaohEmpireScrollBorrowedBounds {
    int32_t *x,*y;                     /* 0x00775910 0x0077590C */
    const int32_t *content_width,*content_height; /* 0x005D2A10 0x005D2A14 */
    const int32_t *horizontal_inset;    /* 0x005D2A18 */
    const int32_t *top_inset,*bottom_inset; /* 0x005D2A1C 0x005D2A20 */
    const int32_t *window_width,*window_height; /* 0x00E38D9C 0x00E38D98 */
} PharaohEmpireScrollBorrowedBounds;

void pharaoh_empire_check_scroll_boundaries_borrowed(
    const PharaohEmpireScrollBorrowedBounds *);
/* Pharaoh.exe 0x00442730: moves the native map origin 20 pixels. */
void pharaoh_empire_scroll_map(
    const PharaohEmpireScrollBorrowedBounds *bounds, int32_t direction);

#endif
