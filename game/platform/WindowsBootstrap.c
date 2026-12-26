#define WIN32_LEAN_AND_MEAN
#include "platform/WindowsMissionRuntime.h"
#include "core/OriginalBugFixes.h"
#include "ui/WindowIds.h"
#include <share.h>
#include <stdio.h>
#include <windows.h>
#include "platform/WindowsStartupHost.h"
#include "platform/WindowsStartupDispatch.h"
#include "platform/WindowsGameInput.h"
#include "platform/WindowsFrameGate.h"
#include "runtime/ApplicationMessageLoop.h"
#include "runtime/ApplicationWindowMessages.h"
#include "runtime/StatusLogFormat.h"
#include "runtime/CursorSelection.h"
#include "runtime/GameFrameLive.h"
#include "platform/WindowsCheats.h"
#include "platform/WindowsCityKeys.h"
#include "platform/WindowsDisplayMode.h"
#include "platform/WindowsCityConstruction.h"
#include "runtime/CityView.h"
#include "scenario/MissionScene.h"
#include "scenario/SavedSceneNative.h"
#include "walker/RecordQueries.h"

#include <stdlib.h>
#include <string.h>
#include "walker/WalkerStateIds.h"
#include "building/BuildingRecord.h"
#include "building/BuildingStateIds.h"
#include "platform/WindowsNativeCells.h"

static WindowsStartupHost startupHost;
static WindowsStartupDispatch startupDispatch;
static int32_t dispatcherBound;
/* The frame gate hooks of the message loop, for the 0x004CFFE0 restore of
   the WM_ACTIVATEAPP arm. */
static const FrameGateHooks *activeFrameGateHooks;
static int32_t diagnosticCaptureCountdown;
static char diagnosticCapturePath[MAX_PATH];
/* Frames between the game start and the diagnostic capture (default 30).
   LOSTTOMB_DIAGNOSTIC_CAPTURE_DELAY lets scripted input run later. */
static int32_t DiagnosticCaptureDelay(void)
{
    char text[32];
    const DWORD n=GetEnvironmentVariableA("LOSTTOMB_DIAGNOSTIC_CAPTURE_DELAY",text,sizeof(text));
    if(n==0||n>=sizeof(text)) return 30;
    const long value=strtol(text,NULL,10);
    return value>0?(int32_t)value:30;
}
static int32_t diagnosticGameNavigation;
static int32_t diagnosticCheatTyped;
static int32_t diagnosticCheatPrompt;
static int32_t diagnosticGameFrames;
static int32_t diagnosticPeriodPath;
static uint8_t diagnosticPreviousWindow=255;

static void *SetGameCursor(void *context, void *cursor)
{
    (void)context;
    return SetCursor((HCURSOR)cursor);
}

static void ReportPaused(void *userData)
{
    WindowsStartupHost *const host = userData;
    StatusLogFormat("OK: Application paused", NULL, 0,
        &host->logFormatState, &host->logFormatOperations);
}

/* The cursor selection of the native frame 0x004D6B60, run after every
   frame: clear land with the clear-land tool (9) in the city, the bow
   for a fort's legion. The host loads no legion, transport or warship
   selection yet (0x00BCB9C0, 0x00D05700/04/08/0C), so those command windows
   keep the default cursor. */
/* Diagnostic: LOSTTOMB_DIAGNOSTIC_CURSOR_TOOL sets the construction tool once
   the city shows, and each cursor change is logged with its cursor index.
   "A,FRAME,B[,FRAME,C...]" switches tools on those frames of the scripted
   diagnostic mouse (up to four switches, one placement each). */
static int32_t diagnosticCursorTool = -2;
static int32_t diagnosticNextTools[4], diagnosticNextFrames[4], diagnosticSwitches,
    diagnosticSwitched;
static void *diagnosticCursor;
static void DiagnoseFrameCursor(const WindowsStartupDispatch *dispatch)
{
    ApplicationWindowState *const state =
        &startupHost.windowStartup.window;
    if (diagnosticCursorTool == -2) {
        char text[64];
        const DWORD n = GetEnvironmentVariableA(
            "LOSTTOMB_DIAGNOSTIC_CURSOR_TOOL", text, sizeof(text));
        char *next = text;
        diagnosticCursorTool = n > 0 && n < sizeof(text) ?
            (int32_t)strtol(text, &next, 10) : -1;
        while (diagnosticCursorTool >= 0 && *next == ',' && diagnosticSwitches < 4) {
            diagnosticNextFrames[diagnosticSwitches] = (int32_t)strtol(next + 1, &next, 10);
            if (*next != ',') break;
            diagnosticNextTools[diagnosticSwitches++] = (int32_t)strtol(next + 1, &next, 10);
        }
    }
    if (diagnosticCursorTool < 0) return;
    if (dispatch->refresh.currentWindowId == WindowCity) {
        int32_t *const tool =
            WindowsMissionRuntimeToolCell(dispatch->missionRuntime);
        if (tool != NULL && diagnosticCursorTool < 0x10000) {
            *tool = diagnosticCursorTool;
            diagnosticCursorTool |= 0x10000;
        }
        if (tool != NULL && diagnosticSwitched < diagnosticSwitches &&
                WindowsGameInputDiagnosticMouseFrame() >=
                (uint32_t)diagnosticNextFrames[diagnosticSwitched])
            *tool = diagnosticNextTools[diagnosticSwitched++];
    }
    if (state->currentCursor != diagnosticCursor) {
        int32_t index;
        diagnosticCursor = state->currentCursor;
        for (index = 0; index < ApplicationWindowCursorCount &&
             state->cursors[index] != diagnosticCursor; ++index) {}
        /* The log prints value - 1: 0xWWII is window WW, cursor II. */
        StatusLogFormat("OK: Cursor ", "window/index",
            (index | (int32_t)dispatch->refresh.currentWindowId << 8) + 1,
            &startupHost.logFormatState, &startupHost.logFormatOperations);
    }
}

