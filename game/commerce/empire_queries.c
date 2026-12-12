#include "pharaoh/commerce/empire_queries.h"

#include "pharaoh/core/static_objects.h"

#include <stddef.h>
#include <string.h>

_Static_assert(sizeof(PharaohEmpireObjectRecord) ==
    PHARAOH_EMPIRE_OBJECT_SIZE, "empire object record size");
_Static_assert(offsetof(PharaohEmpireObjectRecord, city_type) == 24,
    "empire object city type offset");
_Static_assert(offsetof(PharaohEmpireObjectRecord, sold_resources) == 30,
    "empire object sold resource list offset");
_Static_assert(offsetof(PharaohEmpireObjectRecord, bought_resources) == 52,
    "empire object resource list offset");
_Static_assert(offsetof(PharaohEmpireObjectRecord, trade_amounts) == 62,
    "empire object trade amount offset");
_Static_assert(sizeof(PharaohEmpireRouteRecord) == PHARAOH_EMPIRE_ROUTE_SIZE,
    "empire route record size");
_Static_assert(sizeof(PharaohEmpireCityRecord) == 0x6a &&
    offsetof(PharaohEmpireCityRecord, route_id) == 4 &&
    offsetof(PharaohEmpireCityRecord, is_open) == 5 &&
    offsetof(PharaohEmpireCityRecord, map_object) == 0x56,
    "empire city record layout");
_Static_assert(sizeof(PharaohEmpireTradeAmounts) == 0x90,
    "empire trade amount row size");
_Static_assert(offsetof(PharaohEmpireRouteRecord, first_object) == 0x13c &&
    offsetof(PharaohEmpireRouteRecord, kind) == 0x140 &&
    offsetof(PharaohEmpireRouteRecord, in_use) == 0x142,
    "empire route record field layout");

bool pharaoh_empire_city_has_trade_limit(
    const PharaohEmpireCityRecord *cities,
    const PharaohEmpireTradeAmounts *route_limits,
    int32_t city_id, int32_t resource_kind,
    int16_t ra_bonus, int16_t ra_penalty, int16_t ra_minor_penalty)
{
    const uint8_t route_id = cities[city_id].route_id;
    const int32_t quota = route_limits[route_id].resource[resource_kind];
    return pharaoh_gods_ra_adjust_value(quota,
        ra_bonus, ra_penalty, ra_minor_penalty) > 0;
}

static uint32_t empire_can_trade_resource(
    const PharaohEmpireCityRecord cities[PHARAOH_EMPIRE_CITY_COUNT],
    const PharaohEmpireTradeAmounts *route_limits, int32_t resource_kind,
    int16_t ra_bonus, int16_t ra_penalty, int16_t ra_minor_penalty,
    bool importing, bool require_open)
{
    int32_t city_id;
    for (city_id = 0; city_id < PHARAOH_EMPIRE_CITY_COUNT; ++city_id) {
        const PharaohEmpireCityRecord *city = &cities[city_id];
        if (city->in_use != 0u &&
            (city->kind == EmpireCityPharaohTrade || city->kind == EmpireCityEgyptianTrade || city->kind == EmpireCityForeignTrade) &&
            (!require_open || city->is_open != 0u) &&
            (importing ? city->sells[resource_kind] :
                city->buys[resource_kind]) == 1u &&
            pharaoh_empire_city_has_trade_limit(cities, route_limits,
                city_id, resource_kind, ra_bonus, ra_penalty,
                ra_minor_penalty)) return 1;
    }
    return 0;
}

/* Complete one-callee C translation of Pharaoh.exe 0x00443950. */
uint32_t pharaoh_empire_can_import_resource(
    const PharaohEmpireCityRecord cities[PHARAOH_EMPIRE_CITY_COUNT],
    const PharaohEmpireTradeAmounts *route_limits, int32_t resource_kind,
    int16_t ra_bonus, int16_t ra_penalty, int16_t ra_minor_penalty)
{
    return empire_can_trade_resource(cities, route_limits, resource_kind,
        ra_bonus, ra_penalty, ra_minor_penalty, true, true);
}

