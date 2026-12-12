#include "pharaoh/rendering/monument_spot_animation.h"
#include "pharaoh/building/building_type_ids.h"

#include <stddef.h>

enum { PHARAOH_MONUMENT_SPOT_IDLE = 3 };

_Static_assert(sizeof(PharaohMonumentWorkSpotBinding) == 16 &&
               offsetof(PharaohMonumentWorkSpotBinding,
                        initial_work_remaining) == 12 &&
               offsetof(PharaohMonumentWorkSpotBinding, spot) == 8,
               "native monument work-spot binding layout changed");

static int32_t wrapped_add3(int32_t a, int32_t b, int32_t c)
{
    return (int32_t)((uint32_t)a + (uint32_t)b + (uint32_t)c);
}

static int32_t scaled_difference(int32_t difference, int32_t frame,
    int32_t last_frame)
{
    return (int32_t)((uint32_t)difference * (uint32_t)frame) / last_frame;
}

static void get_draw_info_for_view(
    const PharaohMonumentSpotDrawContext *context,
    const PharaohMonumentSpotAnimation *spot,
    int32_t *x, int32_t *y, int32_t *image, int32_t view)
{
    const PharaohMonumentAnimScript *script;
    const PharaohMonumentAnimSequence *sequence;
    const PharaohMonumentAnimImages *images;
    const PharaohMonumentAnimPosition *position_from;
    const PharaohMonumentAnimPosition *position_to;
    int32_t image_add;
    int32_t known_image;
    int32_t difference;

    /* Native write order is observable if output pointers alias. */
    *x = 0;
    *y = 0;
    *image = 0;
    if (spot->mode == PHARAOH_MONUMENT_SPOT_IDLE || spot->script < 0 ||
        spot->script >= PHARAOH_MONUMENT_ANIMATION_SCRIPT_COUNT) return;

    script = &context->scripts[spot->script];
    if (spot->sequence < 0 || spot->sequence >= script->sequence_count) return;
    sequence = &script->sequences[spot->sequence];
    image_add = spot->reverse != 0 ? sequence->image_add_reverse[view] :
        sequence->image_add[view];
    if (image_add < 0 || sequence->images < 0 ||
        sequence->images >= script->image_count) return;
    if (sequence->position_from < 0 ||
        sequence->position_from >= script->position_count ||
        sequence->position_to < 0 ||
        sequence->position_to >= script->position_count) return;
    if (spot->frame < 0 || spot->frame > sequence->last_frame) return;

    images = &script->images[sequence->images];
    position_from = &script->positions[
        sequence->position_from * PHARAOH_MONUMENT_ANIMATION_VIEWS + view];
    position_to = &script->positions[
        sequence->position_to * PHARAOH_MONUMENT_ANIMATION_VIEWS + view];

    *image = (int32_t)((uint32_t)(spot->frame % images->frames) *
        (uint32_t)images->frame_step +
        context->groups[images->image_group].first_image +
        (uint32_t)images->image_offset + (uint32_t)image_add);
    difference = (int32_t)((uint32_t)position_to->x -
        (uint32_t)position_from->x);
    *x = wrapped_add3(scaled_difference(difference, spot->frame,
        sequence->last_frame), script->x_offset, position_from->x);
    difference = (int32_t)((uint32_t)position_to->y -
        (uint32_t)position_from->y);
    *y = wrapped_add3(scaled_difference(difference, spot->frame,
        sequence->last_frame), script->y_offset, position_from->y);

    known_image = context->image_record_count <= *image ? 0 : *image;
    *x = (int32_t)((uint32_t)*x -
        (uint32_t)(int32_t)context->images[known_image].sprite_offset_x);
    known_image = context->image_record_count <= *image ? 0 : *image;
    *y = (int32_t)((uint32_t)*y -
        (uint32_t)(int32_t)context->images[known_image].sprite_offset_y);
}

