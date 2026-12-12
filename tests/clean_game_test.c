#include "pharaoh/core/record_geometry.h"
#include "pharaoh/runtime/frame_gate.h"
#include "pharaoh/ui/view_invalidation.h"
#include "pharaoh/editor/modal_actions.h"
#include "pharaoh/editor/city_route_buttons.h"
#include "pharaoh/editor/monument_buttons.h"
#include "pharaoh/ui/victory_dialog.h"
#include "pharaoh/runtime/crt_numeric_bits.h"
#include "pharaoh/runtime/crt_unwind_state.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct FrameProbe {
    bool front_lost;
    bool back_lost;
    bool restore_ok;
    unsigned int front_checks;
    unsigned int back_checks;
    unsigned int restore_calls;
    unsigned int pause_calls;
    unsigned int dispatch_calls;
} FrameProbe;

/* The DirectDraw DDERR_SURFACELOST result the gate compares against. */
#define PROBE_SURFACE_LOST ((int32_t)0x887601C2u)

static FrameProbe *frame_probe;
static int probe_front_surface;
static int probe_back_surface;

static int32_t probe_surface_lost(void *surface)
{
    if (surface == &probe_front_surface) {
        ++frame_probe->front_checks;
        return frame_probe->front_lost ? PROBE_SURFACE_LOST : 0;
    }
    ++frame_probe->back_checks;
    return frame_probe->back_lost ? PROBE_SURFACE_LOST : 0;
}

static int32_t probe_restore(void *context)
{
    FrameProbe *probe = context;
    ++probe->restore_calls;
    return probe->restore_ok ? 1 : 0;
}

static void probe_pause(void *context)
{
    FrameProbe *probe = context;
    ++probe->pause_calls;
}

static void probe_dispatch(void *context)
{
    FrameProbe *probe = context;
    ++probe->dispatch_calls;
}

static PharaohFrameGateHooks probe_hooks(FrameProbe *probe)
{
    PharaohFrameGateHooks hooks;
    frame_probe = probe;
    hooks.context = probe;
    hooks.surface_is_lost = probe_surface_lost;
    hooks.restore_surfaces = probe_restore;
    hooks.pause_game = probe_pause;
    hooks.dispatch_frame = probe_dispatch;
    return hooks;
}

static void test_projection_copy(void)
{
    PharaohProjectionRecord source = {
        1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u, 9u, 10u, 11u, 12u, 13u
    };
    PharaohProjectionRecord destination = {0};

    pharaoh_projection_record_copy(&destination, &source);
    assert(destination.map_x == 1u);
    assert(destination.preserved_word_3 == 4u);
    assert(destination.reverse_sum_step == 9u);
    assert(destination.difference_scale == 13u);
}

static void test_projection_update(void)
{
    const PharaohProjectionSettings settings = {4u, 2u};
    PharaohProjectionRecord records[2] = {
        {.map_x = 10u, .map_y = 3u},
        {.map_x = 1u, .map_y = 2u}
    };

    pharaoh_projection_records_update(records, 2, &settings);
    assert(records[0].map_tile_offset == 694u);
    assert(records[0].difference_step == 21u);
    assert(records[0].sum_step == 39u);
    assert(records[0].reverse_difference_step == 0u - 21u);
    assert(records[0].reverse_sum_step == 0u - 39u);
    assert(records[0].sum_scale == 52u);
    assert(records[0].reverse_difference_scale == 0u - 28u);
    assert(records[0].reverse_sum_scale == 0u - 52u);
    assert(records[0].difference_scale == 28u);
    assert(records[1].map_tile_offset == 457u);

    records[0].map_tile_offset = 123u;
    pharaoh_projection_records_update(records, -1, &settings);
    assert(records[0].map_tile_offset == 123u);
}

