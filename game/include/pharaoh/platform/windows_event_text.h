#ifndef PHARAOH_PLATFORM_WINDOWS_EVENT_TEXT_H
#define PHARAOH_PLATFORM_WINDOWS_EVENT_TEXT_H

#include <stdint.h>

#include "pharaoh/runtime/quoted_settings_live.h"
#include "pharaoh/runtime/text_loading.h"
#include "pharaoh/ui/token_expansion.h"

struct PharaohWindowsStartupHost;
struct PharaohSavedSceneStorage;
struct PharaohCityMessageScenarioReset;
struct PharaohBuildingInfoInitReports;
struct PharaohInfoMonumentTextResources;
struct PharaohMonumentNameContext;

/* The request-phrase formatter 0x00448330 and its static operands.
   - Phrase table 0x00784F20: the CRT initializer 0x004482F0 builds it once
     with 0x004CBA60 from "EVENTMSG.TXT" (0x005D9A2C) and the 601 keys
     0x005D3010. The host builds it on first use, from the same file.
   - Token rows 0x005D2EC8: 26 {id, name, resolver} rows, resolvers
     0x00447800..0x00448270.
   The message tokens read the shown message 0x00E951E4 and the scenario
   cells 0x00784F0C, 0x00784F08, 0x007848FC, 0x00EA5CBC and 0x0077DE00. */
typedef struct PharaohWindowsEventText PharaohWindowsEventText;

/* Binds the single formatter to the live host and mission. Returns NULL
   while EVENTMSG.TXT cannot be read or the scene is unbound. */
PharaohWindowsEventText *pharaoh_windows_event_text_bind(
    struct PharaohWindowsStartupHost *host,
    const struct PharaohSavedSceneStorage *saved,
    const struct PharaohCityMessageScenarioReset *records);
/* The cells the monument tokens 0x00447C20..0x00448270 read: the info
   reports 0x00EADB38, the materials 0x00EADB30/34 the monument pages store,
   the shown building 0x00EADD6C and the name selections 0x00510DC0/0x00510F90
   (whose context also carries the buildings and the players). */
typedef struct PharaohWindowsEventMonumentCells {
    const struct PharaohBuildingInfoInitReports *reports;
    const struct PharaohInfoMonumentTextResources *text_resources;
    const int32_t *building_id;
    const struct PharaohMonumentNameContext *names;
} PharaohWindowsEventMonumentCells;
void pharaoh_windows_event_text_bind_monuments(PharaohWindowsEventText *text,
    const PharaohWindowsEventMonumentCells *cells);
/* 0x00448330 over the bound formatter. */
void pharaoh_windows_event_text_format(PharaohWindowsEventText *text,
    int32_t id, char *out, int32_t size);
/* The operands the message list 0x00447xxx caller passes itself. */
const PharaohTextPointerTable *pharaoh_windows_event_text_table(
    const PharaohWindowsEventText *text);
const PharaohTokenExpansionEntry *pharaoh_windows_event_text_tokens(void);
const PharaohTokenExpansionOperations *pharaoh_windows_event_text_operations(
    const PharaohWindowsEventText *text);

#endif
