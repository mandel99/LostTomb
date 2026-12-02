#ifndef PHARAOH_PLATFORM_WINDOWS_SIMULATION_H
#define PHARAOH_PLATFORM_WINDOWS_SIMULATION_H

#include <stdint.h>

#include "pharaoh/platform/windows_startup_host.h"
#include "pharaoh/scenario/mission_scene.h"
#include "pharaoh/platform/windows_city_messages.h"
#include "pharaoh/scenario/tutorial_complete.h"
#include "pharaoh/building/construction_commit.h"

/* Host binding of the city simulation tick (0x00451C50) and day tick
   (0x00452370) to a loaded mission scene. Saved globals are resolved into
   the scene's chunks; runtime-only globals are owned here. Steps whose clean
   owners are not bound yet are skipped and reported by the masks below. */
typedef struct PharaohWindowsSimulation PharaohWindowsSimulation;

PharaohWindowsSimulation *pharaoh_windows_simulation_create(PharaohWindowsStartupHost *host,
    PharaohMissionScene *scene);
/* Connect the city message channel (needs the mission media/directory
 * contexts); steps that post messages stay unbound until this succeeds. */
int32_t pharaoh_windows_simulation_bind_messages(PharaohWindowsSimulation *simulation,
    PharaohFileMediaRootContext *media, const PharaohFileDirectoryResetContext *directory,
    PharaohRichTextState *rich_text);
/* Farm growth (0x00488350) redraws farm tiles through the mission renderer. */
struct PharaohFarmTileDrawContext;
void pharaoh_windows_simulation_bind_farm_draw(PharaohWindowsSimulation *simulation,
    const struct PharaohFarmTileDrawContext *draw);
void pharaoh_windows_simulation_destroy(PharaohWindowsSimulation *simulation);

/* One native simulation tick 0x004D7090: random and animation counters, undo timer,
   city phase 0x00451C50 (the day tick after 50), floods, walkers and outcome. */
void pharaoh_windows_simulation_tick(PharaohWindowsSimulation *simulation);

/* Bit n set: PharaohTickStep / PharaohDayTickStep n was reached but is not
   bound to its clean owner yet. */
uint64_t pharaoh_windows_simulation_unbound_tick_steps(const PharaohWindowsSimulation *simulation);
uint64_t pharaoh_windows_simulation_unbound_day_steps(const PharaohWindowsSimulation *simulation);
/* Bit 0 armies, 1 gods, 2 god effect, 3 sound close, 4 invasion,
   5 walker action, 6 monument animation, 7 ratings, 8 autosave, 9 message,
   10 tutorial flag, 11 mission outcome, 12 earthquake, 13 farm warning:
   callbacks reached without a bound owner. */
uint32_t pharaoh_windows_simulation_unbound_callbacks(const PharaohWindowsSimulation *simulation);
/* Saved tick, day, month and year (0x0078D7CC/C4/C0/BC). */
void pharaoh_windows_simulation_date(const PharaohWindowsSimulation *simulation, int32_t out[4]);

/* Read-only owners shared with the city ingame dispatcher. NULL when there is no
   simulation; the message queue is NULL until pharaoh_windows_simulation_bind_messages
   succeeds. The tutorial completion context and the undo commit are initialized
   by the simulation's bind step, so they are non-NULL whenever a simulation exists. */
const PharaohTutorialCompletionContext *pharaoh_windows_simulation_tutorial_completion(
    const PharaohWindowsSimulation *simulation);
const PharaohCityMessageQueueContext *pharaoh_windows_simulation_message_queue(
    const PharaohWindowsSimulation *simulation);
PharaohWindowsCityMessages *pharaoh_windows_simulation_city_messages(
    PharaohWindowsSimulation *simulation);
const PharaohConstructionCommitContext *pharaoh_windows_simulation_undo_commit(
    const PharaohWindowsSimulation *simulation);

#endif
