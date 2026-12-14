#pragma once

#include "runtime/SettingsIni.h"
#include "runtime/DigitalSoundStream.h"
#include "scenario/PlayerRecord.h"

/* Native saved defaults at 0060579C..006057C3: every slot is a DWORD,
 * including the saved copies of the live BYTE enable flags. */
typedef struct SettingsActionDefaults {
    int32_t scrollSpeed;
    int32_t gameSpeed;
    int32_t cityVolume;
    uint32_t cityEnabled;
    int32_t effectsVolume;
    uint32_t effectsEnabled;
    int32_t speechVolume;
    uint32_t speechEnabled;
    int32_t musicVolume;
    uint32_t musicEnabled;
} SettingsActionDefaults;

typedef struct SettingsActionState {
    SettingsFile *settings; /* 0x00E38E58 */
    SettingsActionDefaults *defaults; /* 0x0060579C */
    DigitalSoundDeviceState *sound; /* 0x00E92BF8 */
    const DigitalSoundStreamCloseOperations *soundOperations;
    uint32_t buttonParameter; /* 0x00D3B198 */
    uintptr_t windowHandle; /* 0x00E39140 */
    uint8_t currentWindow; /* 0x00E38DDA */
    uint8_t redrawRequested; /* 0x00E38DCA */
    uint32_t optionFlags; /* 0x006DE510 */
    uint32_t savedOptionFlags; /* 0x00E38EF0 */
    uint32_t displayRedraw; /* 0x00F53F18, also the difficulty window */
    uint32_t soundRedraw; /* 0x00F53F1C */
    uint32_t speedRedraw; /* 0x00F53F20 */
    uint32_t gameRedraw; /* 0x00F53F4C */
    void *platformContext;
    /* PostMessageA, IAT 0x0056F174 */
    int32_t (*postMessage)(void *platformContext, uintptr_t window,
        uint32_t message, uintptr_t wparam, intptr_t lparam);
} SettingsActionState;

void SettingsPostFullscreen(SettingsActionState *state);
void SettingsPostDisplayMode(SettingsActionState *state);
void SettingsOptionToggle(SettingsActionState *state);
void SettingsSoundCancel(SettingsActionState *state);
void SettingsSoundToggle(SettingsActionState *state);
void SettingsMusicVolumeAdjust(SettingsActionState *state);
void SettingsSpeechVolumeAdjust(SettingsActionState *state);
void SettingsEffectsVolumeAdjust(SettingsActionState *state);
void SettingsCityVolumeAdjust(SettingsActionState *state);
void SettingsSpeedCancel(SettingsActionState *state);
void SettingsScrollSpeedAdjust(SettingsActionState *state);
void SettingsReturnToCity(SettingsActionState *state);
/* Native entry 0x00402BC0. */
void SettingsDisplayOpen(SettingsActionState *state);
/* Native entry 0x00402BE0. */
void SettingsOptionsOpen(SettingsActionState *state);
/* Native entry 0x00402E30. */
void SettingsDifficultyOpen(SettingsActionState *state);
/* Native entry 0x00402EE0. */
void SettingsSoundOpen(SettingsActionState *state);
/* Native entry 0x004032C0. */
void SettingsSpeedOpen(SettingsActionState *state);

void DropdownResetFourPairs(uint32_t first[4], uint32_t second[4]);
void DropdownResetThreePairs(uint32_t first[3], uint32_t second[3]);
void DropdownResetSixteenWordPairs(
    uint16_t first[16], uint16_t second[16]);

/* Two advisor buttons that open the summary advice and god help windows.
   The player's city record is 0x49D8 bytes. */
typedef struct AdvisorWindowButtons {
    const int32_t *buttonParameter;  /* 0x00D3B198 */
    const int32_t *currentPlayer;    /* 0x00EAAC28 */
    const CityRecord *players;           /* 0x00EA1870 */
    uint8_t *currentWindow;          /* 0x00E38DDA */
    uint8_t *redrawRequested;        /* 0x00E38DCA */
} AdvisorWindowButtons;

void AdvisorOpenSummaryAdvice(const AdvisorWindowButtons *b); /* 0x0040D130 */
void AdvisorOpenGodHelp(const AdvisorWindowButtons *b); /* 0x0040D1A0 */
