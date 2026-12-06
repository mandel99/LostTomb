/* Empire editor resource list validation. */
#include "pharaoh/editor/empire_resource_validation.h"

#include <stddef.h>

/* WORD permission slots relative to 0x00784CFC. */
enum {
    ALLOW_CFC = 0x00, ALLOW_D00 = 0x02, ALLOW_D02 = 0x03, ALLOW_D0C = 0x08,
    ALLOW_D28 = 0x16, ALLOW_D2A = 0x17, ALLOW_D2C = 0x18, ALLOW_D2E = 0x19,
    ALLOW_D30 = 0x1a, ALLOW_D32 = 0x1b, ALLOW_D34 = 0x1c, ALLOW_D3A = 0x1f
};

static void sort_unique(uint8_t *list, int32_t count)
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

static void withdraw(const PharaohEmpireValidationContext *c, const PharaohEmpireValidationOperations *o,
    int32_t slot, int32_t text, int redraw)
{
    c->allowed[slot] = 0;
    *c->last_warning = 'G';
    o->warning(o->user_data, text);
    if (redraw) {
        *c->redraw = 1;
    }
}

static int pending(const PharaohEmpireValidationContext *c, int32_t slot)
{
    return c->allowed[slot] != 0 && *c->last_warning != 'G';
}

static int unavailable(const PharaohEmpireValidationOperations *o, int32_t resource)
{
    return o->resource_available(o->user_data, resource) == 0;
}

void pharaoh_empire_validate_resources(const PharaohEmpireValidationContext *c,
    const PharaohEmpireValidationOperations *o, int32_t index)
{
    uint8_t *object = c->objects + (size_t)index * 0x62u;
    int cleared = 0;

    if (object[0x18] == 0 && o->object_is(o->user_data, index, 2) != 0 && unavailable(o, 9)) {
        for (int32_t i = 0; i < 0x0e; ++i) {
            if (object[0x1e + i] == 2) {
                object[0x1e + i] = 0;
                *c->last_warning = 'G';
                o->warning(o->user_data, 0x47);
                break;
            }
        }
    }
    sort_unique(object + 0x1e, 0x0e);
    sort_unique(object + 0x34, 8);
    for (int32_t i = 0; i < 3; ++i) {
        if (o->requirements_met(o->user_data, c->requirements[i]) == 0) {
            c->requirements[i] = 0;
            cleared = 1;
        } else if (!cleared) {
            continue;
        }
        *c->last_warning = 'G';
        o->warning(o->user_data, 0x57);
    }
    if (pending(c, ALLOW_D0C) && unavailable(o, 0x11)) {
        withdraw(c, o, ALLOW_D0C, 0xb2, 1);
    }
    if (pending(c, ALLOW_CFC) && unavailable(o, 0x0f)) {
        withdraw(c, o, ALLOW_CFC, 0xb3, 1);
    }
    if (pending(c, ALLOW_D3A)) {
        if (unavailable(o, 8)) {
            withdraw(c, o, ALLOW_D3A, 0xec, 1);
        }
        if (unavailable(o, 9)) {
            withdraw(c, o, ALLOW_D3A, 0xec, 1);
        }
    }
    if (pending(c, ALLOW_D00) && unavailable(o, 0x17)) {
        withdraw(c, o, ALLOW_D00, 0xb4, 1);
    }
    if (pending(c, ALLOW_D02) && unavailable(o, 0x17)) {
        withdraw(c, o, ALLOW_D02, 0xb5, 1);
    }
    if (pending(c, ALLOW_D32) && unavailable(o, 0x1d)) {
        withdraw(c, o, ALLOW_D32, 0xb6, 1);
    }
    if (pending(c, ALLOW_D34) && unavailable(o, 0x14)) {
        withdraw(c, o, ALLOW_D34, 0xb7, 1);
    }
    if (pending(c, ALLOW_D2A)) {
        if (c->allowed[ALLOW_D28] == 0) {
            withdraw(c, o, ALLOW_D2A, 0xb8, 1);
        }
        if (c->allowed[ALLOW_D32] == 0 && unavailable(o, 0x0a)) {
            withdraw(c, o, ALLOW_D2A, 0xbc, 1);
        }
    }
    if (pending(c, ALLOW_D2C) && c->allowed[ALLOW_D28] == 0) {
        withdraw(c, o, ALLOW_D2C, 0xb9, 1);
    }
    if (pending(c, ALLOW_D2E)) {
        if (c->allowed[ALLOW_D28] == 0) {
            withdraw(c, o, ALLOW_D2E, 0xba, 1);
        }
        if (c->allowed[ALLOW_D34] == 0 && unavailable(o, 0x1c)) {
            withdraw(c, o, ALLOW_D2E, 0xbd, 0);
        }
    }
    if (pending(c, ALLOW_D30) && c->allowed[ALLOW_D28] == 0) {
        withdraw(c, o, ALLOW_D30, 0xbb, 1);
    }
}