/* Complete one-callee C translation of Pharaoh.exe 0x004439C0. */
uint32_t pharaoh_empire_can_import_resource_potentially(
    const PharaohEmpireCityRecord cities[PHARAOH_EMPIRE_CITY_COUNT],
    const PharaohEmpireTradeAmounts *route_limits, int32_t resource_kind,
    int16_t ra_bonus, int16_t ra_penalty, int16_t ra_minor_penalty)
{
    return empire_can_trade_resource(cities, route_limits, resource_kind,
        ra_bonus, ra_penalty, ra_minor_penalty, true, false);
}

/* Complete one-callee C translation of Pharaoh.exe 0x00443A20. */
uint32_t pharaoh_empire_can_export_resource_potentially(
    const PharaohEmpireCityRecord cities[PHARAOH_EMPIRE_CITY_COUNT],
    const PharaohEmpireTradeAmounts *route_limits, int32_t resource_kind,
    int16_t ra_bonus, int16_t ra_penalty, int16_t ra_minor_penalty)
{
    return empire_can_trade_resource(cities, route_limits, resource_kind,
        ra_bonus, ra_penalty, ra_minor_penalty, false, false);
}

/* Complete one-callee C translation of Pharaoh.exe 0x00443B20. */
uint32_t pharaoh_empire_can_export_resource(
    const PharaohEmpireCityRecord cities[PHARAOH_EMPIRE_CITY_COUNT],
    const PharaohEmpireTradeAmounts *route_limits, int32_t resource_kind,
    int16_t ra_bonus, int16_t ra_penalty, int16_t ra_minor_penalty)
{
    return empire_can_trade_resource(cities, route_limits, resource_kind,
        ra_bonus, ra_penalty, ra_minor_penalty, false, true);
}

