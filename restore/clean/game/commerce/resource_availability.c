/* Resource availability for construction requirements. */
#include "pharaoh/commerce/resource_availability.h"

static int32_t raw_material(int32_t resource)
{
    switch (resource) {
    case 0x02: return 0x09;
    case 0x09: return 0x01;
    case 0x0a: return 0x1d;
    case 0x0d: return 0x0b;
    case 0x0f: return 0x0e;
    case 0x11: return 0x10;
    case 0x13: return 0x12;
    case 0x17: return 0x16;
    case 0x1c: return 0x14;
    case 0x21: return 0x20;
    default: return resource;
    }
}

static uint8_t produced_with(const PharaohResourceAvailabilityContext *c, int32_t raw,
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

uint8_t pharaoh_resource_available(const PharaohResourceAvailabilityContext *c, int32_t resource)
{
    int32_t raw;

    if (resource == 0x0c) {
        if (c->sells(c->user_data, 0x0c) != 0) {
            return 1;
        }
        return pharaoh_resource_available(c, 0x09) != 0 && pharaoh_resource_available(c, 0x0b) != 0;
    }
    raw = raw_material(resource);
    if (c->sells(c->user_data, resource) != 0) {
        return 1;
    }
    if (resource == 0x0a) {
        return produced_with(c, raw, c->allow_resource_0a);
    }
    if (resource == 0x1c) {
        return produced_with(c, raw, c->allow_resource_1c);
    }
    if (resource != 0x22) {
        if (resource != 0x09 && c->sells(c->user_data, raw) != 0) {
            return 1;
        }
        return c->can_get(c->user_data, raw) != 0;
    }
    if (c->sells(c->user_data, 0x22) != 0) {
        return 1;
    }
    return pharaoh_resource_available(c, 0x1f) != 0 && pharaoh_resource_available(c, 0x0d) != 0;
}