static void test_frame_gate(void)
{
    unsigned int mask;

    /* Exhaust the six independent binary inputs of the reconstructed gate. */
    for (mask = 0u; mask < 64u; ++mask) {
        const bool have_front = (mask & 1u) != 0u;
        const bool have_back = (mask & 2u) != 0u;
        const bool front_lost = (mask & 4u) != 0u;
        const bool back_lost = (mask & 8u) != 0u;
        const bool restore_ok = (mask & 16u) != 0u;
        const bool quit = (mask & 32u) != 0u;
        const bool observed_front_loss = have_front && front_lost;
        const bool check_back = !observed_front_loss && have_back;
        const bool surface_lost = observed_front_loss || (check_back && back_lost);
        const bool restore_failed = surface_lost && !restore_ok;
        const bool expected_result = !restore_failed && !quit;
        void *const front = have_front ? (void *)&probe_front_surface : NULL;
        void *const back = have_back ? (void *)&probe_back_surface : NULL;
        const uint8_t quit_flag = quit ? 1u : 0u;
        const PharaohFrameGateState state = {&front, &back, &quit_flag};
        FrameProbe probe = {0};
        PharaohFrameGateHooks hooks;

        probe.front_lost = front_lost;
        probe.back_lost = back_lost;
        probe.restore_ok = restore_ok;
        hooks = probe_hooks(&probe);

        assert(pharaoh_frame_gate_run(&state, &hooks) == expected_result);
        assert(probe.front_checks == (have_front ? 1u : 0u));
        assert(probe.back_checks == (check_back ? 1u : 0u));
        assert(probe.restore_calls == (surface_lost ? 1u : 0u));
        assert(probe.pause_calls == (restore_failed ? 1u : 0u));
        assert(probe.dispatch_calls == (expected_result ? 1u : 0u));
    }
}

static void test_view_invalidation(void)
{
    PharaohViewState state = {0, PHARAOH_REDRAW_NONE};
    pharaoh_view_invalidate_if_editing(&state);
    assert(state.redraw_request == PHARAOH_REDRAW_NONE);

    state.redraw_request = (uint8_t)7;
    pharaoh_view_invalidate_if_editing(&state);
    assert(state.redraw_request == (uint8_t)7);

    state.layout_edit_active = 1;
    pharaoh_view_invalidate_if_editing(&state);
    assert(state.redraw_request == PHARAOH_REDRAW_ALL);
}

typedef struct CohortPaletteProbe {
    PharaohEditorModalState *state;
    uint32_t events[2];
    uint32_t count;
    uint32_t mutate;
} CohortPaletteProbe;

static void cohort_palette_first(void *user_data)
{
    CohortPaletteProbe *probe = user_data;
    assert(probe->count < 2);
    probe->events[probe->count++] = 0x10000u +
        (uint32_t)probe->state->palette * 256u + probe->state->flag_bca30c;
    if (probe->mutate) probe->state->palette = 0x7f;
}

static void cohort_palette_second(void *user_data)
{
    CohortPaletteProbe *probe = user_data;
    assert(probe->count < 2);
    probe->events[probe->count++] = 0x20000u +
        (uint32_t)probe->state->palette * 256u + probe->state->flag_bca30c;
}

typedef struct CohortPermissionProbe {
    PharaohEditorCityRouteState *state;
    uint32_t result, city_after, get_city, get_kind, set_city, set_kind, value;
    uint32_t order, get_dirty, set_dirty;
} CohortPermissionProbe;

static int32_t cohort_permission_get(void *user_data, int32_t city, int32_t kind)
{
    CohortPermissionProbe *p = user_data;
    p->get_city = (uint32_t)city;
    p->get_kind = (uint32_t)kind;
    p->get_dirty = p->state->redraw_requested;
    p->order = (p->order << 4) | 1u;
    p->state->selected_city = (int32_t)p->city_after;
    p->state->button_parameter = (p->state->button_parameter + 1u) & 3u;
    return (int32_t)p->result;
}