static void SelectFrameCursor(const WindowsStartupDispatch *dispatch)
{
    static const int32_t noTool = 0;
    const CursorSelectionOperations cursorOperations = {
        NULL, SetGameCursor };
    const uint8_t window = dispatch->refresh.currentWindowId;
    const int32_t *const tool =
        WindowsMissionRuntimeToolCell(dispatch->missionRuntime);
    GameFrameLiveState frame;

    memset(&frame, 0, sizeof(frame));
    /* The command windows read the unit cells; without them the default. */
    if ((window == WindowLegionCommand || window == WindowTransportCommand ||
            window == WindowWarshipCommand) &&
            !WindowsCityKeysFrameCursor(&frame,
                WindowsMissionRuntimeMouseTile(dispatch->missionRuntime, 0),
                WindowsMissionRuntimeMouseTile(dispatch->missionRuntime, 1))) {
        CursorSelect(&startupHost.windowStartup.window,
            &cursorOperations, CursorSelectorSlot00);
        return;
    }
    frame.windowId = &window;
    frame.editorTool = tool != NULL ? tool : &noTool;
    frame.window = &startupHost.windowStartup.window;
    frame.cursorOperations = &cursorOperations;
    GameFrameUpdateCursor(&frame);
}

/* Diagnostic: LOSTTOMB_DIAGNOSTIC_CONTROL=path keeps the game running and
   reads new lines of that file every frame, one command at a time:
     mouse X Y B    scripted cursor in logical pixels, buttons bit0 left, bit1 right
     tool N         construction tool cell (city only)
     key VK         WM_KEYDOWN + WM_KEYUP of that virtual key
     char TEXT      WM_CHAR for each character of TEXT
     window N       open window N with a redraw
     wait N         N frames before the next command
     capture PATH   frame capture (BMP)
     state PATH     JSON: window, tool, frames
     walkers PATH   one line per live walker: id type action x y screenX screenY
     poke A [V]     log (or set) one native DWORD of the loaded scene
     dump A N PATH  write N bytes of the loaded scene's native memory at A
     quit           close the game
   After each command, path.ack holds the number of commands done. */
static char controlPath[MAX_PATH];
static long controlOffset;
static uint32_t controlDone, controlWait, controlAcked;
static int32_t controlLoaded;

static void ControlAck(void)
{
    char path[MAX_PATH + 8];
    FILE *out;
    (void)snprintf(path, sizeof(path), "%s.ack", controlPath);
    /* The controller may be reading the file: share it, and retry from the
       next frame when it could not be written. */
    out = _fsopen(path, "wb", _SH_DENYNO);
    if (out != NULL) {
        fprintf(out, "%u\n", (unsigned)controlDone);
        if (fclose(out) == 0) controlAcked = controlDone;
    }
}

