#include "pharaoh/monuments/royal_tomb_queries.h"

#include <stddef.h>

_Static_assert(offsetof(PharaohMonumentAnimationState, frame_count) == 4 &&
    offsetof(PharaohMonumentAnimationState, frame) == 8,
    "Native scripted monument animation offsets");

/* Complete hot-C owner of native 0x004021B0; logical result is AL. */
bool pharaoh_monument_animation_tick(PharaohMonumentAnimationState *state)
{
    state->frame = (int32_t)((uint32_t)state->frame + 1u);
    if (state->frame >= state->frame_count) {
        state->frame = 0;
        return true;
    }
    return false;
}

/* Complete hot-C owner of native 0x004E52D0; output remains untouched. */
int32_t pharaoh_monument_no_progress(void *self, int32_t building_id,
    int32_t *output)
{
    (void)self;
    (void)building_id;
    (void)output;
    return 0;
}

typedef enum PharaohTombAccessResultSource {
    PHARAOH_TOMB_RESULT_Y,
    PHARAOH_TOMB_RESULT_Y_ADDRESS
} PharaohTombAccessResultSource;

typedef struct PharaohTombAccessRule {
    int8_t delta_x;
    int8_t delta_y;
    PharaohTombAccessResultSource result_source;
} PharaohTombAccessRule;

typedef enum PharaohTombAccessKind {
    PHARAOH_TOMB_ACCESS_SMALL,
    PHARAOH_TOMB_ACCESS_MEDIUM,
    PHARAOH_TOMB_ACCESS_LARGE,
    PHARAOH_TOMB_ACCESS_GRAND
} PharaohTombAccessKind;

static const PharaohTombAccessRule tomb_access_rules[] = {
    { 2,  1, PHARAOH_TOMB_RESULT_Y},
    { 3,  2, PHARAOH_TOMB_RESULT_Y_ADDRESS},
    { 3,  1, PHARAOH_TOMB_RESULT_Y},
    { 2, -1, PHARAOH_TOMB_RESULT_Y_ADDRESS},
    { 2, -1, PHARAOH_TOMB_RESULT_Y},
    { 1, -1, PHARAOH_TOMB_RESULT_Y_ADDRESS},
    { 1, -1, PHARAOH_TOMB_RESULT_Y},
    {-1,  0, PHARAOH_TOMB_RESULT_Y_ADDRESS},
    {-1,  0, PHARAOH_TOMB_RESULT_Y},
    { 0,  0, PHARAOH_TOMB_RESULT_Y_ADDRESS},
    { 3,  0, PHARAOH_TOMB_RESULT_Y},
    { 1,  0, PHARAOH_TOMB_RESULT_Y_ADDRESS},
    { 3,  2, PHARAOH_TOMB_RESULT_Y},
    { 1,  3, PHARAOH_TOMB_RESULT_Y_ADDRESS},
    { 0,  1, PHARAOH_TOMB_RESULT_Y},
    { 3,  5, PHARAOH_TOMB_RESULT_Y_ADDRESS},
    {-1,  1, PHARAOH_TOMB_RESULT_Y_ADDRESS},
    { 0, -1, PHARAOH_TOMB_RESULT_Y_ADDRESS},
    { 3, -1, PHARAOH_TOMB_RESULT_Y},
    { 2,  0, PHARAOH_TOMB_RESULT_Y},
    {-1,  1, PHARAOH_TOMB_RESULT_Y},
    { 0,  1, PHARAOH_TOMB_RESULT_Y_ADDRESS},
    { 1,  3, PHARAOH_TOMB_RESULT_Y},
    { 0,  2, PHARAOH_TOMB_RESULT_Y_ADDRESS},
    { 5,  4, PHARAOH_TOMB_RESULT_Y},
    { 3,  6, PHARAOH_TOMB_RESULT_Y}
};

static const uint8_t small_tomb_access_rules[] =
    {0, 1, 2, 3, 4, 5, 6, 7, 8};
static const uint8_t medium_tomb_access_rules[] =
    {0, 1, 10, 11, 12, 13, 14, 15, 8, 16};
static const uint8_t large_tomb_access_rules[] =
    {6, 3, 6, 17, 6, 11, 2, 3, 6, 3, 18, 11, 19, 7, 8, 11, 0, 7, 20, 17, 4};