/* Complete zero-callee C translation of Pharaoh.exe 0x0041F910. */
void pharaoh_monument_spot_get_draw_info(
    const PharaohMonumentSpotDrawContext *context,
    const PharaohMonumentSpotAnimation *spot,
    int32_t *x, int32_t *y, int32_t *image)
{
    get_draw_info_for_view(context, spot, x, y, image,
        context->map_orientation / 2);
}

/* Complete zero-callee C translation of Pharaoh.exe 0x0041FAD0. */
void pharaoh_monument_spot_get_draw_info_for_direction(
    const PharaohMonumentSpotDrawContext *context,
    const PharaohMonumentSpotAnimation *spot,
    int32_t *x, int32_t *y, int32_t *image, int32_t direction)
{
    int32_t view = direction - context->map_orientation / 2;
    if (view < 0) view += PHARAOH_MONUMENT_ANIMATION_VIEWS;
    get_draw_info_for_view(context, spot, x, y, image, view);
}

/* Complete one-callee C translation of Pharaoh.exe 0x0041FCA0. */
void pharaoh_monument_spot_start(
    PharaohMonumentSpotAnimation *spot, int16_t mode,
    const PharaohMonumentAnimScript *scripts, int32_t script_count,
    PharaohCrtRandom *random)
{
    const PharaohMonumentAnimScript *script;
    const PharaohMonumentAnimTransition *transitions;
    const PharaohMonumentAnimTransition *choice;
    int32_t row;
    int32_t choice_count;

    spot->mode = mode;
    if (spot->script < 0 || spot->script >= script_count)
        return;

    script = &scripts[spot->script];
    spot->sequence = -1;
    if (script->transition_count <= 0)
        return;

    transitions = (const PharaohMonumentAnimTransition *)script->transitions;
    for (row = 0; row < script->transition_count; ++row) {
        if (transitions[row * 5].sequence < 0)
            break;
    }
    if (row == script->transition_count)
        return;

    choice = &transitions[row * 5 + 1];
    for (choice_count = 0; choice_count < 4; ++choice_count) {
        if (choice[choice_count].sequence < 0)
            break;
    }
    if (choice_count == 0)
        return;

    choice += (int32_t)(pharaoh_crt_random_next(random) %
        (uint32_t)choice_count);
    spot->sequence = choice->sequence;
    spot->reverse = choice->reverse;
    if (spot->sequence < 0 || spot->sequence >= script->sequence_count) {
        spot->sequence = -1;
        return;
    }
    spot->frame = spot->reverse != 0 ?
        script->sequences[spot->sequence].last_frame : 0;
}

static void reset_work_spots(const PharaohMonumentWorkSpotBinding *bindings,
    int32_t count, const PharaohMonumentAnimScript *scripts,
    int32_t script_count, PharaohCrtRandom *random)
{
    int32_t index;
    for (index = 0; index < count; ++index) {
        PharaohMonumentSpotAnimation *spot = bindings[index].spot;
        spot->walker_id = 0;
        pharaoh_monument_spot_start(spot, PHARAOH_MONUMENT_SPOT_IDLE,
            scripts, script_count, random);
        spot->work_remaining = bindings[index].initial_work_remaining;
    }
}

/* Complete one-callee C translations of the six native reset loops. */
void pharaoh_sphinx_reset_work_spots(const PharaohMonumentWorkSpotBinding *bindings,
    const PharaohMonumentAnimScript *scripts, int32_t script_count,
    PharaohCrtRandom *random)
{
    reset_work_spots(bindings, 22, scripts, script_count, random);
}

void pharaoh_sun_temple_reset_work_spots(const PharaohMonumentWorkSpotBinding *bindings,
    const PharaohMonumentAnimScript *scripts, int32_t script_count,
    PharaohCrtRandom *random)
{
    reset_work_spots(bindings, 13, scripts, script_count, random);
}