static void ControlCommand(WindowsStartupDispatch *dispatch, char *line)
{
    HWND window = (HWND)startupHost.windowStartup.window.window;
    char *arg = line;
    char logLine[MAX_PATH + 48];
    while (*arg != '\0' && *arg != ' ') ++arg;
    if (*arg == ' ') *arg++ = '\0';
    if (strcmp(line, "mouse") == 0) {
        char *next = arg;
        const long x = strtol(next, &next, 0), y = strtol(next, &next, 0);
        WindowsGameInputDiagnosticMouseSet((int32_t)x, (int32_t)y,
            (uint8_t)strtoul(next, NULL, 0));
    } else if (strcmp(line, "tool") == 0) {
        int32_t *const tool = dispatch->refresh.currentWindowId == WindowCity ?
            WindowsMissionRuntimeToolCell(dispatch->missionRuntime) : NULL;
        if (tool != NULL) *tool = (int32_t)strtol(arg, NULL, 0);
    } else if (strcmp(line, "key") == 0) {
        const WPARAM key = (WPARAM)strtoul(arg, NULL, 0);
        (void)PostMessageA(window, WM_KEYDOWN, key, 0);
        (void)PostMessageA(window, WM_KEYUP, key, 0);
    } else if (strcmp(line, "char") == 0) {
        for (; *arg != '\0'; ++arg) (void)PostMessageA(window, WM_CHAR, (WPARAM)(uint8_t)*arg, 0);
    } else if (strcmp(line, "poke") == 0) {
        /* "poke ADDRESS [VALUE]": one native DWORD of the loaded scene;
           without a value it only logs the current one. */
        const MissionScene *const scene =
            WindowsMissionRuntimeScene(dispatch->missionRuntime);
        char *next = arg, *end;
        const uint32_t address = (uint32_t)strtoul(next, &next, 0);
        const int32_t value = (int32_t)strtol(next, &end, 0);
        int32_t *const cell = scene != NULL ? SavedSceneNativeAddress(
            MissionSceneStorage(scene), address, 4) : NULL;
        if (cell != NULL && end != next) *cell = value;
        (void)snprintf(logLine, sizeof(logLine), "LostTomb: poke %08x %s %d\n",
            (unsigned)address, cell != NULL ? "value" : "unmapped",
            cell != NULL ? (int)*cell : 0);
        WindowsDiagnosticLog(logLine);
    } else if (strcmp(line, "foods") == 0) {
        /* "foods": log the scene's available food list 0x00F53DD8/0x00F53DDC. */
        const MissionScene *const scene =
            WindowsMissionRuntimeScene(dispatch->missionRuntime);
        int used = snprintf(logLine, sizeof(logLine), "LostTomb: foods");
        if (scene != NULL) {
            const int32_t count = *MissionSceneFoodCount(scene);
            const int32_t *const ids = MissionSceneFoodIds(scene);
            used += snprintf(logLine + used, sizeof(logLine) - (size_t)used, " count %d:", (int)count);
            for (int32_t i = 0; i < count && i < 36 && used > 0 && (size_t)used < sizeof(logLine) - 8; ++i)
                used += snprintf(logLine + used, sizeof(logLine) - (size_t)used, " %d", (int)ids[i]);
        }
        if (used > 0 && (size_t)used < sizeof(logLine) - 1) { logLine[used] = 10; logLine[used + 1] = 0; }
        WindowsDiagnosticLog(logLine);
    } else if (strcmp(line, "dump") == 0) {
        /* "dump ADDRESS SIZE PATH": write SIZE bytes of the loaded scene's
           native memory at ADDRESS to PATH (diagnostics only). */
        const MissionScene *const scene =
            WindowsMissionRuntimeScene(dispatch->missionRuntime);
        char *next = arg;
        const uint32_t address = (uint32_t)strtoul(next, &next, 0);
        const uint32_t size = (uint32_t)strtoul(next, &next, 0);
        while (*next == ' ') ++next;
        const void *const block = scene != NULL && size != 0 ? SavedSceneNativeAddress(
            MissionSceneStorage(scene), address, size) : NULL;
        FILE *out = NULL;
        if (block != NULL && fopen_s(&out, next, "wb") == 0 && out != NULL) {
            (void)fwrite(block, 1, size, out);
            (void)fclose(out);
        }
        (void)snprintf(logLine, sizeof(logLine), "LostTomb: dump %08x %u %s\n",
            (unsigned)address, (unsigned)size, block != NULL ? "written" : "unmapped");
        WindowsDiagnosticLog(logLine);
    } else if (strcmp(line, "cheat") == 0) {
        /* The prompt action 0x0041D3D0; the frame loop then types
           LOSTTOMB_DIAGNOSTIC_CHEAT_TEXT one character a frame. */
        if (dispatch->refresh.currentWindowId == WindowCity) {
            /* -1: the prompt's first frame activates field 7 first. */
            diagnosticCheatPrompt = 1;
            diagnosticCheatTyped = -1;
            WindowsCheatsOpen(&startupHost,
                &dispatch->refresh.currentWindowId);
        }
    } else if (strcmp(line, "tooltips") == 0) {
        /* "tooltips N": the mouse help mode 0x00E38EAC (diagnostics only). */
        startupHost.settings.tooltips = (int32_t)strtol(arg, NULL, 0);
    } else if (strcmp(line, "filter") == 0) {
        /* "filter N": the message filter 0x00E38EF0 (diagnostics only). */
        startupHost.settings.messageFilter = (uint32_t)strtoul(arg, NULL, 0);
    } else if (strcmp(line, "flood") == 0) {
        /* "flood": log flood state, floodplain and quality 0x004BD590. */
        int32_t flood[3];
        WindowsMissionRuntimeDiagnosticFlood(dispatch->missionRuntime, flood);
        (void)snprintf(logLine, sizeof(logLine), "LostTomb: flood state %d floodplain %d quality %d\n",
            (int)flood[0], (int)flood[1], (int)flood[2]);
        WindowsDiagnosticLog(logLine);
    } else if (strcmp(line, "message") == 0) {
        /* "message N [A0 A1 POPUP]": CityMessagePost 0x004E0CF0 (diagnostics). */
        char *next = arg;
        const int32_t message = (int32_t)strtol(next, &next, 0);
        const uint32_t a0 = (uint32_t)strtoul(next, &next, 0);
        const uint32_t a1 = (uint32_t)strtoul(next, &next, 0);
        const uint8_t popup = (uint8_t)strtoul(next, NULL, 0);
        (void)WindowsMissionRuntimeDiagnosticMessage(dispatch->missionRuntime,
            message, a0, a1, popup);
        /* As after the simulation ticks: the dialog wrote the host window. */
        if (startupHost.currentWindowId != dispatch->refresh.currentWindowId)
            dispatch->refresh.currentWindowId = startupHost.currentWindowId;
    } else if (strcmp(line, "window") == 0) {
        /* "window N": open window N with a redraw (diagnostics only; the
           end pictures 0x37..0x3A have no native entry). */
        dispatch->refresh.currentWindowId = (uint8_t)strtoul(arg, NULL, 0);
        startupHost.currentWindowId = dispatch->refresh.currentWindowId;
        startupHost.graphics.redrawRequested = 1;
    } else if (strcmp(line, "wait") == 0) {
        controlWait = (uint32_t)strtoul(arg, NULL, 0);
    } else if (strcmp(line, "capture") == 0) {
        (void)WindowsStartupHostCaptureFrame(&startupHost, arg);
    } else if (strcmp(line, "state") == 0) {
        FILE *out;
        if (fopen_s(&out, arg, "wb") != 0) out = NULL;
        const int32_t *const tool =
            WindowsMissionRuntimeToolCell(dispatch->missionRuntime);
        if (out != NULL) {
            const MissionScene *const scene = dispatch->missionRuntime != NULL ?
                WindowsMissionRuntimeScene(dispatch->missionRuntime) : NULL;
            const CityViewState *const view = scene != NULL ?
                MissionSceneView(scene)->state : NULL;
            fprintf(out, "{\"window\":%u,\"tool\":%d,\"camera_x\":%d,\"camera_y\":%d,\"city_frames\":%u,\"input_frames\":%u,\"host_window\":%u}\n",
                (unsigned)dispatch->refresh.currentWindowId, tool != NULL ? (int)*tool : -1,
                view != NULL ? (int)*view->cameraX : -1, view != NULL ? (int)*view->cameraY : -1,
                (unsigned)diagnosticGameFrames,
                (unsigned)WindowsGameInputDiagnosticMouseFrame(),
                (unsigned)startupHost.currentWindowId);
            fclose(out);
        }
    } else if (strcmp(line, "walkers") == 0) {
        FILE *out;
        const MissionScene *const scene = dispatch->missionRuntime != NULL ?
            WindowsMissionRuntimeScene(dispatch->missionRuntime) : NULL;
        if (scene != NULL && fopen_s(&out, arg, "wb") == 0 && out != NULL) {
            const WalkerRecord *const walkers =
                MissionSceneStorage(scene)->view.walkers;
            const CityViewContext *const view = MissionSceneView(scene);
            for (int32_t id = 1; walkers != NULL && id < WalkerRecordCount; ++id) {
                int32_t px = 0, py = 0;
                if (walkers[id].state != WalkerStateAlive) continue;
                CityViewTileToPixel(view->state, view->projection, view->mapBounds,
                    walkers[id].x, walkers[id].y, &px, &py);
                fprintf(out, "%d %u %u %d %d %d %d\n", (int)id, (unsigned)walkers[id].type,
                    (unsigned)walkers[id].actionState, (int)walkers[id].x, (int)walkers[id].y,
                    (int)px, (int)py);
            }
            fclose(out);
        }
    } else if (strcmp(line, "buildings") == 0) {
        /* "buildings PATH": one line per building in use:
           id type size x y screenX screenY (diagnostics only). */
        FILE *out;
        const MissionScene *const scene = dispatch->missionRuntime != NULL ?
            WindowsMissionRuntimeScene(dispatch->missionRuntime) : NULL;
        if (scene != NULL && fopen_s(&out, arg, "wb") == 0 && out != NULL) {
            const BuildingRecord *const buildings =
                MissionSceneStorage(scene)->view.buildings;
            const CityViewContext *const view = MissionSceneView(scene);
            for (int32_t id = 1; buildings != NULL && id < BuildingRecordCount; ++id) {
                int32_t px = 0, py = 0;
                if (buildings[id].state != BuildingStateInUse) continue;
                CityViewTileToPixel(view->state, view->projection, view->mapBounds,
                    buildings[id].x, buildings[id].y, &px, &py);
                fprintf(out, "%d %d %u %d %d %d %d\n", (int)id, (int)buildings[id].buildingType,
                    (unsigned)buildings[id].size, (int)buildings[id].x, (int)buildings[id].y,
                    (int)px, (int)py);
            }
            fclose(out);
        }
    } else if (strcmp(line, "cells") == 0) {
        /* "cells IN|OUT": host bytes at the native ranges listed in IN. */
        char *out = strchr(arg, '|');
        if (out != NULL) {
            *out++ = 0;
            (void)snprintf(logLine, sizeof(logLine), "LostTomb: cells %d\n",
                (int)WindowsNativeCellsDump(arg, out));
            WindowsDiagnosticLog(logLine);
            out[-1] = '|';
        }
    } else if (strcmp(line, "cellhash") == 0) {
        /* "cellhash IN|OUT": FNV-1a hashes of the native ranges in IN. */
        char *out = strchr(arg, '|');
        if (out != NULL) {
            *out++ = 0;
            (void)snprintf(logLine, sizeof(logLine), "LostTomb: cellhash %d\n",
                (int)WindowsNativeCellsHash(arg, out));
            WindowsDiagnosticLog(logLine);
            out[-1] = '|';
        }
    } else if (strcmp(line, "buildmenu") == 0) {
        WindowsMissionRuntimeDiagnosticBuildMenu(dispatch->missionRuntime);
        WindowsDiagnosticLog("LostTomb: buildmenu\n");
    } else if (strcmp(line, "dispatch") == 0) {
        /* "dispatch EVENT": send request EVENT's goods (0x0044C1A0). */
        const int done = WindowsMissionRuntimeDiagnosticDispatch(
            dispatch->missionRuntime, (int32_t)strtol(arg, NULL, 0));
        (void)snprintf(logLine, sizeof(logLine), "LostTomb: dispatch %s %s\n",
            arg, done ? "ok" : "unbound");
        WindowsDiagnosticLog(logLine);
    } else if (strcmp(line, "pokebytes") == 0) {
        /* "pokebytes ADDR HEX": write bytes into the cell or saved chunk that
           holds the native range (diagnostics only). */
        char *hex = strchr(arg, ' ');
        uint8_t bytes[512];
        uint32_t count = 0;
        if (hex != NULL) {
            const uint32_t address = (uint32_t)strtoul(arg, NULL, 16);
            for (++hex; hex[0] != 0 && hex[1] != 0 && count < sizeof bytes; hex += 2) {
                const char pair[3] = {hex[0], hex[1], 0};
                bytes[count++] = (uint8_t)strtoul(pair, NULL, 16);
            }
            void *const target = WindowsNativeCellResolve(address, count);
            if (target != NULL && count != 0) memcpy(target, bytes, count);
            (void)snprintf(logLine, sizeof(logLine), "LostTomb: pokebytes 0x%08X %u %s\n",
                address, (unsigned)count, target != NULL ? "ok" : "unresolved");
            WindowsDiagnosticLog(logLine);
        }
    } else if (strcmp(line, "tick") == 0) {
        /* "tick N": N simulation ticks 0x004D7090 (diagnostics only). */
        const int32_t done = WindowsMissionRuntimeDiagnosticTicks(
            dispatch->missionRuntime, (int32_t)strtol(arg, NULL, 0));
        (void)snprintf(logLine, sizeof(logLine), "LostTomb: ticks %d\n", (int)done);
        WindowsDiagnosticLog(logLine);
        if (startupHost.currentWindowId != dispatch->refresh.currentWindowId)
            dispatch->refresh.currentWindowId = startupHost.currentWindowId;
    } else if (strcmp(line, "tickstep") == 0) {
        /* "tickstep K": step K (0..9) of one tick 0x004D7090 (bisection). */
        const int32_t done = WindowsMissionRuntimeDiagnosticTickStep(
            dispatch->missionRuntime, (int32_t)strtol(arg, NULL, 0));
        (void)snprintf(logLine, sizeof(logLine), "LostTomb: tickstep %s %d\n", arg, (int)done);
        WindowsDiagnosticLog(logLine);
    } else if (strcmp(line, "cellload") == 0) {
        /* "cellload IN": write a "cells" dump back into the host storage. */
        (void)snprintf(logLine, sizeof(logLine), "LostTomb: cellload %d\n",
            (int)WindowsNativeCellsLoad(arg));
        WindowsDiagnosticLog(logLine);
    } else if (strcmp(line, "celllist") == 0) {
        /* "celllist OUT": every native range the host can resolve. */
        (void)WindowsNativeCellsList(arg);
    } else if (strcmp(line, "cellcheck") == 0) {
        /* "cellcheck OUT": registered cells and their conflicts. */
        (void)snprintf(logLine, sizeof(logLine), "LostTomb: cellcheck conflicts %d\n",
            (int)WindowsNativeCellsCheck(arg));
        WindowsDiagnosticLog(logLine);
    } else if (strcmp(line, "quit") == 0) {
        (void)PostMessageA(window, WM_CLOSE, 0, 0);
    }
    (void)snprintf(logLine, sizeof(logLine), "LostTomb: control %u %s %s\n",
        (unsigned)controlDone + 1u, line, arg);
    WindowsDiagnosticLog(logLine);
}

