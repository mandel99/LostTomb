#include "runtime/WalkerActionProfile.h"

#include <stddef.h>
#include <string.h>

_Static_assert(sizeof(WalkerActionProfileEntry) == 0x20,
               "native walker profile stride");
_Static_assert(offsetof(WalkerActionProfileEntry, totalSeconds) == 0x10,
               "native walker profile total offset");
_Static_assert(offsetof(WalkerActionProfileEntry, maximumSeconds) == 0x18,
               "native walker profile maximum offset");

static void UpdateHighResolution(
    WalkerActionProfileEntry *entry,
    int32_t counterDelta,
    uint32_t frequency)
{
#if defined(_MSC_VER) && defined(_M_IX86)
    uint64_t frequency64 = frequency;
    __asm {
        fild dword ptr counterDelta
        fild qword ptr frequency64
        fdivp st(1), st(0)
        fld st(0)
        mov ecx, entry
        fadd qword ptr [ecx+16]
        fstp qword ptr [ecx+16]
        fcom qword ptr [ecx+24]
        fnstsw ax
        test ah, 41h
        jnz keepMaximum
        mov ecx, entry
        fstp qword ptr [ecx+24]
        jmp timingDone
keepMaximum:
        fstp st(0)
timingDone:
    }
#else
    const double seconds = (double)counterDelta / (double)frequency;
    entry->totalSeconds += seconds;
    if (seconds > entry->maximumSeconds) entry->maximumSeconds = seconds;
#endif
}

void WalkerActionProfileBindCells(
    WalkerActionProfileState *state,
    WalkerActionProfileCells *cells)
{
    state->activeIndex = &cells->activeIndex;
    state->startTick = &cells->startTick;
    state->endTick = &cells->endTick;
    state->highResolutionAvailable = &cells->highResolutionAvailable;
    state->highResolutionFrequency = &cells->highResolutionFrequency;
    state->startCounter = &cells->startCounter;
    state->endCounter = &cells->endCounter;
}

/* Complete typed translation of Pharaoh.exe 0x00489A50. */
void WalkerActionProfileBegin(
    WalkerActionProfileState *state, uint32_t profileIndex)
{
    *state->activeIndex = profileIndex;
    *state->startTick = state->getTickCount(state->clockUserData);
    if (*state->highResolutionAvailable != 0)
        (void)state->queryCounter(state->clockUserData, state->startCounter);
}

void WalkerActionProfileEnd(
    WalkerActionProfileState *state)
{
    WalkerActionProfileEntry *entry;
    uint32_t elapsed;

    if (*state->highResolutionAvailable != 0)
        (void)state->queryCounter(state->clockUserData, state->endCounter);

    *state->endTick = state->getTickCount(state->clockUserData);
    elapsed = *state->endTick - *state->startTick;
    entry = &state->entries[*state->activeIndex];
    entry->calls += 1u;
    entry->totalTicks += elapsed;
    if ((int32_t)elapsed > (int32_t)entry->maximumTicks) {
        entry->maximumTicks = elapsed;
    }

    if (*state->highResolutionAvailable != 0) {
        /* Only the low DWORDs of the counters and the frequency are read. */
        const int32_t counterDelta =
            (int32_t)((uint32_t)*state->endCounter -
                      (uint32_t)*state->startCounter);
        UpdateHighResolution(entry, counterDelta,
                               (uint32_t)*state->highResolutionFrequency);
    }
}

/* Complete typed translation of Pharaoh.exe 0x00489B40. */
void WalkerActionProfileInitialize(
    WalkerActionProfileState *state,
    ProfileQueryCounter queryFrequency)
{
    /* Native QPF writes the persistent QWORD cell; a failing endpoint may
       leave it untouched. Only the low DWORD is consumed by the timer code. */
    *state->highResolutionAvailable =
        queryFrequency(state->clockUserData,
                        state->highResolutionFrequency) != 0;
    memset(state->entries, 0, WalkerActionProfileCount *
        sizeof(*state->entries));
}