void pharaoh_library_reset_work_spots(const PharaohMonumentWorkSpotBinding *bindings,
    const PharaohMonumentAnimScript *scripts, int32_t script_count,
    PharaohCrtRandom *random)
{
    reset_work_spots(bindings, 27, scripts, script_count, random);
}

void pharaoh_abu_simbel_reset_work_spots(const PharaohMonumentWorkSpotBinding *bindings,
    const PharaohMonumentAnimScript *scripts, int32_t script_count,
    PharaohCrtRandom *random)
{
    reset_work_spots(bindings, 56, scripts, script_count, random);
}

void pharaoh_caesareum_reset_work_spots(const PharaohMonumentWorkSpotBinding *bindings,
    const PharaohMonumentAnimScript *scripts, int32_t script_count,
    PharaohCrtRandom *random)
{
    reset_work_spots(bindings, 27, scripts, script_count, random);
}

void pharaoh_lighthouse_reset_work_spots(const PharaohMonumentWorkSpotBinding *bindings,
    const PharaohMonumentAnimScript *scripts, int32_t script_count,
    PharaohCrtRandom *random)
{
    reset_work_spots(bindings, 15, scripts, script_count, random);
}

/* Complete one-callee C translation of Pharaoh.exe 0x004212F0. */
void pharaoh_royal_tomb_reset_work_spots(
    const PharaohMonumentWorkSpotGroup groups[25],
    const PharaohMonumentAnimScript *scripts, int32_t script_count,
    PharaohCrtRandom *random)
{
    int32_t group_index;
    for (group_index = 0; group_index < 25; ++group_index) {
        const PharaohMonumentWorkSpotBinding *bindings = groups[group_index].bindings;
        int32_t spot_index;
        for (spot_index = 0; spot_index < 3; ++spot_index) {
            PharaohMonumentSpotAnimation *spot = bindings[spot_index].spot;
            spot->walker_id = 0;
            pharaoh_monument_spot_start(spot, PHARAOH_MONUMENT_SPOT_IDLE,
                scripts, script_count, random);
            spot->work_remaining = groups[group_index].initial_work_override != NULL ?
                groups[group_index].initial_work_override[spot_index].initial_work_remaining :
                bindings[spot_index].initial_work_remaining;
        }
    }
}

/* Complete one-callee C translation of Pharaoh.exe 0x004E5B90. */
void pharaoh_obelisk_reset_work_spots(int16_t building_type,
    const PharaohMonumentWorkSpotBinding small_bindings[10],
    const PharaohMonumentWorkSpotBinding large_bindings[18],
    const PharaohMonumentAnimScript *scripts, int32_t script_count,
    PharaohCrtRandom *random)
{
    const PharaohMonumentWorkSpotBinding *bindings =
        building_type == BuildingSmallObelisk ? small_bindings : large_bindings;
    reset_work_spots(bindings, building_type == BuildingSmallObelisk ? 10 : 18,
        scripts, script_count, random);
}