static void ControlFrame(WindowsStartupDispatch *dispatch)
{
    char buffer[1024];
    FILE *in;
    size_t length;
    if (controlLoaded == 0) {
        const DWORD n = GetEnvironmentVariableA("LOSTTOMB_DIAGNOSTIC_CONTROL",
            controlPath, sizeof(controlPath));
        controlLoaded = n > 0 && n < sizeof(controlPath) ? 1 : -1;
        if (controlLoaded > 0) {
            ControlAck();
            /* Host cells the state diff reads by native address. */
            WindowsNativeCellRegister(0x00E38DDAu, &startupHost.currentWindowId, 1,
                "host.currentWindowId");
            WindowsNativeCellRegister(0x00E38DDAu, &dispatch->refresh.currentWindowId, 1,
                "dispatch.currentWindowId");
            WindowsNativeCellRegister(0x00E38EACu, &startupHost.settings.tooltips, 4,
                "settings.tooltips");
            WindowsNativeCellRegister(0x00E38EF0u, &startupHost.settings.messageFilter, 4,
                "settings.messageFilter");
            WindowsNativeCellRegister(0x00E38EAAu, &startupHost.settings.previousCampaignLink, 2,
                "settings.campaignLinks");
            WindowsNativeCellRegister(0x006FDD08u, &startupHost.campaignIndex,
                sizeof startupHost.campaignIndex, "campaign.index");
            if (startupHost.textCatalog.mediaIndex != NULL)
                WindowsNativeCellRegister(0x00E209A0u, startupHost.textCatalog.mediaIndex,
                    0x13898u, "text.mediaIndex");
        }
    }
    if (controlLoaded < 0) return;
    if (controlAcked != controlDone) ControlAck();
    if (controlWait > 0) { --controlWait; return; }
    /* Shared for writing: the controller appends while modal loops poll. */
    in = _fsopen(controlPath, "rb", _SH_DENYNO);
    if (in == NULL) return;
    if (fseek(in, controlOffset, SEEK_SET) == 0) {
        length = fread(buffer, 1, sizeof(buffer) - 1, in);
        buffer[length] = '\0';
        /* One complete line per frame, so each command sees a frame. */
        char *const end = strchr(buffer, '\n');
        if (end != NULL) {
            controlOffset += (long)(end - buffer) + 1;
            *end = '\0';
            if (end > buffer && end[-1] == '\r') end[-1] = '\0';
            if (buffer[0] != '\0' && buffer[0] != '#') {
                ControlCommand(dispatch, buffer);
                ++controlDone;
                ControlAck();
            }
        }
    }
    fclose(in);
}

