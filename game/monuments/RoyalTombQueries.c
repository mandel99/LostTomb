#include "monuments/RoyalTombQueries.h"

#include <stddef.h>

_Static_assert(offsetof(MonumentAnimation, frameCount) == 4 &&
    offsetof(MonumentAnimation, frame) == 8,
    "Native scripted monument animation offsets");

/* Complete hot-C owner of native 0x004021B0; logical result is AL. */
bool MonumentAnimationTick(MonumentAnimation *state)
{
    state->frame = (int32_t)((uint32_t)state->frame + 1u);
    if (state->frame >= state->frameCount) {
        state->frame = 0;
        return true;
    }
    return false;
}

/* Complete hot-C owner of native 0x004E52D0; output remains untouched. */
int32_t MonumentNoProgress(void *self, int32_t buildingId,
    int32_t *output)
{
    (void)self;
    (void)buildingId;
    (void)output;
    return 0;
}

typedef enum TombAccessResultSource {
    TombResultY,
    TombResultYAddress
} TombAccessResultSource;

typedef struct TombAccessRule {
    int8_t deltaX;
    int8_t deltaY;
    TombAccessResultSource resultSource;
} TombAccessRule;

typedef enum TombAccessKind {
    TombAccessSmall,
    TombAccessMedium,
    TombAccessLarge,
    TombAccessGrand
} TombAccessKind;

static const TombAccessRule tombAccessRules[] = {
    { 2,  1, TombResultY},
    { 3,  2, TombResultYAddress},
    { 3,  1, TombResultY},
    { 2, -1, TombResultYAddress},
    { 2, -1, TombResultY},
    { 1, -1, TombResultYAddress},
    { 1, -1, TombResultY},
    {-1,  0, TombResultYAddress},
    {-1,  0, TombResultY},
    { 0,  0, TombResultYAddress},
    { 3,  0, TombResultY},
    { 1,  0, TombResultYAddress},
    { 3,  2, TombResultY},
    { 1,  3, TombResultYAddress},
    { 0,  1, TombResultY},
    { 3,  5, TombResultYAddress},
    {-1,  1, TombResultYAddress},
    { 0, -1, TombResultYAddress},
    { 3, -1, TombResultY},
    { 2,  0, TombResultY},
    {-1,  1, TombResultY},
    { 0,  1, TombResultYAddress},
    { 1,  3, TombResultY},
    { 0,  2, TombResultYAddress},
    { 5,  4, TombResultY},
    { 3,  6, TombResultY}
};

static const uint8_t smallTombAccessRules[] =
    {0, 1, 2, 3, 4, 5, 6, 7, 8};
static const uint8_t mediumTombAccessRules[] =
    {0, 1, 10, 11, 12, 13, 14, 15, 8, 16};
static const uint8_t largeTombAccessRules[] =
    {6, 3, 6, 17, 6, 11, 2, 3, 6, 3, 18, 11, 19, 7, 8, 11, 0, 7, 20, 17, 4};
static const uint8_t grandTombAccessRules[] = {
    0, 1, 0, 11, 0, 11, 2, 21, 22, 23, 12, 1, 24, 21, 25, 11,
    0, 7, 8, 7, 20, 11, 19, 21, 22, 21, 22, 7, 20, 21, 22
};

static uint32_t TombAccessResult(uint32_t nativeEax)
{
    return (nativeEax & UINT32_C(0xFFFFFF00)) | UINT32_C(1);
}

static uint32_t RoyalTombGetAccessTile(TombAccessKind kind,
    BuildingTypeRecord *buildings, int32_t buildingId,
    int32_t *outX, int32_t *outY)
{
    BuildingTypeRecord *part = &buildings[buildingId];
    const uint8_t *rules;
    uint32_t ruleCount;
    uint8_t fallbackRule = UINT8_C(0xFF);

    switch (kind) {
        case TombAccessSmall:
            rules = smallTombAccessRules;
            ruleCount = sizeof(smallTombAccessRules);
            fallbackRule = 9;
            break;
        case TombAccessMedium:
            rules = mediumTombAccessRules;
            ruleCount = sizeof(mediumTombAccessRules);
            break;
        case TombAccessLarge:
            rules = largeTombAccessRules;
            ruleCount = sizeof(largeTombAccessRules);
            break;
        default:
            rules = grandTombAccessRules;
            ruleCount = sizeof(grandTombAccessRules);
            break;
    }

    const uint32_t partIndex = (uint32_t)(int32_t)part->subtype;
    const uint8_t ruleIndex =
        partIndex < ruleCount ? rules[partIndex] : fallbackRule;
    if (ruleIndex == UINT8_C(0xFF)) {
        return TombAccessResult(
            (uint32_t)buildingId * (uint32_t)sizeof(*part));
    }

    const TombAccessRule *rule = &tombAccessRules[ruleIndex];
    *outX = (int32_t)((uint32_t)(int32_t)part->x +
        (uint32_t)(int32_t)rule->deltaX);
    const uint32_t y = (uint32_t)(int32_t)part->y +
        (uint32_t)(int32_t)rule->deltaY;
    *outY = (int32_t)y;
    return TombAccessResult(
        rule->resultSource == TombResultYAddress ?
            (uint32_t)(uintptr_t)outY : y);
}

/* Complete C translation of Pharaoh.exe 0x00545F60. */


/* Complete C translation of Pharaoh.exe 0x0054FED0. */


/* Complete C translation of Pharaoh.exe 0x005567B0. */


/* Complete C translation of Pharaoh.exe 0x00559460. */


/* Complete full-EAX zero-callee C translation of Pharaoh.exe 0x00545A30. */
uint32_t SmallRoyalTombGetAccessTile(
    BuildingTypeRecord *buildings, int32_t buildingId,
    int32_t *outX, int32_t *outY)
{
    return RoyalTombGetAccessTile(
        TombAccessSmall, buildings, buildingId, outX, outY);
}

/* Complete full-EAX zero-callee C translation of Pharaoh.exe 0x0054F8A0. */
uint32_t GrandRoyalTombGetAccessTile(
    BuildingTypeRecord *buildings, int32_t buildingId,
    int32_t *outX, int32_t *outY)
{
    return RoyalTombGetAccessTile(
        TombAccessGrand, buildings, buildingId, outX, outY);
}

/* Complete full-EAX zero-callee C translation of Pharaoh.exe 0x00556230. */
uint32_t LargeRoyalTombGetAccessTile(
    BuildingTypeRecord *buildings, int32_t buildingId,
    int32_t *outX, int32_t *outY)
{
    return RoyalTombGetAccessTile(
        TombAccessLarge, buildings, buildingId, outX, outY);
}

/* Complete full-EAX zero-callee C translation of Pharaoh.exe 0x00558F00. */
uint32_t MediumRoyalTombGetAccessTile(
    BuildingTypeRecord *buildings, int32_t buildingId,
    int32_t *outX, int32_t *outY)
{
    return RoyalTombGetAccessTile(
        TombAccessMedium, buildings, buildingId, outX, outY);
}
