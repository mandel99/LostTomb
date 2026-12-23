/* Resource availability for construction requirements. */
#include "commerce/ResourceAvailability.h"
#include "commerce/ResourceIds.h"

static int32_t RawMaterial(int32_t resource)
{
    switch (resource) {
    case Meat: return Straw;
    case Straw: return Grain;
    case Weapons: return Copper;
    case Pottery: return Clay;
    case Beer: return Barley;
    case Linen: return Flax;
    case LuxuryGoods: return Gems;
    case Papyrus: return Reeds;
    case Chariots: return Wood;
    case Paint: return Henna;
    default: return resource;
    }
}

static uint8_t ProducedWith(const ResourceAvailableContext *c, int32_t raw,
    const int16_t *allowed)
{
    if (c->sells(c->userData, raw) != 0 && *allowed != 0) {
        return 1;
    }
    if (c->canGet(c->userData, raw) == 0) {
        return 0;
    }
    return *allowed != 0;
}

uint8_t ResourceAvailable(const ResourceAvailableContext *c, int32_t resource)
{
    int32_t raw;

    if (resource == Bricks) {
        if (c->sells(c->userData, Bricks) != 0) {
            return 1;
        }
        return ResourceAvailable(c, Straw) != 0 && ResourceAvailable(c, Clay) != 0;
    }
    raw = RawMaterial(resource);
    if (c->sells(c->userData, resource) != 0) {
        return 1;
    }
    if (resource == Weapons) {
        return ProducedWith(c, raw, c->allowWeaponsmith);
    }
    if (resource == Chariots) {
        return ProducedWith(c, raw, c->allowChariotMaker);
    }
    if (resource != Lamps) {
        if (resource != Straw && c->sells(c->userData, raw) != 0) {
            return 1;
        }
        return c->canGet(c->userData, raw) != 0;
    }
    if (c->sells(c->userData, Lamps) != 0) {
        return 1;
    }
    return ResourceAvailable(c, Oil) != 0 && ResourceAvailable(c, Pottery) != 0;
}
