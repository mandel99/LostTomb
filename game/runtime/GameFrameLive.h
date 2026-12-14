#pragma once
#include <stddef.h>
#include <stdint.h>
#include "ui/TransportCursor.h"
#include "core/CrtRandom.h"
#include "runtime/AnimationFrameState.h"
#include "runtime/GameTickGate.h"
#include "runtime/SimulationTick.h"
#include "runtime/AutosaveDispatch.h"
#include "runtime/DigitalSoundStream.h"
#include "runtime/CrtQuicktimeGlue.h"
#include "runtime/SoundStreamFade.h"
#include "runtime/CursorSelection.h"
/* Native record slices; only observed fields named. */
typedef struct FrameFormationLive {
    uint8_t reserved00[0xc];
    int16_t native0c;
    uint8_t reserved0e[0x32-0xe];
    int16_t native32;
    uint8_t reserved34[0x90-0x34];
} FrameFormationLive;
typedef struct FramePlayerLive {
    uint8_t reserved00[0x4634];
    int32_t enemies;
    uint8_t reserved4638[0x49a0-0x4638];
    int32_t boatsOut;
    uint8_t reserved49a4[0x49d8-0x49a4];
} FramePlayerLive;
_Static_assert(sizeof(FrameFormationLive)==0x90,"formation stride");
_Static_assert(offsetof(FrameFormationLive,native32)==0x32,"formation field");
_Static_assert(sizeof(FramePlayerLive)==0x49d8,"player stride");
_Static_assert(offsetof(FramePlayerLive,boatsOut)==0x49a0,"player field");
typedef struct FrameMessageLive {
    uint32_t hwnd,message,wparam,lparam,time;
    int32_t x,y;
} FrameMessageLive;
_Static_assert(sizeof(FrameMessageLive)==28,"Win32 MSG");
/* Each callback is one existing callee (or not-yet-ported dependency).
   For normalized owners with non-contiguous globals, the host bridge must
   synchronize their actual clean context with the live globals before/after
   the call. They must not be implemented as no-ops in production. */
typedef struct GameFrameOperationsLive {
    void *userData;
    uint32_t (*timeGetTime)(void *); /* timeGetTime, IAT 0x0056F22C */
    int32_t (*peekMessage)(void *,FrameMessageLive *,uint32_t hwnd,
                            uint32_t first,uint32_t last,uint32_t remove); /* PeekMessageA, IAT 0x0056F184 */
    void (*mouseUpdate)(void *); /* 004CF210 */
    void (*background)(void *,int32_t); /* 004D71C0 */
    void (*invalidateView)(void *); /* 004D6070 */
    void (*renderDispatch)(void *); /* 004D75D0 */
    void (*inputDispatch)(void *); /* 004D8310 */
    void (*resetInput)(void *); /* 004CF1F0 */
    void (*handleTooltipHover)(void *); /* 004C8750 */
    void (*handleTooltipOverlay)(void *); /* 004C9750 */
    void (*topbar)(void *,int32_t); /* 0051F0A0 */
    void (*sidebar)(void *,int32_t); /* 0051F680 */
    void (*drawWarnings)(void *); /* 004E2720 */
    void (*pendingPrepare)(void *); /* 004CABD0 */
    void (*cityMouseSelect)(void *); /* 00405F80 */
    void (*pendingCommit)(void *); /* 004CA930 */
    void (*drawNetworkHint)(void *); /* 00536620 */
    void (*closeCapture)(void *); /* 00416BC0 */
    void (*refresh)(void *,int32_t); /* 004D0280 */
    void (*citySound)(void *); /* 0041D560 */
    void (*musicUpdate)(void *); /* 00539820 */
    void (*randomAmbient)(void *); /* 0053ACF0 */
    void (*ambientUpdate)(void *); /* 0053B960 */
} GameFrameOperationsLive;
typedef struct GameFrameLiveState {
    uint32_t *frameCounter; /* 0x00E390EC */
    uint32_t *currentTick; /* 0x00E92E0C */
    uint32_t *simulationCounter; /* 0x00E94DBC */
    uint8_t *simulationRunning; /* 0x00E3908C */
    const int32_t *pending; /* 0x00D3A6E4 */
    const int32_t *pendingWindow; /* 0x00D3A6C0 */
    const int32_t *captureActive; /* 0x006FDC40 */
    const uint32_t *captureArgument; /* 0x006FDC38 */
    const uint8_t *windowId; /* 0x00E38DDA */
    const int32_t *editorTool; /* 0x006059E8 */
    const uint32_t *selectedTile; /* 0x00BCA2C4 */
    const int32_t *selectedFormation; /* 0x00BCB9C0 */
    const FrameFormationLive *formations; /* 00BCB9C0 + index * 0x90 (native field bases BCB9CC/BCB9F2) */
    const int32_t *selectedTransport; /* 0x00D05700 */
    const int32_t *selectedShip; /* 0x00D05704 */
    const uint32_t *transportEnabled; /* 0x00D05708 */
    const uint32_t *shipEnabled; /* 0x00D0570C */
    const TransportCursorWalkerRecord *walkers; /* 0x00BCD5F8 */
    const TransportCursorGrid *transportGrid;
    const uint32_t *transportColumn,*transportRow,*transportOrigin; /* 0x00BCA2C8/BCA2CC/BCA2D8 */
    const int32_t *currentPlayer; /* 0x00EAAC28 */
    const FramePlayerLive *players; /* 0x00EA1870 */
    int32_t *battleActive; /* 0x00E92BF0 */
    int32_t *musicFadeRequested; /* 0x00F55B8C */
    const int32_t *speechFadeRequested; /* 0x00F55B90 */
    const int32_t *musicBlocked; /* 0x00F55B94 */
    const int32_t *battleEnabled; /* 0x00F55B88 */
    const uint8_t *soundEnabled; /* 0x00E38E64 */
    const int32_t *locusts,*hailstormCountdown,*frogPlagueCountdown; /* 0x0078D79C, 0x0078D7A0, 0x0078D7A8 */
    const int32_t *ambientFade; /* 0x00E38DCC */
    const char *battleMusicPath; /* 0x005E1DE0 */
    AnimationFrameState *animation;
    GameTickGateState *tickGate;
    const GameTickGateOperations *tickOperations;
    const SimulationTickContext *simulation;
    const AutosaveDispatchState *autosave;
    const AutosaveDispatchOperations *autosaveOperations;
    QuickTimeGlue *quicktime;
    ApplicationWindowState *window;
    const CursorSelectionOperations *cursorOperations;
    DigitalSoundDeviceState *sound;
    const DigitalSoundStreamCloseOperations *soundOperations;
    const SoundStreamFadeContext *fade;
    CrtRandom *random; /* 0x00604950 */
    const GameFrameOperationsLive *operations;
} GameFrameLiveState;
void GameFrameLive(const GameFrameLiveState *c); /* 0x004D6B60 */
/* Its cursor selection per window (sword and bow over a legion, boats,
   clear land). Reads windowId, editorTool, window and cursorOperations,
   plus the selection, formation and walker cells in the command windows
   0x1E, 0x1F and 0x20. */
void GameFrameUpdateCursor(const GameFrameLiveState *c);