/* Complete two-callee C translation of Pharaoh.exe 0x0041FDB0. */
void pharaoh_monument_spot_animate(PharaohMonumentSpotAnimation *spot,
    const PharaohMonumentAnimScript *scripts, int32_t script_count,
    const PharaohWalkerQueryRecord *walkers, PharaohCrtRandom *random)
{
    const PharaohMonumentAnimScript *script;
    const PharaohMonumentAnimSequence *sequence;
    const PharaohMonumentAnimTransition *transitions;
    const PharaohMonumentAnimTransition *row = NULL;
    const PharaohMonumentAnimTransition *choice;
    int32_t row_index;
    int32_t choice_count;

    if (spot->walker_id != 0 &&
        walkers[spot->walker_id].action_state != spot->walker_action) {
        spot->walker_id = 0;
        spot->walker_action = 0;
        spot->mode = PHARAOH_MONUMENT_SPOT_IDLE;
        return;
    }
    if (spot->mode == 2 || spot->mode == PHARAOH_MONUMENT_SPOT_IDLE ||
        spot->script < 0 || spot->script >= script_count) return;

    script = &scripts[spot->script];
    if (spot->sequence < 0 || spot->sequence >= script->sequence_count) return;
    sequence = &script->sequences[spot->sequence];
    spot->frame += spot->reverse != 0 ? -1 : 1;
    if (spot->frame >= 0 && spot->frame <= sequence->last_frame) return;

    if (spot->mode == 1) {
        spot->frame = spot->frame > sequence->last_frame ?
            sequence->last_frame : 0;
        return;
    }

    transitions = (const PharaohMonumentAnimTransition *)script->transitions;
    for (row_index = 0; row_index < script->transition_count; ++row_index) {
        row = &transitions[row_index * 5];
        if (row->sequence == spot->sequence && row->reverse == spot->reverse)
            break;
    }
    if (row_index >= script->transition_count) {
        pharaoh_monument_spot_start(spot, PHARAOH_MONUMENT_SPOT_IDLE,
            scripts, script_count, random);
        return;
    }

    choice = row + 1;
    for (choice_count = 0; choice_count < 4; ++choice_count) {
        if (choice[choice_count].sequence < 0) break;
    }
    if (choice_count == 0) {
        pharaoh_monument_spot_start(spot, PHARAOH_MONUMENT_SPOT_IDLE,
            scripts, script_count, random);
        return;
    }

    choice += (int32_t)(pharaoh_crt_random_next(random) %
        (uint32_t)choice_count);
    spot->sequence = choice->sequence;
    spot->reverse = choice->reverse;
    if (spot->sequence < 0 || spot->sequence >= script->sequence_count) {
        pharaoh_monument_spot_start(spot, PHARAOH_MONUMENT_SPOT_IDLE,
            scripts, script_count, random);
        return;
    }
    spot->frame = spot->reverse != 0 ?
        script->sequences[spot->sequence].last_frame : 0;
}

static void animate_work_spots(const PharaohMonumentWorkSpotBinding *bindings,
    int32_t count, const PharaohMonumentAnimScript *scripts,
    int32_t script_count, const PharaohWalkerQueryRecord *walkers,
    PharaohCrtRandom *random)
{
    int32_t index;
    for (index = 0; index < count; ++index) {
        pharaoh_monument_spot_animate(bindings[index].spot, scripts,
            script_count, walkers, random);
    }
}

/* Complete one-callee C translation of Pharaoh.exe 0x0041FF20. */
void pharaoh_sphinx_animate_work_spots(const PharaohMonumentWorkSpotBinding *bindings,
    const PharaohMonumentAnimScript *scripts, int32_t script_count,
    const PharaohWalkerQueryRecord *walkers, PharaohCrtRandom *random)
{ animate_work_spots(bindings, 22, scripts, script_count, walkers, random); }

/* Complete one-callee C translation of Pharaoh.exe 0x0041FF40. */
void pharaoh_sun_temple_animate_work_spots(const PharaohMonumentWorkSpotBinding *bindings,
    const PharaohMonumentAnimScript *scripts, int32_t script_count,
    const PharaohWalkerQueryRecord *walkers, PharaohCrtRandom *random)
{ animate_work_spots(bindings, 13, scripts, script_count, walkers, random); }

/* Complete one-callee C translation of Pharaoh.exe 0x004206D0. */
void pharaoh_library_animate_work_spots(const PharaohMonumentWorkSpotBinding *bindings,
    const PharaohMonumentAnimScript *scripts, int32_t script_count,
    const PharaohWalkerQueryRecord *walkers, PharaohCrtRandom *random)
{ animate_work_spots(bindings, 27, scripts, script_count, walkers, random); }

