#include "pharaoh/runtime/walker_action_profile.h"

#include <stddef.h>
#include <string.h>

_Static_assert(sizeof(PharaohWalkerActionProfileEntry) == 0x20,
               "native walker profile stride");
_Static_assert(offsetof(PharaohWalkerActionProfileEntry, total_seconds) == 0x10,
               "native walker profile total offset");
_Static_assert(offsetof(PharaohWalkerActionProfileEntry, maximum_seconds) == 0x18,
               "native walker profile maximum offset");

static void update_high_resolution(
    PharaohWalkerActionProfileEntry *entry,
    int32_t counter_delta,
    uint32_t frequency)
{
#if defined(_MSC_VER) && defined(_M_IX86)
    uint64_t frequency64 = frequency;
    __asm {
        fild dword ptr counter_delta
        fild qword ptr frequency64
        fdivp st(1), st(0)
        fld st(0)
        mov ecx, entry
        fadd qword ptr [ecx+16]
        fstp qword ptr [ecx+16]
        fcom qword ptr [ecx+24]
        fnstsw ax
        test ah, 41h
        jnz keep_maximum
        mov ecx, entry
        fstp qword ptr [ecx+24]
        jmp timing_done
keep_maximum:
        fstp st(0)
timing_done:
    }
#else
    const double seconds = (double)counter_delta / (double)frequency;
    entry->total_seconds += seconds;
    if (seconds > entry->maximum_seconds) entry->maximum_seconds = seconds;
#endif
}

void pharaoh_walker_action_profile_bind_cells(
    PharaohWalkerActionProfileState *state,
    PharaohWalkerActionProfileCells *cells)
{
    state->active_index = &cells->active_index;
    state->start_tick = &cells->start_tick;
    state->end_tick = &cells->end_tick;
    state->high_resolution_available = &cells->high_resolution_available;
    state->high_resolution_frequency = &cells->high_resolution_frequency;
    state->start_counter = &cells->start_counter;
    state->end_counter = &cells->end_counter;
}

/* Complete typed translation of Pharaoh.exe 0x00489A50. */
void pharaoh_walker_action_profile_begin(
    PharaohWalkerActionProfileState *state, uint32_t profile_index)
{
    *state->active_index = profile_index;
    *state->start_tick = state->get_tick_count(state->clock_user_data);
    if (*state->high_resolution_available != 0)
        (void)state->query_counter(state->clock_user_data, state->start_counter);
}

void pharaoh_walker_action_profile_end(
    PharaohWalkerActionProfileState *state)
{
    PharaohWalkerActionProfileEntry *entry;
    uint32_t elapsed;

    if (*state->high_resolution_available != 0)
        (void)state->query_counter(state->clock_user_data, state->end_counter);

    *state->end_tick = state->get_tick_count(state->clock_user_data);
    elapsed = *state->end_tick - *state->start_tick;
    entry = &state->entries[*state->active_index];
    entry->calls += 1u;
    entry->total_ticks += elapsed;
    if ((int32_t)elapsed > (int32_t)entry->maximum_ticks) {
        entry->maximum_ticks = elapsed;
    }

    if (*state->high_resolution_available != 0) {
        /* Only the low DWORDs of the counters and the frequency are read. */
        const int32_t counter_delta =
            (int32_t)((uint32_t)*state->end_counter -
                      (uint32_t)*state->start_counter);
        update_high_resolution(entry, counter_delta,
                               (uint32_t)*state->high_resolution_frequency);
    }
}

/* Complete typed translation of Pharaoh.exe 0x00489B40. */
void pharaoh_walker_action_profile_initialize(
    PharaohWalkerActionProfileState *state,
    PharaohProfileQueryCounter query_frequency)
{
    /* Native QPF writes the persistent QWORD cell; a failing endpoint may
       leave it untouched. Only the low DWORD is consumed by the timer code. */
    *state->high_resolution_available =
        query_frequency(state->clock_user_data,
                        state->high_resolution_frequency) != 0;
    memset(state->entries, 0, PHARAOH_WALKER_ACTION_PROFILE_COUNT *
        sizeof(*state->entries));
}
