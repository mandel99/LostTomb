/* Resource availability for construction requirements. */
#include "pharaoh/commerce/resource_availability.h"
#include "pharaoh/commerce/resource_ids.h"

static int32_t raw_material(int32_t resource)
{
    switch (resource) {
    case ResourceMeat: return 0x09;
    case ResourceStraw: return 0x01;
    case ResourceWeapons: return 0x1d;
    case ResourcePottery: return 0x0b;
    case ResourceBeer: return 0x0e;
    case ResourceLinen: return 0x10;
    case ResourceLuxuryGoods: return 0x12;
    case ResourcePapyrus: return 0x16;
    case ResourceChariots: return 0x14;
    case ResourcePaint: return 0x20;
    default: return resource;
    }
}

static uint8_t produced_with(const PharaohResourceAvailableContext *c, int32_t raw,
    const int16_t *allowed)
{
    if (c->sells(c->user_data, raw) != 0 && *allowed != 0) {
        return 1;
    }
    if (c->can_get(c->user_data, raw) == 0) {
        return 0;
    }
    return *allowed != 0;
}

uint8_t pharaoh_resource_available(const PharaohResourceAvailableContext *c, int32_t resource)
{
    int32_t raw;

    if (resource == ResourceBricks) {
        if (c->sells(c->user_data, 0x0c) != 0) {
            return 1;
        }
        return pharaoh_resource_available(c, 0x09) != 0 && pharaoh_resource_available(c, 0x0b) != 0;
    }
    raw = raw_material(resource);
    if (c->sells(c->user_data, resource) != 0) {
        return 1;
    }
    if (resource == ResourceWeapons) {
        return produced_with(c, raw, c->allow_resource_0a);
    }
    if (resource == ResourceChariots) {
        return produced_with(c, raw, c->allow_resource_1c);
    }
    if (resource != ResourceLamps) {
        if (resource != ResourceStraw && c->sells(c->user_data, raw) != 0) {
            return 1;
        }
        return c->can_get(c->user_data, raw) != 0;
    }
    if (c->sells(c->user_data, 0x22) != 0) {
        return 1;
    }
    return pharaoh_resource_available(c, 0x1f) != 0 && pharaoh_resource_available(c, 0x0d) != 0;
}