/* Complete one-callee C translation of Pharaoh.exe 0x00420A10. */
void pharaoh_abu_simbel_animate_work_spots(const PharaohMonumentWorkSpotBinding *bindings,
    const PharaohMonumentAnimScript *scripts, int32_t script_count,
    const PharaohWalkerQueryRecord *walkers, PharaohCrtRandom *random)
{ animate_work_spots(bindings, 56, scripts, script_count, walkers, random); }

/* Complete one-callee C translation of Pharaoh.exe 0x00420D40. */
void pharaoh_caesareum_animate_work_spots(const PharaohMonumentWorkSpotBinding *bindings,
    const PharaohMonumentAnimScript *scripts, int32_t script_count,
    const PharaohWalkerQueryRecord *walkers, PharaohCrtRandom *random)
{ animate_work_spots(bindings, 27, scripts, script_count, walkers, random); }

/* Complete one-callee C translation of Pharaoh.exe 0x00421040. */
void pharaoh_lighthouse_animate_work_spots(const PharaohMonumentWorkSpotBinding *bindings,
    const PharaohMonumentAnimScript *scripts, int32_t script_count,
    const PharaohWalkerQueryRecord *walkers, PharaohCrtRandom *random)
{ animate_work_spots(bindings, 15, scripts, script_count, walkers, random); }

/* Complete one-callee C translation of Pharaoh.exe 0x004216D0. */
void pharaoh_royal_tomb_animate_work_spots(
    PharaohMonumentWorkSpotGroup groups[25],
    const PharaohMonumentAnimScript *scripts, int32_t script_count,
    const PharaohWalkerQueryRecord *walkers, PharaohCrtRandom *random)
{
    int32_t group;
    for (group = 0; group < 25; ++group) {
        animate_work_spots(groups[group].bindings, 3, scripts, script_count,
            walkers, random);
    }
}

/* Complete query-plus-loop C translation of Pharaoh.exe 0x004E5A80. */
void pharaoh_obelisk_animate_work_spots(
    const PharaohMonumentAnimationRegistry *registry,
    const PharaohMonumentAnimScript *scripts, int32_t script_count,
    const PharaohWalkerQueryRecord *walkers, PharaohCrtRandom *random)
{
    const int32_t building_id = registry->find_incomplete_obelisk(registry->find_user);
    const int16_t *type;
    int32_t index;
    if (building_id == 0) return;
    /* The native re-reads the type for the bound and the table each spot. */
    type = &registry->buildings[building_id].building_type;
    for (index = 0; index < (*type == 207 ? 10 : 18); ++index) {
        const PharaohMonumentWorkSpotBinding *spots =
            *type == 207 ? registry->small_obelisk : registry->large_obelisk;
        pharaoh_monument_spot_animate(spots[index].spot, scripts,
            script_count, walkers, random);
    }
}

/* Complete eight-callee dispatcher translation of Pharaoh.exe 0x0041FF60. */
void pharaoh_monument_animate_all(
    const PharaohMonumentAnimationRegistry *registry,
    const PharaohMonumentAnimScript *scripts, int32_t script_count,
    const PharaohWalkerQueryRecord *walkers, PharaohCrtRandom *random)
{
    pharaoh_sphinx_animate_work_spots(registry->sphinx, scripts,
        script_count, walkers, random);
    pharaoh_obelisk_animate_work_spots(registry, scripts, script_count,
        walkers, random);
    pharaoh_sun_temple_animate_work_spots(registry->sun_temple, scripts,
        script_count, walkers, random);
    pharaoh_caesareum_animate_work_spots(registry->caesareum, scripts,
        script_count, walkers, random);
    pharaoh_royal_tomb_animate_work_spots(registry->royal_tomb, scripts,
        script_count, walkers, random);
    pharaoh_library_animate_work_spots(registry->library, scripts,
        script_count, walkers, random);
    pharaoh_abu_simbel_animate_work_spots(registry->abu_simbel, scripts,
        script_count, walkers, random);
    pharaoh_lighthouse_animate_work_spots(registry->lighthouse, scripts,
        script_count, walkers, random);
}