uint32_t pharaoh_empire_object_city_buys_resource(
    const PharaohEmpireObjectRecord *objects, int32_t object_index,
    uint32_t resource_kind)
{
    const PharaohEmpireObjectRecord *const object = &objects[object_index];
    for (int32_t i = 0; i < PHARAOH_EMPIRE_CITY_RESOURCE_SLOTS; ++i) {
        if (object->bought_resources[i] == resource_kind) return 1;
    }
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x00443000. */
uint32_t pharaoh_empire_object_city_sells_resource(
    const PharaohEmpireObjectRecord *objects, int32_t object_index,
    uint32_t resource_kind)
{
    const PharaohEmpireObjectRecord *const object = &objects[object_index];
    for (int32_t i = 0; i < PHARAOH_EMPIRE_CITY_SOLD_RESOURCE_SLOTS; ++i) {
        if (object->sold_resources[i] == resource_kind) return 1;
    }
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x004437B0. */
uint32_t pharaoh_empire_trade_city_sells_resource(
    const PharaohEmpireObjectRecord *objects, uint32_t resource_kind)
{
    for (int32_t i = 0; i < PHARAOH_EMPIRE_OBJECT_COUNT; ++i) {
        const PharaohEmpireObjectRecord *const object = &objects[i];
        if (object->in_use != 0 && object->kind == EmpireObjectCity &&
            (object->city_type == EmpireCityPharaohTrade || object->city_type == EmpireCityEgyptianTrade ||
             object->city_type == EmpireCityForeignTrade) &&
            pharaoh_empire_object_city_sells_resource(
                objects, i, resource_kind) != 0) {
            return 1;
        }
    }
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x00443A80. */
uint32_t pharaoh_empire_any_city_sells_resource(
    const PharaohEmpireObjectRecord *objects, uint32_t resource_kind)
{
    for (int32_t i = 0; i < PHARAOH_EMPIRE_OBJECT_COUNT; ++i) {
        const PharaohEmpireObjectRecord *const object = &objects[i];
        if (object->in_use != 0 && object->kind == EmpireObjectCity &&
            pharaoh_empire_object_city_sells_resource(
                objects, i, resource_kind) != 0) {
            return 1;
        }
    }
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x004425C0. */
int32_t pharaoh_empire_object_city_image(
    const PharaohEmpireObjectRecord *objects, int32_t object_index,
    int32_t scenario_rank,
    const PharaohEmpireCityImageCatalog *catalog)
{
    const PharaohEmpireObjectRecord *const object = &objects[object_index];
    switch (object->city_type) {
    case 0:
        return scenario_rank == 10 ? catalog->rank_ten_city_group :
            catalog->default_city_group;
    case 1:
        return catalog->rank_ten_city_group;
    case 2:
        return catalog->type_two_city_group;
    case 3:
        return catalog->default_city_group + 6;
    case 4:
        return catalog->type_four_city_group + 7;
    case 5:
        return catalog->default_city_group +
            catalog->name_offsets[object->name_id][0];
    case 6:
        return catalog->type_four_city_group +
            catalog->name_offsets[object->name_id][0];
    default:
        return 0;
    }
}

/* Complete C translation of Pharaoh.exe 0x00443900. */
uint32_t pharaoh_empire_our_city_sells_resource(
    const PharaohEmpireObjectRecord *objects, uint32_t resource_kind)
{
    for (int32_t i = 0; i < PHARAOH_EMPIRE_OBJECT_COUNT; ++i) {
        const PharaohEmpireObjectRecord *const object = &objects[i];
        if (object->in_use != 0 && object->kind == EmpireObjectCity &&
            object->city_type == EmpireCityOurs &&
            pharaoh_empire_object_city_sells_resource(
                objects, i, resource_kind) != 0) {
            return 1;
        }
    }
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x00443AD0. */
uint32_t pharaoh_empire_any_city_buys_resource(
    const PharaohEmpireObjectRecord *objects, uint32_t resource_kind)
{
    for (int32_t i = 0; i < PHARAOH_EMPIRE_OBJECT_COUNT; ++i) {
        const PharaohEmpireObjectRecord *const object = &objects[i];
        if (object->in_use != 0 && object->kind == EmpireObjectCity &&
            pharaoh_empire_object_city_buys_resource(
                objects, i, resource_kind) != 0) {
            return 1;
        }
    }
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x004448E0. */
void pharaoh_empire_city_reset_yearly_trade_amounts(
    const PharaohEmpireCityRecord *cities,
    PharaohEmpireTradeAmounts *trade_amounts)
{
    for (int32_t i = 0; i < PHARAOH_EMPIRE_CITY_COUNT; ++i) {
        if (cities[i].in_use != 0 && cities[i].is_open != 0) {
            memset(&trade_amounts[cities[i].route_id].resource[1], 0,
                (PHARAOH_EMPIRE_RESOURCE_COUNT - 1u) * sizeof(int32_t));
        }
    }
}

/* Complete C translation of Pharaoh.exe 0x00444980. */
/* Complete C translation of Pharaoh.exe 0x00444920. */
int32_t WorldMapGetCityForObject(const PharaohEmpireCityRecord *cities, int32_t object)
{
    for (int32_t city = 0; city < PHARAOH_EMPIRE_CITY_COUNT; ++city)
        if (cities[city].in_use != 0 && cities[city].map_object == object) return city;
    return 0;
}

bool pharaoh_empire_city_is_trade_route_open(
    const PharaohEmpireCityRecord *cities, uint32_t route_id)
{
    for (int32_t i = 0; i < PHARAOH_EMPIRE_CITY_COUNT; ++i) {
        if (cities[i].in_use != 0 && cities[i].route_id == route_id) {
            return cities[i].is_open != 0;
        }
    }
    return false;
}

/* Complete C translation of Pharaoh.exe 0x004449D0. */
int32_t pharaoh_empire_city_for_trade_route(
    const PharaohEmpireCityRecord *cities, uint32_t route_id)
{
    for (int32_t i = 0; i < PHARAOH_EMPIRE_CITY_COUNT; ++i) {
        if (cities[i].in_use != 0 && cities[i].route_id == route_id) {
            return i;
        }
    }
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x00442EF0. */
void pharaoh_empire_editor_objects_start(
    PharaohEmpireObjectRecord objects[PHARAOH_EMPIRE_OBJECT_COUNT],
    int16_t *selected_scenario_flag)
{
    int32_t city_count = 0;
    for (int32_t i = 0; i < PHARAOH_EMPIRE_OBJECT_COUNT; ++i) {
        PharaohEmpireObjectRecord *const object = &objects[i];
        if (object->in_use == 0) continue;
        if (object->city_type_countdown != 0) --object->city_type_countdown;
        if (object->kind == EmpireObjectCity && object->city_type == EmpireCityOurs) ++city_count;
    }
    *selected_scenario_flag = city_count < 0 ? 0 : 1;
    if (city_count != 1) {
        for (int32_t i = 0; i < PHARAOH_EMPIRE_OBJECT_COUNT; ++i) {
            PharaohEmpireObjectRecord *const object = &objects[i];
            if (object->in_use != 0 && object->kind == EmpireObjectCity &&
                object->city_type == EmpireCityOurs && object->city_type_countdown == 0) {
                object->city_type = EmpireCityEgyptian;
            }
        }
    }
}

/* Complete C translation of Pharaoh.exe 0x00442F80. */
void pharaoh_empire_editor_update_city_kinds(
    PharaohEmpireObjectRecord objects[PHARAOH_EMPIRE_OBJECT_COUNT])
{
    int32_t city_count = 0;
    for (int32_t i = 0; i < PHARAOH_EMPIRE_OBJECT_COUNT; ++i) {
        PharaohEmpireObjectRecord *const object = &objects[i];
        if (object->in_use == 0) continue;
        if (object->city_type_countdown != 0) --object->city_type_countdown;
        if (object->kind == EmpireObjectCity &&
            (object->city_type == EmpireCityPharaohTrade || object->city_type == EmpireCityPharaoh)) {
            ++city_count;
        }
    }
    if (city_count != 1) {
        for (int32_t i = 0; i < PHARAOH_EMPIRE_OBJECT_COUNT; ++i) {
            PharaohEmpireObjectRecord *const object = &objects[i];
            if (object->in_use != 0 && object->kind == EmpireObjectCity &&
                (object->city_type == EmpireCityPharaohTrade || object->city_type == EmpireCityPharaoh) &&
                object->city_type_countdown == 0) {
                object->city_type = object->city_type == EmpireCityPharaohTrade ? EmpireCityEgyptianTrade : EmpireCityEgyptian;
            }
        }
    }
}

/* Complete C translation of Pharaoh.exe 0x00443710. */
int32_t pharaoh_empire_count_food_kinds(
    const PharaohEmpireObjectRecord *objects)
{
    int32_t counts[PHARAOH_EMPIRE_RESOURCE_COUNT] = { 0 };
    for (int32_t i = 0; i < PHARAOH_EMPIRE_OBJECT_COUNT; ++i) {
        const PharaohEmpireObjectRecord *const object = &objects[i];
        int32_t slots;
        if (object->in_use == 0 || object->kind != EmpireObjectCity) continue;
        if (object->city_type == EmpireCityOurs) {
            slots = 8;
        } else if (object->city_type > EmpireCityForeign || object->route_id == 0) {
            continue;
        } else {
            slots = PHARAOH_EMPIRE_CITY_SOLD_RESOURCE_SLOTS;
        }
        for (int32_t slot = 0; slot < slots; ++slot) {
            const uint8_t resource = object->sold_resources[slot];
            if (resource > 0 && resource < 9) ++counts[resource];
        }
    }
    int32_t kinds = 0;
    for (int32_t resource = 0;
         resource < PHARAOH_EMPIRE_RESOURCE_COUNT; ++resource) {
        if (counts[resource] != 0) ++kinds;
    }
    return kinds;
}

/* Complete C translation of Pharaoh.exe 0x00409820. */
bool pharaoh_empire_editor_food_kinds_valid(
    const PharaohEmpireObjectRecord *objects)
{
    return pharaoh_empire_count_food_kinds(objects) < 5;
}

/* Complete C translation of Pharaoh.exe 0x00447430. */
int32_t pharaoh_empire_route_find_for_city(
    const PharaohEmpireObjectRecord *objects,
    const PharaohEmpireCityRecord *cities,
    PharaohEmpireRouteRecord *routes, int32_t city_id,
    uint8_t *ours_first)
{
    int32_t ours = 0;
    while (ours < PHARAOH_EMPIRE_OBJECT_COUNT &&
           (objects[ours].in_use == 0 || objects[ours].kind != EmpireObjectCity ||
            objects[ours].city_type != EmpireCityOurs)) {
        ++ours;
    }
    if (ours >= PHARAOH_EMPIRE_OBJECT_COUNT) return -1;

    const int32_t theirs = cities[city_id].map_object;
    for (int32_t i = 0; i < PHARAOH_EMPIRE_ROUTE_COUNT; ++i) {
        PharaohEmpireRouteRecord *const route = &routes[i];
        if (route->point_count < 2) route->in_use = 0;
        if (route->in_use != 0 &&
            (route->first_object == theirs || route->last_object == theirs) &&
            (route->first_object == ours || route->last_object == ours)) {
            *ours_first = route->first_object == ours;
            return i;
        }
    }
    return -1;
}

uint32_t pharaoh_empire_route_is_sea(
    const PharaohEmpireRouteRecord *routes, int32_t route_kind)
{
    if (route_kind >= 0 && route_kind < 50)
        return routes[route_kind].kind == EmpireRouteSea;
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x004477D0. */
int32_t pharaoh_empire_route_travel_months(
    const PharaohEmpireRouteRecord *route)
{
    const int32_t distance = (int32_t)((uint32_t)route->path_length *
        (uint32_t)route->step);
    const int32_t months = distance / 400;
    return months < 1 ? 1 : months;
}

uint8_t pharaoh_empire_object_trade_amount(
    const PharaohEmpireObjectRecord *objects, int32_t object_index,
    int32_t resource_kind)
{
    const PharaohEmpireObjectRecord *const object = &objects[object_index];
    const uint8_t amount = object->trade_amounts[resource_kind];
    if (object->kind == EmpireObjectCity && object->city_type != EmpireCityOurs && amount < 41)
        return amount;
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x00442800. Unsigned arithmetic
 * preserves the native DWORD wrap before each signed comparison. */
void pharaoh_empire_check_scroll_boundaries_borrowed(
    const PharaohEmpireScrollBorrowedBounds *b)
{
    int32_t x=*b->x;
    if(x<0){x=0;*b->x=0;}
    uint32_t extent=(uint32_t)*b->horizontal_inset*2u;
    extent-=(uint32_t)*b->window_width;
    int32_t bound=(int32_t)((uint32_t)*b->content_width+extent);
    if(bound<=x)*b->x=(int32_t)((uint32_t)bound-1u);
    int32_t y=*b->y;
    if(y<0){y=0;*b->y=0;}
    extent=(uint32_t)*b->bottom_inset;
    extent-=(uint32_t)*b->window_height;
    extent+=(uint32_t)*b->top_inset;
    bound=(int32_t)((uint32_t)*b->content_height+extent);
    if(bound<=y)*b->y=(int32_t)((uint32_t)bound-1u);
}

/* Existing normalized API delegates to the same complete442800 algorithm. */
void pharaoh_empire_check_scroll_boundaries(PharaohEmpireScrollBounds *b)
{
    const PharaohEmpireScrollBorrowedBounds borrowed={
        &b->x,&b->y,&b->content_width,&b->content_height,&b->horizontal_inset,
        &b->top_inset,&b->bottom_inset,&b->window_width,&b->window_height
    };
    pharaoh_empire_check_scroll_boundaries_borrowed(&borrowed);
}

/* Complete C translation of Pharaoh.exe 0x00442730. */
void pharaoh_empire_scroll_map(
    const PharaohEmpireScrollBorrowedBounds *bounds, int32_t direction)
{
    if (direction == 8) return;
    switch (direction) {
    case 0: *bounds->y -= 20; break;
    case 1: *bounds->y -= 20; *bounds->x += 20; break;
    case 2: *bounds->x += 20; break;
    case 3: *bounds->y += 20; *bounds->x += 20; break;
    case 4: *bounds->y += 20; break;
    case 5: *bounds->y += 20; *bounds->x -= 20; break;
    case 6: *bounds->x -= 20; break;
    case 7: *bounds->y -= 20; *bounds->x -= 20; break;
    default: break;
    }
    pharaoh_empire_check_scroll_boundaries_borrowed(bounds);
}