static const uint8_t grand_tomb_access_rules[] = {
    0, 1, 0, 11, 0, 11, 2, 21, 22, 23, 12, 1, 24, 21, 25, 11,
    0, 7, 8, 7, 20, 11, 19, 21, 22, 21, 22, 7, 20, 21, 22
};

static uint32_t tomb_access_result(uint32_t native_eax)
{
    return (native_eax & UINT32_C(0xFFFFFF00)) | UINT32_C(1);
}

static uint32_t royal_tomb_get_access_tile(PharaohTombAccessKind kind,
    PharaohBuildingTypeRecord *buildings, int32_t building_id,
    int32_t *out_x, int32_t *out_y)
{
    PharaohBuildingTypeRecord *part = &buildings[building_id];
    const uint8_t *rules;
    uint32_t rule_count;
    uint8_t fallback_rule = UINT8_C(0xFF);

    switch (kind) {
        case PHARAOH_TOMB_ACCESS_SMALL:
            rules = small_tomb_access_rules;
            rule_count = sizeof(small_tomb_access_rules);
            fallback_rule = 9;
            break;
        case PHARAOH_TOMB_ACCESS_MEDIUM:
            rules = medium_tomb_access_rules;
            rule_count = sizeof(medium_tomb_access_rules);
            break;
        case PHARAOH_TOMB_ACCESS_LARGE:
            rules = large_tomb_access_rules;
            rule_count = sizeof(large_tomb_access_rules);
            break;
        default:
            rules = grand_tomb_access_rules;
            rule_count = sizeof(grand_tomb_access_rules);
            break;
    }

    const uint32_t part_index = (uint32_t)(int32_t)part->subtype;
    const uint8_t rule_index =
        part_index < rule_count ? rules[part_index] : fallback_rule;
    if (rule_index == UINT8_C(0xFF)) {
        return tomb_access_result(
            (uint32_t)building_id * (uint32_t)sizeof(*part));
    }

    const PharaohTombAccessRule *rule = &tomb_access_rules[rule_index];
    *out_x = (int32_t)((uint32_t)(int32_t)part->x +
        (uint32_t)(int32_t)rule->delta_x);
    const uint32_t y = (uint32_t)(int32_t)part->y +
        (uint32_t)(int32_t)rule->delta_y;
    *out_y = (int32_t)y;
    return tomb_access_result(
        rule->result_source == PHARAOH_TOMB_RESULT_Y_ADDRESS ?
            (uint32_t)(uintptr_t)out_y : y);
}

/* Complete C translation of Pharaoh.exe 0x00545F60. */


/* Complete C translation of Pharaoh.exe 0x0054FED0. */


/* Complete C translation of Pharaoh.exe 0x005567B0. */


/* Complete C translation of Pharaoh.exe 0x00559460. */


/* Complete full-EAX zero-callee C translation of Pharaoh.exe 0x00545A30. */
uint32_t pharaoh_small_royal_tomb_get_access_tile(
    PharaohBuildingTypeRecord *buildings, int32_t building_id,
    int32_t *out_x, int32_t *out_y)
{
    return royal_tomb_get_access_tile(
        PHARAOH_TOMB_ACCESS_SMALL, buildings, building_id, out_x, out_y);
}

/* Complete full-EAX zero-callee C translation of Pharaoh.exe 0x0054F8A0. */
uint32_t pharaoh_grand_royal_tomb_get_access_tile(
    PharaohBuildingTypeRecord *buildings, int32_t building_id,
    int32_t *out_x, int32_t *out_y)
{
    return royal_tomb_get_access_tile(
        PHARAOH_TOMB_ACCESS_GRAND, buildings, building_id, out_x, out_y);
}

/* Complete full-EAX zero-callee C translation of Pharaoh.exe 0x00556230. */
uint32_t pharaoh_large_royal_tomb_get_access_tile(
    PharaohBuildingTypeRecord *buildings, int32_t building_id,
    int32_t *out_x, int32_t *out_y)
{
    return royal_tomb_get_access_tile(
        PHARAOH_TOMB_ACCESS_LARGE, buildings, building_id, out_x, out_y);
}

/* Complete full-EAX zero-callee C translation of Pharaoh.exe 0x00558F00. */
uint32_t pharaoh_medium_royal_tomb_get_access_tile(
    PharaohBuildingTypeRecord *buildings, int32_t building_id,
    int32_t *out_x, int32_t *out_y)
{
    return royal_tomb_get_access_tile(
        PHARAOH_TOMB_ACCESS_MEDIUM, buildings, building_id, out_x, out_y);
}
