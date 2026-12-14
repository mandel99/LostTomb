/* Empire editor resource list validation. */
#include "editor/EmpireResourceValidation.h"

#include <stddef.h>
#include "commerce/EmpireQueries.h"
#include "commerce/ResourceIds.h"

/* WORD permission slots relative to 0x00784CFC. */
enum {
    AllowCfc = 0x00, AllowD00 = 0x02, AllowD02 = 0x03, AllowD0c = 0x08,
    AllowD28 = 0x16, AllowD2a = 0x17, AllowD2c = 0x18, AllowD2e = 0x19,
    AllowD30 = 0x1a, AllowD32 = 0x1b, AllowD34 = 0x1c, AllowD3a = 0x1f
};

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
    uint8_t *object = c->objects + (size_t)index * 0x62u;
    int cleared = 0;

    if (object[0x18] == 0 && o->objectIs(o->userData, index, EmpireObjectLabel) != 0 && Unavailable(o, Straw)) {
        for (int32_t i = 0; i < 0x0e; ++i) {
            if (object[0x1e + i] == 2) {
                object[0x1e + i] = 0;
                *c->lastWarning = 'G';
                o->warning(o->userData, 0x47);
                break;
            }
        }
    }
    SortUnique(object + 0x1e, 0x0e);
    SortUnique(object + 0x34, 8);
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
    if (Pending(c, AllowD0c) && Unavailable(o, Linen)) {
        Withdraw(c, o, AllowD0c, 0xb2, 1);
    }
    if (Pending(c, AllowCfc) && Unavailable(o, Beer)) {
        Withdraw(c, o, AllowCfc, 0xb3, 1);
    }
    if (Pending(c, AllowD3a)) {
        if (Unavailable(o, GameMeat)) {
            Withdraw(c, o, AllowD3a, 0xec, 1);
        }
        if (Unavailable(o, Straw)) {
            Withdraw(c, o, AllowD3a, 0xec, 1);
        }
    }
    if (Pending(c, AllowD00) && Unavailable(o, Papyrus)) {
        Withdraw(c, o, AllowD00, 0xb4, 1);
    }
    if (Pending(c, AllowD02) && Unavailable(o, Papyrus)) {
        Withdraw(c, o, AllowD02, 0xb5, 1);
    }
    if (Pending(c, AllowD32) && Unavailable(o, Copper)) {
        Withdraw(c, o, AllowD32, 0xb6, 1);
    }
    if (Pending(c, AllowD34) && Unavailable(o, Wood)) {
        Withdraw(c, o, AllowD34, 0xb7, 1);
    }
    if (Pending(c, AllowD2a)) {
        if (c->allowed[AllowD28] == 0) {
            Withdraw(c, o, AllowD2a, 0xb8, 1);
        }
        if (c->allowed[AllowD32] == 0 && Unavailable(o, Weapons)) {
            Withdraw(c, o, AllowD2a, 0xbc, 1);
        }
    }
    if (Pending(c, AllowD2c) && c->allowed[AllowD28] == 0) {
        Withdraw(c, o, AllowD2c, 0xb9, 1);
    }
    if (Pending(c, AllowD2e)) {
        if (c->allowed[AllowD28] == 0) {
            Withdraw(c, o, AllowD2e, 0xba, 1);
        }
        if (c->allowed[AllowD34] == 0 && Unavailable(o, Chariots)) {
            Withdraw(c, o, AllowD2e, 0xbd, 0);
        }
    }
    if (Pending(c, AllowD30) && c->allowed[AllowD28] == 0) {
        Withdraw(c, o, AllowD30, 0xbb, 1);
    }
}
