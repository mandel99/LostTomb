#pragma once

#include <stdint.h>

#include "runtime/QuotedSettingsLive.h"
#include "runtime/TextLoading.h"
#include "ui/TokenExpansion.h"

struct WindowsStartupHost;
struct SavedSceneStorage;
struct CityMessageScenarioReset;
struct BuildingInfoInitReports;
struct InfoMonumentTextResources;
struct MonumentNameContext;

/* The request-phrase formatter 0x00448330 and its static operands.
   - Phrase table 0x00784F20: the CRT initializer 0x004482F0 builds it once
     with 0x004CBA60 from "EVENTMSG.TXT" (0x005D9A2C) and the 601 keys
     0x005D3010. The host builds it on first use, from the same file.
   - Token rows 0x005D2EC8: 26 {id, name, resolver} rows, resolvers
     0x00447800..0x00448270.
   The message tokens read the shown message 0x00E951E4 and the scenario
   cells 0x00784F0C, 0x00784F08, 0x007848FC, 0x00EA5CBC and 0x0077DE00. */
typedef struct WindowsEventText WindowsEventText;

/* Binds the single formatter to the live host and mission. Returns NULL
   while EVENTMSG.TXT cannot be read or the scene is unbound. */
WindowsEventText *WindowsEventTextBind(
    struct WindowsStartupHost *host,
    const struct SavedSceneStorage *saved,
    const struct CityMessageScenarioReset *records);
/* The cells the monument tokens 0x00447C20..0x00448270 read: the info
   reports 0x00EADB38, the materials 0x00EADB30/34 the monument pages store,
   the shown building 0x00EADD6C and the name selections 0x00510DC0/0x00510F90
   (whose context also carries the buildings and the players). */
typedef struct WindowsEventMonumentCells {
    const struct BuildingInfoInitReports *reports;
    const struct InfoMonumentTextResources *textResources;
    const int32_t *buildingId;
    const struct MonumentNameContext *names;
} WindowsEventMonumentCells;
void WindowsEventTextBindMonuments(WindowsEventText *text,
    const WindowsEventMonumentCells *cells);
/* 0x00448330 over the bound formatter. */
void WindowsEventTextFormat(WindowsEventText *text,
    int32_t id, char *out, int32_t size);
/* The operands the message list 0x00447xxx caller passes itself. */
const TextPointerTable *WindowsEventTextTable(
    const WindowsEventText *text);
const TokenExpansionEntry *WindowsEventTextTokens(void);
const TokenExpansionOperations *WindowsEventTextOperations(
    const WindowsEventText *text);
