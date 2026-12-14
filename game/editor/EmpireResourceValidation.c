/* Empire editor resource list validation. */
#include "scenario/AllowedBuildings.h"
#include "editor/EmpireResourceValidation.h"

#include <stddef.h>
#include "commerce/EmpireQueries.h"
#include "commerce/ResourceIds.h"

static void SortUnique(uint8_t *list, int32_t count)
{
    for (int32_t pass = count; pass != 0; --pass) {
        for (int32_t j = count - 1; j > 0; --j) {
            const uint8_t v = list[j];
            const uint8_t u = list[j - 1];
            if (v == 0) {
                continue;
            }
            if (u == v) {
                list[j] = 0;
            } else if (u == 0 || v < u) {
                list[j - 1] = v;
                list[j] = u;
            }
        }
    }
}

static void Withdraw(const EmpireValidationContext *c, const EmpireValidationOperations *o,
    int32_t slot, int32_t text, int redraw)
{
    c->allowed[slot] = 0;
    *c->lastWarning = 'G';
    o->warning(o->userData, text);
    if (redraw) {
        *c->redraw = 1;
    }
}

static int Pending(const EmpireValidationContext *c, int32_t slot)
{
    return c->allowed[slot] != 0 && *c->lastWarning != 'G';
}

static int Unavailable(const EmpireValidationOperations *o, int32_t resource)
{
    return o->resourceAvailable(o->userData, resource) == 0;
}

void EmpireValidateResources(const EmpireValidationContext *c,
    const EmpireValidationOperations *o, int32_t index)
{
    EmpireObjectRecord *const object = &c->objects[index];
    int cleared = 0;

    if (object->cityType == 0 && o->objectIs(o->userData, index, EmpireObjectLabel) != 0 && Unavailable(o, Straw)) {
        for (int32_t i = 0; i < EmpireCitySoldResourceSlots; ++i) {
            if (object->soldResources[i] == 2) {
                object->soldResources[i] = 0;
                *c->lastWarning = 'G';
                o->warning(o->userData, 0x47);
                break;
            }
        }
    }
    SortUnique(object->soldResources, EmpireCitySoldResourceSlots);
    SortUnique(object->boughtResources, EmpireCityResourceSlots);
    for (int32_t i = 0; i < 3; ++i) {
        if (o->requirementsMet(o->userData, c->requirements[i]) == 0) {
            c->requirements[i] = 0;
            cleared = 1;
        } else if (!cleared) {
            continue;
        }
        *c->lastWarning = 'G';
        o->warning(o->userData, 0x57);
    }
    if (Pending(c, AllowedMortuary) && Unavailable(o, Linen)) {
        Withdraw(c, o, AllowedMortuary, 0xb2, 1);
    }
    if (Pending(c, AllowedSenetHouse) && Unavailable(o, Beer)) {
        Withdraw(c, o, AllowedSenetHouse, 0xb3, 1);
    }
    if (Pending(c, AllowedZoo)) {
        if (Unavailable(o, GameMeat)) {
            Withdraw(c, o, AllowedZoo, 0xec, 1);
        }
        if (Unavailable(o, Straw)) {
            Withdraw(c, o, AllowedZoo, 0xec, 1);
        }
    }
    if (Pending(c, AllowedScribalSchool) && Unavailable(o, Papyrus)) {
        Withdraw(c, o, AllowedScribalSchool, 0xb4, 1);
    }
    if (Pending(c, AllowedLibrary) && Unavailable(o, Papyrus)) {
        Withdraw(c, o, AllowedLibrary, 0xb5, 1);
    }
    if (Pending(c, AllowedWeaponsmith) && Unavailable(o, Copper)) {
        Withdraw(c, o, AllowedWeaponsmith, 0xb6, 1);
    }
    if (Pending(c, AllowedChariotMaker) && Unavailable(o, Wood)) {
        Withdraw(c, o, AllowedChariotMaker, 0xb7, 1);
    }
    if (Pending(c, AllowedInfantryFort)) {
        if (c->allowed[AllowedRecruiter] == 0) {
            Withdraw(c, o, AllowedInfantryFort, 0xb8, 1);
        }
        if (c->allowed[AllowedWeaponsmith] == 0 && Unavailable(o, Weapons)) {
            Withdraw(c, o, AllowedInfantryFort, 0xbc, 1);
        }
    }
    if (Pending(c, AllowedArchersFort) && c->allowed[AllowedRecruiter] == 0) {
        Withdraw(c, o, AllowedArchersFort, 0xb9, 1);
    }
    if (Pending(c, AllowedCharioteersFort)) {
        if (c->allowed[AllowedRecruiter] == 0) {
            Withdraw(c, o, AllowedCharioteersFort, 0xba, 1);
        }
        if (c->allowed[AllowedChariotMaker] == 0 && Unavailable(o, Chariots)) {
            Withdraw(c, o, AllowedCharioteersFort, 0xbd, 0);
        }
    }
    if (Pending(c, AllowedMilitaryAcademy) && c->allowed[AllowedRecruiter] == 0) {
        Withdraw(c, o, AllowedMilitaryAcademy, 0xbb, 1);
    }
}