static void cohort_permission_set(void *user_data, int32_t city,
    int32_t kind, int32_t value)
{
    CohortPermissionProbe *p = user_data;
    p->set_city = (uint32_t)city;
    p->set_kind = (uint32_t)kind;
    p->value = (uint32_t)value;
    p->set_dirty = p->state->redraw_requested;
    p->order = (p->order << 4) | 2u;
}

static uint32_t cohort_hash(uint32_t hash, uint32_t value)
{
    return (hash ^ value) * UINT32_C(16777619);
}

typedef struct CohortMonumentProbe {
    PharaohEditorMonumentState *state;
    uint32_t mutation, seed, pending_id, events, signature, items;
    int32_t count, x, y, slot;
} CohortMonumentProbe;

static void cohort_monument_mutate(CohortMonumentProbe *p, uint32_t flag)
{
    if (p->mutation & flag)
        p->state->button_parameter = (p->state->button_parameter + 1) % 3;
    if (p->mutation & 4u)
        for (int i = 0; i < 3; ++i)
            p->state->monument_definition_ids[i] =
                (int16_t)((p->state->monument_definition_ids[i] + 1) & 7);
}

static int32_t cohort_monument_goods(void *user_data, int32_t id)
{
    CohortMonumentProbe *p = user_data;
    p->pending_id = (uint32_t)id;
    p->events = cohort_hash(p->events, 1);
    p->events = cohort_hash(p->events, (uint32_t)id);
    p->events = cohort_hash(p->events, (uint32_t)p->state->button_parameter);
    cohort_monument_mutate(p, 1);
    return (int32_t)(((uint32_t)id + p->seed) % 3u == 0 ?
        UINT32_C(0xab000100) : UINT32_C(0xdead0001));
}

static int32_t cohort_monument_allowed(void *user_data, int32_t era,
    const PharaohEditorMonumentDefinition *definition)
{
    CohortMonumentProbe *p = user_data;
    const uint32_t values[] = {2, p->pending_id, (uint32_t)era,
        (uint32_t)definition->kind, (uint32_t)definition->subkind,
        (uint32_t)p->state->button_parameter};
    for (int i = 0; i < 6; ++i) p->events = cohort_hash(p->events, values[i]);
    cohort_monument_mutate(p, 2);
    return (int32_t)((p->pending_id + p->seed) % 4u == 1 ?
        UINT32_C(0x80000100) : UINT32_C(0xab000001));
}

static void cohort_monument_list(void *user_data, int32_t x, int32_t y,
    int32_t count, int32_t group, void *target,
    enum PharaohEditorListTargetWidth width, int32_t prepared,
    int32_t in_editor, int32_t rows)
{
    CohortMonumentProbe *p = user_data;
    p->x = x; p->y = y; p->count = count;
    p->slot = (int32_t)((int16_t *)target - p->state->monument_definition_ids);
    const uint32_t values[] = {(uint32_t)x, (uint32_t)y, (uint32_t)count,
        (uint32_t)group, (uint32_t)p->slot, (uint32_t)width,
        (uint32_t)prepared, (uint32_t)in_editor, (uint32_t)rows};
    p->signature = UINT32_C(2166136261);
    p->items = UINT32_C(2166136261);
    for (int i = 0; i < 9; ++i)
        p->signature = cohort_hash(p->signature, values[i]);
    for (int i = 0; i < count; ++i)
        p->items = cohort_hash(p->items, (uint32_t)p->state->select_items[i]);
}

/* Batch ABI adapter for the existing offline test executable. Native oracle
 * supplies cases; this adapter contains no expected behavior or replacement
 * implementation. No host game is launched. */
