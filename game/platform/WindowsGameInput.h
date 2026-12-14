#pragma once

#include "runtime/MouseUpdate.h"
#include "runtime/SoundFileTable.h"
#include "runtime/SoundEffectInitialization.h"
#include "runtime/BuildingSoundFiles.h"
#include "runtime/SpriteSoundLeaves.h"
#include "runtime/MusicManager.h"

struct WindowsStartupHost;

typedef struct WindowsGameInput {
    MouseUpdateState mouse;
    SoundFileTable files;
    SoundEffectFileIds effects;
    BuildingSoundBank buildingSounds[BuildingSoundBankCount];
    uint32_t walkerSounds[165];             /* 0x00F54120 */
    SoundVariants environmentSounds[6]; /* 0x00F54550 */
    SoundEffectPlayRequest request;
    uint32_t tableBytes;
    uint8_t filesInitialized,leftMessage;
} WindowsGameInput;

/* Actual window-message WORD coordinates and raw button BYTE. */
void WindowsGameInputMessage(WindowsGameInput *,
    uint32_t message,intptr_t parameter);
MouseUpdateStatus WindowsGameInputUpdate(
    WindowsGameInput *,struct WindowsStartupHost *);
void WindowsGameInputEffect(WindowsGameInput *,
    struct WindowsStartupHost *,int32_t slot);
void WindowsGameInputBindSound(WindowsGameInput *,
    struct WindowsStartupHost *,SoundEffectRequestState *,
    DigitalSoundDeviceContext *);
/* The walker sample channels of 0x0053B130 (0x00F54120), or NULL before they load. */
const int32_t *WindowsGameInputWalkerSounds(const WindowsGameInput *);
/* The ambient terrain rows 0x00F54550 (twelve DWORDs each) and building rows
   0x00F54670 (five DWORDs each); NULL until the sound catalogs are loaded. */
const int32_t *WindowsGameInputAmbientSounds(const WindowsGameInput *,
    const int32_t **buildingRows);
/* The music manager 0x00E39180 and the post-track delay 0x00F55B98 the
   sound initialization 0x005394F0 configures; NULL until it has run. */
MusicManager *WindowsGameInputMusic(
    const WindowsGameInput *,uint32_t **delayMs);
void WindowsGameInputClose(WindowsGameInput *,
    struct WindowsStartupHost *);

/* Diagnostic log line: OutputDebugString, and appended to the file named by
   LOSTTOMB_DIAGNOSTIC_LOG when that variable is set. */
void WindowsDiagnosticLog(const char *line);
/* Diagnostic-only: nonzero while LOSTTOMB_DIAGNOSTIC_MOUSE drives the mouse. */
int32_t WindowsGameInputDiagnosticMouseActive(void);
/* Diagnostic-only: nonzero once the scripted mouse has held its last event
   for 60 updates, so a run without a capture can close its window. */
int32_t WindowsGameInputDiagnosticMouseFinished(void);
/* Frames counted by the scripted diagnostic mouse (LOSTTOMB_DIAGNOSTIC_MOUSE). */
uint32_t WindowsGameInputDiagnosticMouseFrame(void);
/* LOSTTOMB_DIAGNOSTIC_CONTROL only: the scripted cursor (logical pixels) and
   raw button bits (bit0 left, bit1 right) from the next update on. */
void WindowsGameInputDiagnosticMouseSet(int32_t x, int32_t y,
    uint8_t buttons);