static void DispatchBootFrame(void *userData)
{
    WindowsStartupDispatch *const dispatch = userData;
    if(diagnosticGameNavigation!=0&&dispatch->refresh.currentWindowId==WindowCity){
        ++diagnosticGameFrames;
        /* LOSTTOMB_DIAGNOSTIC_LOAD=path: load that saved game on the first city
           frame through the File menu's load path (diagnostics only). */
        if(diagnosticGameFrames==1){
            char path[MAX_PATH];
            const DWORD n=GetEnvironmentVariableA("LOSTTOMB_DIAGNOSTIC_LOAD",path,sizeof(path));
            if(n>0&&n<sizeof(path)){
                char line[64];
                const int32_t result=WindowsMissionRuntimeLoadFile(dispatch->missionRuntime,path);
                snprintf(line,sizeof(line),"LostTomb: diagnostic load result %d\n",(int)result);
                WindowsDiagnosticLog(line);
            }
        }
        dispatch->input.mouseX=diagnosticGameNavigation==2?0:
            diagnosticGameNavigation==3?startupHost.graphics.renderWidth-100:startupHost.graphics.renderWidth/2;
        dispatch->input.mouseY=diagnosticGameNavigation==3?100:startupHost.graphics.renderHeight/2;
        if(diagnosticGameNavigation==3) dispatch->leftPressActive=(uint8_t)(diagnosticGameFrames==10);
        /* "cheat": the prompt action 0x0041D3D0, then the text of
           LOSTTOMB_DIAGNOSTIC_CHEAT_TEXT through the field-7 key path. */
        if(diagnosticGameNavigation==4&&diagnosticGameFrames==5)
            WindowsCheatsOpen(&startupHost,&dispatch->refresh.currentWindowId);
        /* LOSTTOMB_DIAGNOSTIC_DEBUG_PANELS="1234": Ctrl+1..4 through the key path. */
        if(diagnosticGameFrames==6) {
            char keys[8];
            const DWORD n=GetEnvironmentVariableA("LOSTTOMB_DIAGNOSTIC_DEBUG_PANELS",keys,sizeof(keys));
            if(n>0&&n<sizeof(keys)) {
                (void)WindowsCheatsWindowMessage(&startupHost,
                    &dispatch->refresh.currentWindowId,WM_KEYDOWN,VK_CONTROL);
                for(DWORD i=0;i<n;++i)
                    if(keys[i]>='1'&&keys[i]<='4')
                        (void)WindowsCheatsWindowMessage(&startupHost,
                            &dispatch->refresh.currentWindowId,WM_KEYDOWN,(uintptr_t)keys[i]);
                (void)WindowsCheatsWindowMessage(&startupHost,
                    &dispatch->refresh.currentWindowId,WM_KEYUP,VK_CONTROL);
            }
        }
        /* LOSTTOMB_DIAGNOSTIC_DEBUG_KEYS: letters as virtual keys, '^' toggles
           Ctrl and '2' is the numeric-pad 2, through the key path at frame 40. */
        if(diagnosticGameFrames==40) {
            char keys[32];
            int32_t ctrl=0;
            const DWORD n=GetEnvironmentVariableA("LOSTTOMB_DIAGNOSTIC_DEBUG_KEYS",keys,sizeof(keys));
            for(DWORD i=0;n<sizeof(keys)&&i<n;++i) {
                uint32_t message=WM_KEYDOWN;
                uintptr_t key=(uintptr_t)(uint8_t)keys[i];
                if(keys[i]=='^') {ctrl=!ctrl;message=ctrl?WM_KEYDOWN:WM_KEYUP;key=VK_CONTROL;}
                else if(keys[i]=='2') key=VK_NUMPAD2;
                (void)WindowsCheatsWindowMessage(&startupHost,
                    &dispatch->refresh.currentWindowId,message,key);
            }
        }
    } else if((diagnosticGameNavigation==4||diagnosticCheatPrompt!=0)&&dispatch->refresh.currentWindowId==WindowCheatInput) {
        /* One character a frame: field 7 recounts its length only when the
           prompt input 0x0041D310 activates it. */
        char text[64];
        const DWORD n=GetEnvironmentVariableA("LOSTTOMB_DIAGNOSTIC_CHEAT_TEXT",text,sizeof(text));
        if(diagnosticCheatTyped<0) ++diagnosticCheatTyped;
        else if(n<sizeof(text)&&(DWORD)diagnosticCheatTyped<n)
            (void)WindowsCheatsWindowMessage(&startupHost,
                &dispatch->refresh.currentWindowId,WM_CHAR,(uint8_t)text[diagnosticCheatTyped++]);
        else if(n<sizeof(text)&&(DWORD)diagnosticCheatTyped==n&&
                GetEnvironmentVariableA("LOSTTOMB_DIAGNOSTIC_CHEAT_SUBMIT",NULL,0)>0) {
            ++diagnosticCheatTyped;
            (void)WindowsCheatsWindowMessage(&startupHost,
                &dispatch->refresh.currentWindowId,WM_KEYDOWN,VK_RETURN);
        }
    }
    WindowsStartupDispatchFrame(dispatch);
    SelectFrameCursor(dispatch);
    DiagnoseFrameCursor(dispatch);
    ControlFrame(dispatch);
    if(diagnosticPeriodPath!=0){
        const uint8_t window=dispatch->refresh.currentWindowId;
        if(window!=diagnosticPreviousWindow){
            diagnosticPreviousWindow=window;
            char path[MAX_PATH];DWORD n=GetEnvironmentVariableA("LOSTTOMB_DIAGNOSTIC_TRANSITIONS",path,sizeof(path));
            if(n>0&&n<sizeof(path)){FILE *out=fopen(path,"ab");if(out!=NULL){fprintf(out,"%u\n",(unsigned)window);fclose(out);}}
        }
        if(window==WindowMissionBriefing&&dispatch->missionRuntime!=NULL){
            char briefing[MAX_PATH];DWORD n=GetEnvironmentVariableA("LOSTTOMB_DIAGNOSTIC_BRIEFING_CAPTURE",briefing,sizeof(briefing));
            if(n>0&&n<sizeof(briefing))(void)WindowsStartupHostCaptureFrame(&startupHost,briefing);
            if(WindowsMissionRuntimeDiagnosticBeginGame(dispatch->missionRuntime)){
                diagnosticPeriodPath=0;diagnosticGameNavigation=1;startupHost.currentWindowId=WindowCity;
                if(diagnosticCapturePath[0]!=0)diagnosticCaptureCountdown=DiagnosticCaptureDelay();
            }
        }
    }
    {
        /* Diagnostic-only: a scripted run without a capture closes once its
           mouse script has ended (a capture run closes after the capture). */
        static int32_t scriptClosed;
        if(scriptClosed==0&&diagnosticCapturePath[0]==0&&
            WindowsGameInputDiagnosticMouseFinished()!=0) {
            scriptClosed=1;
            (void)PostMessageA((HWND)startupHost.windowStartup.window.window,WM_CLOSE,0,0);
        }
    }
    if (diagnosticCaptureCountdown > 0 &&
        --diagnosticCaptureCountdown == 0) {
        (void)WindowsStartupHostCaptureFrame(&startupHost,
            diagnosticCapturePath);
        if(diagnosticGameNavigation!=0){
            char statePath[MAX_PATH];
            if(GetEnvironmentVariableA("LOSTTOMB_DIAGNOSTIC_STATE",statePath,sizeof(statePath))>0){
                const MissionScene *scene=WindowsMissionRuntimeScene(dispatch->missionRuntime);
                const CityViewState *view=MissionSceneView(scene)->state;
                FILE *out=fopen(statePath,"wb");
                if(out!=NULL){
                    fprintf(out,"{\"window\":%u,\"scene_status\":%d,\"camera_x\":%d,\"camera_y\":%d,\"scroll_requested\":%u,\"frame_status\":%d,\"surface_bits\":%u}\n",
                        (unsigned)dispatch->refresh.currentWindowId,
                        MissionSceneStatus(scene),*view->cameraX,*view->cameraY,
                        (unsigned)startupHost.cityScrollRequested,
                        WindowsMissionRuntimeDiagnosticFrameStatus(dispatch->missionRuntime),
                        (unsigned)startupHost.gameFrameDestinationBits);
                    fclose(out);
                }
            }
        }
        (void)PostMessageA((HWND)startupHost.windowStartup.window.window,
            WM_CLOSE, 0, 0);
    }
}