static int cohort100_probe(void)
{
    char line[256];
    while (fgets(line, sizeof(line), stdin)) {
        uint32_t p[8];
        char *cursor = line;
        for (int i = 0; i < 8; ++i) {
            char *end;
            p[i] = (uint32_t)strtoul(cursor, &end, 10);
            if (end == cursor) return 2;
            cursor = end;
        }
        if (p[0] <= 1) {
            PharaohEditorModalState state = {0};
            CohortPaletteProbe probe = {0};
            uint32_t result = 0;
            state.palette = (uint8_t)p[1];
            state.flag_bca30c = (uint8_t)p[2];
            state.redraw_requested = (uint8_t)p[3];
            state.user_data = &probe;
            state.refresh_486e70 = cohort_palette_first;
            state.refresh_4dea50 = cohort_palette_second;
            probe.state = &state;
            probe.mutate = p[4];
            if (p[0] == 0)
                result = pharaoh_editor_apply_palette(&state, (uint8_t)p[1]);
            else
                pharaoh_editor_cycle_palette(&state);
            printf("[%u,%u,%u,%u,%u,%u,%u,%u]\n", (unsigned)p[0],
                (unsigned)state.palette, (unsigned)state.flag_bca30c,
                (unsigned)state.redraw_requested, (unsigned)result,
                (unsigned)probe.count, (unsigned)probe.events[0],
                (unsigned)probe.events[1]);
        } else if (p[0] == 2) {
            PharaohEditorRoute routes[20] = {0};
            PharaohEditorCityRouteState state = {0};
            state.routes = routes;
            state.selected_route = (int32_t)p[1];
            state.empire_tool = (int32_t)p[4];
            state.current_screen = (uint8_t)p[5];
            state.redraw_requested = (uint8_t)p[6];
            if (p[1] >= 1 && p[1] < 20) {
                routes[p[1]].point_count = (uint8_t)p[2];
                routes[p[1]].enabled = (uint8_t)p[3];
                routes[p[1]].sample_count = (int32_t)p[7];
            }
            pharaoh_editor_route_selection_completed(&state);
            const PharaohEditorRoute *route = &routes[state.selected_route];
            printf("[%u,%u,%u,%u,%u,%u,%u,%u]\n", (unsigned)p[0],
                (unsigned)state.selected_route, (unsigned)state.empire_tool,
                (unsigned)state.current_screen, (unsigned)state.redraw_requested,
                (unsigned)route->point_count, (unsigned)route->enabled,
                (unsigned)route->sample_count);
        } else if (p[0] == 3) {
            PharaohEditorCityRouteState state = {0};
            state.button_parameter = p[1];
            state.empire_tool = (int32_t)p[2];
            for (uint32_t i = 0; i < 5; ++i)
                state.mode_images[i] = (int32_t)(p[3] + i * 256u);
            state.current_building_kind = (int32_t)p[4];
            state.selected_image = (int32_t)p[5];
            state.route_edit_active = (int32_t)p[6];
            state.redraw_requested = (uint8_t)p[7];
            pharaoh_editor_route_select_mode_image(&state);
            printf("[3,%u,%u,%u,%u,%u,0,0]\n",
                (unsigned)state.current_building_kind,
                (unsigned)state.selected_image, (unsigned)state.route_edit_active,
                (unsigned)state.redraw_requested, (unsigned)state.empire_tool);
        } else if (p[0] == 4) {
            PharaohEditorCityRouteState state = {0};
            CohortPermissionProbe probe = {0};
            int32_t kinds[4];
            for (uint32_t i = 0; i < 4; ++i) kinds[i] = (int32_t)(p[6] + i);
            state.permission_kinds = kinds;
            state.button_parameter = p[1];
            state.selected_city = (int32_t)p[3];
            state.redraw_requested = (uint8_t)p[5];
            state.permission_get = cohort_permission_get;
            state.permission_set = cohort_permission_set;
            state.user_data = &probe;
            probe.state = &state; probe.result = p[2]; probe.city_after = p[4];
            pharaoh_editor_route_cycle_permission(&state);
            printf("[4,%u,%u,%u,%u,%u,%u,%u]\n", (unsigned)probe.get_city,
                (unsigned)probe.get_kind, (unsigned)probe.set_city,
                (unsigned)probe.set_kind, (unsigned)probe.value,
                (unsigned)state.redraw_requested,
                (unsigned)((probe.order << 16) | (probe.get_dirty << 8) | probe.set_dirty));
        } else if (p[0] == 5) {
            static const PharaohEditorMonumentDefinition definitions[8] = {
                {0,0}, {1,0}, {1,1}, {2,1}, {2,4}, {2,5}, {2,6}, {1,2}
            };
            PharaohEditorMonumentState state = {0};
            PharaohEditorMonumentOperations ops = {0};
            CohortMonumentProbe probe = {0};
            int32_t items[8] = {0};
            int16_t definition_ids[3] = {0};
            uint8_t animation_set = (uint8_t)p[3];
            state.button_parameter = (int32_t)p[1];
            state.display_mode = (int32_t)p[2];
            state.animation_set = &animation_set;
            state.monument_definition_ids = definition_ids;
            state.definition_count = 8; state.definitions = definitions;
            for (uint32_t i = 0; i < 3; ++i)
                state.monument_definition_ids[i] = (int16_t)((p[6] + i) & 7u);
            state.select_items = items;
            probe.state = &state; probe.mutation = p[4]; probe.seed = p[5];
            probe.events = UINT32_C(2166136261);
            ops.user_data = &probe; ops.goods_available = cohort_monument_goods;
            ops.definition_allowed = cohort_monument_allowed;
            ops.open_list = cohort_monument_list;
            pharaoh_editor_select_monument(&state, &ops);
            printf("[5,%u,%u,%u,%u,%u,%u,%u]\n", (unsigned)probe.count,
                (unsigned)probe.x, (unsigned)probe.y, (unsigned)probe.slot,
                (unsigned)probe.signature, (unsigned)probe.items, (unsigned)probe.events);
        } else if (p[0] == 6) {
            const PharaohDefeatOptionState state = {
                (uint8_t)p[1], (uint8_t)p[2], (int32_t)p[3], (int32_t)p[4]
            };
            printf("[6,%u,0,0,0,0,0,0]\n", (unsigned)pharaoh_defeat_options(&state));
        } else if (p[0] == 7) {
            PharaohCrtNlgState state = {p[4], 0, 0, 0};
            const uint32_t result = pharaoh_crt_notify_frame_fast(&state,p[1],p[2],p[3]);
            printf("[7,%u,%u,%u,%u,%u,0,0]\n", (unsigned)result,
                (unsigned)state.reserved_00, (unsigned)state.destination,
                (unsigned)state.code, (unsigned)state.frame);
        } else if (p[0] == 8) {
            printf("[8,%u,0,0,0,0,0,0]\n",
                (unsigned)pharaoh_crt_default_x87_control_word(p[1]));
        } else if (p[0] == 9) {
            printf("[9,%u,0,0,0,0,0,0]\n",
                (unsigned)pharaoh_crt_double_exponent_class(p[1]));
        } else if (p[0] == 10) {
            printf("[10,%u,0,0,0,0,0,0]\n",
                (unsigned)pharaoh_crt_x87_status_word((int16_t)p[1]));
        } else if (p[0] == 11) {
            uint16_t updated = 0;
            const int32_t result = pharaoh_crt_update_x87_control_word(
                (int16_t)p[1],p[2],p[3],&updated);
            printf("[11,%u,%u,0,0,0,0,0]\n", (unsigned)result, (unsigned)updated);
        } else return 3;
    }
    return 0;
}

int main(int argc, char **argv)
{
    if (argc == 2 && strcmp(argv[1], "--cohort100") == 0)
        return cohort100_probe();
    test_projection_copy();
    test_projection_update();
    test_frame_gate();
    test_view_invalidation();
    return 0;
}