/* Temporary host procedure until native 0x00414CD0 and the frame dispatcher
   have complete typed C owners. */
static LRESULT CALLBACK BootstrapWindowProc(HWND window, UINT message,
    WPARAM wparam, LPARAM lparam)
{
    /* The native class has no cursor and keeps the handle the frame last
       selected; the host restores it over the client area (the default
       before the first frame). */
    if (message == WM_SETCURSOR && LOWORD(lparam) == HTCLIENT) {
        ApplicationWindowState *const state =
            &startupHost.windowStartup.window;
        if (state->currentCursor != NULL) {
            (void)SetCursor((HCURSOR)state->currentCursor);
        } else {
            const CursorSelectionOperations cursorOperations = {
                NULL, SetGameCursor };
            CursorSelect(state, &cursorOperations,
                CursorSelectorSlot00);
        }
        return TRUE;
    }
    if (dispatcherBound != 0) {
        WindowsStartupDispatchMouse(&startupDispatch,
            message, lparam);
        /* 0x004D8331: every frame's input dispatch 0x004D8310 clears the
           active text field 0x00E20990; only the name input 0x36 (draw
           0x004DD34B, field 1), the file dialogs 0x0D/0x10 (0x004D91A5,
           0x004D92AE), the cheat prompt and the editor's city view
           (0x004D87AB, field 5) set it again before the next message.
           Elsewhere a key reaches 0x004CC250 with no field, so city hotkeys
           such as P never write into the family name. */
        if ((message == WM_CHAR || message == WM_KEYDOWN) &&
                startupHost.textInput.activeField != NULL) {
            const uint8_t current = startupDispatch.refresh.currentWindowId;
            if (current != WindowNameInput && current != WindowFileDialog &&
                    current != WindowMapFileDialog &&
                    current != WindowCheatInput &&
                    !(current == WindowCity && startupHost.editorActive != 0)) {
                *startupHost.textInput.activeField = 0;
            }
        }
        /* 0x00414DC9 runs the hotkey 0x0041D110 before the message switch. */
        if (WindowsCheatsWindowMessage(&startupHost,
                &startupDispatch.refresh.currentWindowId, message,
                (uintptr_t)wparam) != 0) {
            return 0;
        }
        if (message == WM_CHAR) {
            intptr_t ignored;
            WindowsStartupDispatchCharacter(&startupDispatch,
                wparam);
            /* 0x004150C2: the city keys follow the text field. */
            (void)WindowsCityKeysMessage(&startupHost, window,
                message, (uintptr_t)wparam, (intptr_t)lparam, &ignored);
            return 0;
        }
        if (message == WM_KEYDOWN && wparam == VK_ESCAPE) {
            WindowsStartupDispatchEscape(&startupDispatch);
            return 0;
        }
        /* The keyboard messages of 0x00414CD0 while a mission is bound
           (WindowProcedureKeyboard). */
        {
            intptr_t result;
            if (WindowsCityKeysMessage(&startupHost, window,
                    message, (uintptr_t)wparam, (intptr_t)lparam, &result) != 0) {
                return (LRESULT)result;
            }
        }
        /* F5 and F7..F9 of 0x004158BA without a mission key table: the
           same arms over the display owner's cells. */
        if (message == WM_KEYDOWN) {
            intptr_t result;
            if (WindowsDisplayModeKey(&startupHost, window,
                    (uint32_t)wparam, (intptr_t)lparam, &result) != 0) {
                return (LRESULT)result;
            }
        }
        /* Without a mission: 0x00414CD0 WM_KEYDOWN, keys 0x25..0x28
           (0x00415A65, 0x00415A8D, 0x00415AB5, 0x00415BBD): every arrow
           press, auto-repeat included, sets its scroll flag for 0x004CF660. */
        if (message == WM_KEYDOWN) {
            if (wparam == VK_LEFT) startupHost.keyScrollWest = 1;
            if (wparam == VK_RIGHT) startupHost.keyScrollEast = 1;
            if (wparam == VK_UP) startupHost.keyScrollNorth = 1;
            if (wparam == VK_DOWN) startupHost.keyScrollSouth = 1;
        }
    }
    /* 0x00414E8A, the shared WM_MOVE/WM_SIZE arm: a minimized window pauses
       the loop (0x004CFF90), otherwise the foreground window resumes it
       (0x004CFFC0) and frames are enabled again (0x00E3912C). */
    if (message == WM_MOVE || message == WM_SIZE) {
        if (IsIconic(window) != 0) {
            ApplicationWindowPauseIfMinimized(window,
                &startupHost.applicationPaused, &startupHost, ReportPaused);
        } else {
            ApplicationWindowClearPauseIfForeground(window,
                &startupHost.applicationPaused);
            startupHost.graphics.frameRenderingEnabled = 1;
        }
    }
    /* 0x00414F86, WM_ACTIVATEAPP: frames run only while the application is
       active, in the foreground and not minimized. Reactivating a paused
       application restores the surfaces (0x004CFFE0) or, failing that,
       restarts the graphics session (0x004D0220) before resuming. */
    if (message == WM_ACTIVATEAPP) {
        /* Diagnostic control drives a window that another one may cover:
           it keeps the frames running (not native). */
        const int32_t active = (wparam != 0 &&
            GetForegroundWindow() == window && IsIconic(window) == 0) ||
            GetEnvironmentVariableA("LOSTTOMB_DIAGNOSTIC_CONTROL", NULL, 0) != 0;
        startupHost.graphics.frameRenderingEnabled = active != 0 ? 1u : 0u;
        StatusLogFormat(active != 0 ? "OK :Active.  " : "OK :Not active.  ",
            NULL, 0, &startupHost.logFormatState,
            &startupHost.logFormatOperations);
        if (startupHost.applicationPaused != 0 &&
            startupHost.graphics.frameRenderingEnabled != 0) {
            int32_t resumed = activeFrameGateHooks != NULL &&
                activeFrameGateHooks->restoreSurfaces(
                    activeFrameGateHooks->context) != 0;
            if (resumed == 0 && GetForegroundWindow() == window) {
                StatusLogFormat("ERR:Re-initializing direct draw.  ", NULL, 0,
                    &startupHost.logFormatState,
                    &startupHost.logFormatOperations);
                resumed = GraphicsSessionBegin(&startupHost.graphics,
                    &startupHost.graphicsOperations);
                startupHost.settings.displayMode =
                    startupHost.graphics.displayModeSelection;
            }
            if (resumed != 0) {
                ApplicationWindowClearPauseIfForeground(window,
                    &startupHost.applicationPaused);
            }
        }
        startupHost.graphics.redrawRequested = 1;
        startupDispatch.refresh.forceRefresh = 1;
    }
    if (message == WM_CLOSE) {
        startupHost.shutdownRequested = 1;
        (void)DestroyWindow(window);
        /* A failed/delayed destruction must not leave the Miles stream and
           frame loop alive without a visible top-level window. */
        PostQuitMessage(0);
        return 0;
    }
    if (message == WM_WINDOWPOSCHANGED &&
        startupHost.windowStartup.window.window == window) {
        (void)WindowsStartupHostRefreshVideoBounds(&startupHost);
    }
    if (message == WM_ERASEBKGND &&
        startupHost.graphics.primarySurface != NULL) {
        return 1;
    }
    if (message == WM_PAINT) {
        PAINTSTRUCT paint;
        (void)BeginPaint(window, &paint);
        if (startupHost.startupVideoStarted == 0) {
            WindowsStartupHostPresentLoading(&startupHost);
        } else if (dispatcherBound != 0 &&
            (startupHost.currentWindowId == WindowFrontMenu ||
             startupHost.currentWindowId == WindowLogoScreen)) {
            WindowsStartupHostPresentFrame(&startupHost);
        }
        (void)EndPaint(window, &paint);
        return 0;
    }
    if (message == WM_DESTROY) {
        startupHost.shutdownRequested = 1;
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(window, message, wparam, lparam);
}

/* The captured Pharaoh entry is an ANSI WinMain with four x86 stack args. */
int WINAPI WinMain(HINSTANCE instance, HINSTANCE previous, LPSTR commandLine,
    int showCommand)
{
    WindowsFrameGate frameGate = { 0 };
    FrameGateState gateState = { 0 };
    FrameGateHooks gateHooks = { 0 };
    ApplicationMessageLoopContext loop = { 0 };
    HWND window;
    uint8_t postCloseRequested = 0;
    (void)previous;
    OriginalBugFixesInitialize();
    WindowsCheatsSetDebug(
        WindowsCheatsDebugRequested(commandLine));
    (void)showCommand;
    if (WindowsStartupHostLoad(&startupHost) !=
            AppConfigurationReady) {
        return 0;
    }

    if (WindowsStartupHostOpenWindow(&startupHost, instance,
            (ApplicationWindowProcedure)BootstrapWindowProc) == 0) {
        return 0;
    }
    if (WindowsStartupHostLoadAssets(&startupHost) == 0) {
        return 0;
    }
    if (WindowsStartupHostLoadPreIntroData(&startupHost) == 0) {
        return 0;
    }
    startupHost.currentWindowId = WindowLogoVideo;
    (void)WindowsSoundOpen(&startupHost.sound);
    WindowsStartupHostFinishLoading(&startupHost);
    {
        char diagnosticWindow[16];
        const DWORD diagnosticLength = GetEnvironmentVariableA(
            "LOSTTOMB_DIAGNOSTIC_WINDOW", diagnosticWindow,
            sizeof(diagnosticWindow));
        if (startupHost.shutdownRequested == 0 &&
            diagnosticLength == 0) {
            (void)WindowsStartupHostPlayIntro(&startupHost);
        }
    }

    if (startupHost.shutdownRequested != 0 ||
        WindowsStartupDispatchBind(&startupDispatch,
            &startupHost) == 0) {
        WindowsSoundClose(&startupHost.sound);
        return 0;
    }
    startupHost.startupVideoStarted = 1;
    dispatcherBound = 1;
    if (GetEnvironmentVariableA("LOSTTOMB_DIAGNOSTIC_LOG", NULL, 0) > 0)
        WindowsCityConstructionInstallCrashLog();
    {
        /* Diagnostic: LOSTTOMB_DIAGNOSTIC_DISPLAY_START=1..3 replaces the
           confirmed display mode 0x00E38EE4 (the settings' start mode), so a
           run can reach the confirmation window of a larger mode. */
        char text[8];
        const DWORD n = GetEnvironmentVariableA(
            "LOSTTOMB_DIAGNOSTIC_DISPLAY_START", text, sizeof(text));
        if (n > 0 && n < sizeof(text))
            startupHost.settings.displayModeStart = atoi(text);
    }
    {
        char diagnosticWindow[16];
        const DWORD windowLength = GetEnvironmentVariableA(
            "LOSTTOMB_DIAGNOSTIC_WINDOW", diagnosticWindow,
            sizeof(diagnosticWindow));
        const DWORD captureLength = GetEnvironmentVariableA(
            "LOSTTOMB_DIAGNOSTIC_CAPTURE", diagnosticCapturePath,
            sizeof(diagnosticCapturePath));
        if (windowLength > 0 && windowLength < sizeof(diagnosticWindow)) {
            const unsigned long windowId = strtoul(diagnosticWindow,
                NULL, 0);
            if(windowId==WindowCampaignMenu){
                if(WindowsStartupDispatchDiagnosticBeginPeriod(&startupDispatch))
                    diagnosticPeriodPath=1;
            }
            if(windowId==WindowMapSelection){
                char mapMode[16];
                const DWORD n=GetEnvironmentVariableA("LOSTTOMB_DIAGNOSTIC_MAP_MODE",mapMode,sizeof(mapMode));
                WindowsStartupDispatchDiagnosticOpenMapSelection(&startupDispatch,
                    n>0&&n<sizeof(mapMode)&&strcmp(mapMode,"campaign")==0);
                if(captureLength>0&&captureLength<sizeof(diagnosticCapturePath))diagnosticCaptureCountdown=3;
            }
            if(windowId==WindowCity){
                startupDispatch.refresh.currentWindowId=WindowMissionBriefing;
                startupHost.currentWindowId=WindowMissionBriefing;
                startupDispatch.missionRuntime=WindowsMissionRuntimeCreate(&startupHost,
                    &startupDispatch.briefing,&startupDispatch.refresh.currentWindowId);
                if(startupDispatch.missionRuntime!=NULL&&
                    WindowsMissionRuntimeDiagnosticBeginGame(startupDispatch.missionRuntime)){
                    char navigation[16];
                    const DWORD n=GetEnvironmentVariableA("LOSTTOMB_DIAGNOSTIC_NAVIGATION",navigation,sizeof(navigation));
                    diagnosticGameNavigation=n>0&&strcmp(navigation,"west")==0?2:n>0&&strcmp(navigation,"minimap")==0?3:
                        n>0&&strcmp(navigation,"cheat")==0?4:1;
                    startupHost.currentWindowId=WindowCity;
                    if(captureLength>0&&captureLength<sizeof(diagnosticCapturePath))diagnosticCaptureCountdown=DiagnosticCaptureDelay();
                }
            }
            if (windowId == WindowPlayerSelection || windowId == WindowMainMenu ||
                windowId == WindowNameInput) {
                if (windowId == WindowPlayerSelection) {
                    (void)PlayerSelectionLoadProfiles(
                        &startupDispatch.playerSelection,
                        startupDispatch.playerSelection.selectedProfile);
                } else if (windowId == WindowMainMenu) {
                    startupDispatch.mainMenuWindow.menuActive = 1;
                    startupDispatch.mainMenuWindow.campaignPeriodOpen = 1;
                    startupDispatch.mainMenuWindow.saveDirectoryHasFiles = 1;
                    startupDispatch.mainMenuWindow.selectedSaveAvailable = 1;
                }
                startupDispatch.refresh.currentWindowId =
                    (uint8_t)windowId;
                startupHost.currentWindowId = (uint8_t)windowId;
                startupHost.graphics.redrawRequested = 1;
                if (windowId == WindowNameInput) {
                    (void)GetEnvironmentVariableA("LOSTTOMB_DIAGNOSTIC_NAME",
                        startupDispatch.playerSelection.playerName,
                        PlayerNameCapacity);
                }
                if (captureLength > 0 &&
                    captureLength < sizeof(diagnosticCapturePath)) {
                    /* A capture delay lets a scripted mouse open a
                       further window (campaign, high scores...). */
                    diagnosticCaptureCountdown = GetEnvironmentVariableA(
                        "LOSTTOMB_DIAGNOSTIC_CAPTURE_DELAY", NULL, 0) > 0 ?
                        DiagnosticCaptureDelay() : 3;
                }
            }
        }
    }
    window = (HWND)startupHost.windowStartup.window.window;
    frameGate.restore.frontSurface = startupHost.graphics.primarySurface;
    frameGate.restore.backSurface = startupHost.graphics.backBufferSurface;
    frameGate.frontSurfaceCell = &startupHost.graphics.primarySurface;
    frameGate.backSurfaceCell = &startupHost.graphics.backBufferSurface;
    frameGate.restore.statusState = &startupHost.logFormatState;
    frameGate.restore.statusOperations = &startupHost.logFormatOperations;
    frameGate.window = window;
    frameGate.pausedState = &startupHost.applicationPaused;
    frameGate.reportUserData = &startupHost;
    frameGate.reportPaused = ReportPaused;
    frameGate.quitRequestedState = &startupHost.shutdownRequested;
    frameGate.dispatchUserData = &startupDispatch;
    frameGate.dispatchFrame = DispatchBootFrame;
    startupDispatch.diagnosticModalFrame = ControlFrame;
    WindowsFrameGateBind(&frameGate, &gateState, &gateHooks);
    loop.window = &window;
    loop.nativeIdleFrameConditionFirst = &startupHost.applicationPaused;
    loop.nativeIdleFrameConditionSecond =
        (const int32_t *)(const void *)&startupHost.graphics.frameRenderingEnabled;
    activeFrameGateHooks = &gateHooks;
    loop.postCloseMessageRequested = &postCloseRequested;
    loop.frameGateState = &gateState;
    loop.frameGateHooks = &gateHooks;
    const int32_t exitCode = ApplicationMessageLoopRun(&loop);
    activeFrameGateHooks = NULL;
    dispatcherBound = 0;
    WindowsStartupDispatchClose(&startupDispatch);
    WindowsSoundClose(&startupHost.sound);
    free(startupHost.gameFrameStagingPixels);
    return (int)exitCode;
}
