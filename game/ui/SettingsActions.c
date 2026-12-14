#include "ui/SettingsActions.h"
#include "ui/WindowIds.h"

#include <stddef.h>
#include "scenario/PlayerRecord.h"

_Static_assert(sizeof(SettingsActionDefaults) == 40,
    "ten native saved-default DWORDs");
_Static_assert(offsetof(SettingsFile, soundEffectsEnabled) == 0x0b &&
    offsetof(SettingsFile, soundMusicEnabled) == 0x0c &&
    offsetof(SettingsFile, soundSpeechEnabled) == 0x0d &&
    offsetof(SettingsFile, soundCityEnabled) == 0x68 &&
    offsetof(SettingsFile, soundEffectsVolume) == 0x6c &&
    offsetof(SettingsFile, soundMusicVolume) == 0x70 &&
    offsetof(SettingsFile, soundSpeechVolume) == 0x74 &&
    offsetof(SettingsFile, soundCityVolume) == 0x78,
    "native settings callback BYTE/DWORD offsets");

static void AdjustValue(int32_t *value, uint32_t selected, uint32_t step)
{
    if (selected == 1) *value = (int32_t)((uint32_t)*value - step);
    else if (selected == 0) *value = (int32_t)((uint32_t)*value + step);
    if (*value < 0) *value = 0;
    else if (*value > 100) *value = 100;
}

/* Complete hot-C owner of native 0x00402C10. */
void SettingsPostFullscreen(SettingsActionState *state)
{
    (void)state->postMessage(state->platformContext,
        state->windowHandle, 0x100, 0x75, 0);
    state->currentWindow = WindowCity;
    state->redrawRequested = 1;
}

/* Complete hot-C owner of native 0x00402C40; it does not set redraw. */
void SettingsPostDisplayMode(SettingsActionState *state)
{
    const uint32_t selection = state->buttonParameter;
    if (selection >= 1 && selection <= 3)
        (void)state->postMessage(state->platformContext,
            state->windowHandle, 0x100, 0x75u + selection, 0);
    state->currentWindow = WindowCity;
}

/* Complete hot-C owner of native 0x00402CC0, all thirteen jump-table cases. */
void SettingsOptionToggle(SettingsActionState *state)
{
    const uint32_t index = state->buttonParameter - 1u;
    if (index > 12u) return;
    if (index < 12u) {
        state->optionFlags ^= 2u << index;
        return;
    }
    const uint32_t flags = state->optionFlags;
    state->currentWindow = WindowCity;
    state->redrawRequested = 1;
    state->savedOptionFlags = flags;
}

/* Complete hot-C owner of native 0x00402F70. The existing clean Miles
 * stream owners are called in native order 0, 2, 1. Values are reloaded
 * after calls because controlled media endpoints may change live state. */
void SettingsSoundCancel(SettingsActionState *state)
{
    SettingsFile *const settings = state->settings;
    const SettingsActionDefaults *const defaults = state->defaults;
    DigitalSoundDeviceState *const sound = state->sound;
    const DigitalSoundStreamCloseOperations *const ops =
        state->soundOperations;
    const uint8_t speechEnabled = (uint8_t)defaults->speechEnabled;
    const uint8_t musicEnabled = (uint8_t)defaults->musicEnabled;
    settings->soundMusicVolume = defaults->musicVolume;
    settings->soundSpeechEnabled = speechEnabled;
    settings->soundSpeechVolume = defaults->speechVolume;
    settings->soundEffectsEnabled = (uint8_t)defaults->effectsEnabled;
    settings->soundEffectsVolume = defaults->effectsVolume;
    settings->soundMusicEnabled = musicEnabled;
    settings->soundCityEnabled = (uint8_t)defaults->cityEnabled;
    settings->soundCityVolume = defaults->cityVolume;
    if (musicEnabled == 0)
        DigitalSoundStreamClose(sound, 0, ops);
    DigitalSoundStreamSetVolume(sound, 0,
        settings->soundMusicVolume, ops);
    DigitalSoundSetMusicVolume(sound,
        settings->soundMusicVolume, ops);
    DigitalSoundStreamSetVolume(sound, 2,
        settings->soundCityVolume, ops);
    DigitalSoundSetCityVolume(sound,
        settings->soundCityVolume, ops);
    DigitalSoundStreamSetVolume(sound, 1,
        settings->soundSpeechVolume, ops);
    DigitalSoundSetSpeechVolume(sound,
        settings->soundSpeechVolume, ops);
    state->currentWindow = WindowCity;
    state->redrawRequested = 1;
}

/* Complete hot-C owner of native 0x00403060. Preserve the parameter reload
 * after each stream close; a chain of independent tests is intentional. */
void SettingsSoundToggle(SettingsActionState *state)
{
    SettingsFile *const settings = state->settings;
    DigitalSoundDeviceState *const sound = state->sound;
    const DigitalSoundStreamCloseOperations *const ops =
        state->soundOperations;
    uint32_t selected = state->buttonParameter;
    if (selected == 1) {
        if (settings->soundMusicEnabled == 0) {
            settings->soundMusicEnabled = 1;
            state->redrawRequested = 1;
            return;
        }
        settings->soundMusicEnabled = 0;
        DigitalSoundStreamClose(sound, 0, ops);
        selected = state->buttonParameter;
    }
    if (selected == 2) {
        if (settings->soundSpeechEnabled == 0) {
            settings->soundSpeechEnabled = 1;
            state->redrawRequested = 1;
            return;
        }
        settings->soundSpeechEnabled = 0;
        DigitalSoundStreamClose(sound, 1, ops);
        selected = state->buttonParameter;
    }
    if (selected == 3) {
        const uint8_t previous = settings->soundEffectsEnabled;
        state->redrawRequested = 1;
        settings->soundEffectsEnabled = previous == 0;
        return;
    }
    if (selected == 4) {
        if (settings->soundCityEnabled == 0) {
            settings->soundCityEnabled = 1;
            state->redrawRequested = 1;
            return;
        }
        settings->soundCityEnabled = 0;
        DigitalSoundStreamClose(sound, 2, ops);
    }
    state->redrawRequested = 1;
}

/* Complete hot-C owner of native 0x00403130. */
void SettingsMusicVolumeAdjust(SettingsActionState *state)
{
    SettingsFile *const settings = state->settings;
    DigitalSoundDeviceState *const sound = state->sound;
    const DigitalSoundStreamCloseOperations *const ops =
        state->soundOperations;
    AdjustValue(&settings->soundMusicVolume,
        state->buttonParameter, 1);
    DigitalSoundStreamSetVolume(sound, 0,
        settings->soundMusicVolume, ops);
    DigitalSoundSetMusicVolume(sound,
        settings->soundMusicVolume, ops);
    state->redrawRequested = 1;
}

/* Complete hot-C owner of native 0x004031A0. */
void SettingsSpeechVolumeAdjust(SettingsActionState *state)
{
    SettingsFile *const settings = state->settings;
    DigitalSoundDeviceState *const sound = state->sound;
    const DigitalSoundStreamCloseOperations *const ops =
        state->soundOperations;
    AdjustValue(&settings->soundSpeechVolume,
        state->buttonParameter, 1);
    DigitalSoundStreamSetVolume(sound, 1,
        settings->soundSpeechVolume, ops);
    DigitalSoundSetSpeechVolume(sound,
        settings->soundSpeechVolume, ops);
    state->redrawRequested = 1;
}

/* Complete hot-C owner of native 0x00403210. */
void SettingsEffectsVolumeAdjust(SettingsActionState *state)
{
    AdjustValue(&state->settings->soundEffectsVolume,
        state->buttonParameter, 1);
    state->redrawRequested = 1;
}

/* Complete hot-C owner of native 0x00403270. */
void SettingsCityVolumeAdjust(SettingsActionState *state)
{
    AdjustValue(&state->settings->soundCityVolume,
        state->buttonParameter, 1);
    DigitalSoundSetCityVolume(state->sound,
        state->settings->soundCityVolume, state->soundOperations);
    state->redrawRequested = 1;
}

/* Complete hot-C owner of native 0x004032F0. */
void SettingsSpeedCancel(SettingsActionState *state)
{
    const int32_t speed = state->defaults->gameSpeed;
    const int32_t scroll = state->defaults->scrollSpeed;
    state->settings->gameSpeed = speed;
    state->settings->scrollSpeed = scroll;
    state->currentWindow = WindowCity;
    state->redrawRequested = 1;
}

/* Complete hot-C owner of native 0x00403390. */
void SettingsScrollSpeedAdjust(SettingsActionState *state)
{
    AdjustValue(&state->settings->scrollSpeed,
        state->buttonParameter, 10);
    state->redrawRequested = 1;
}

/* Complete hot-C owner of native 0x004EA760. */
void SettingsReturnToCity(SettingsActionState *state)
{
    state->currentWindow = WindowCity;
    state->redrawRequested = 1;
}

/* Complete C owner of native 0x00402BC0: Options > Display. */
void SettingsDisplayOpen(SettingsActionState *state)
{
    state->currentWindow = WindowDisplayOptions;
    state->displayRedraw = 0;
    state->redrawRequested = 1;
}

/* Complete hot-C owner of native 0x00402BE0. */
void SettingsOptionsOpen(SettingsActionState *state)
{
    const uint32_t flags = state->savedOptionFlags;
    state->currentWindow = WindowGameOptions;
    state->optionFlags = flags;
    state->gameRedraw = 0;
    state->redrawRequested = 1;
}

/* Complete C owner of native 0x00402E30: Options > Difficulty. It shares
 * the display window's redraw cell. */
void SettingsDifficultyOpen(SettingsActionState *state)
{
    state->currentWindow = WindowDifficultyOptions;
    state->displayRedraw = 0;
    state->redrawRequested = 1;
}

/* Complete C owner of native 0x00402EE0: Options > Sound. It saves the
 * live sound settings as the window's cancel defaults. Only AL/AH of the
 * native packed DWORD survive; live enable flags remain BYTEs, saved flags
 * DWORDs. */
void SettingsSoundOpen(SettingsActionState *state)
{
    const SettingsFile *const settings = state->settings;
    SettingsActionDefaults *const defaults = state->defaults;
    const uint8_t musicEnabled = settings->soundMusicEnabled;
    const uint8_t speechEnabled = settings->soundSpeechEnabled;
    defaults->musicVolume = settings->soundMusicVolume;
    defaults->musicEnabled = musicEnabled;
    defaults->speechVolume = settings->soundSpeechVolume;
    defaults->speechEnabled = speechEnabled;
    defaults->effectsEnabled = settings->soundEffectsEnabled;
    defaults->effectsVolume = settings->soundEffectsVolume;
    defaults->cityEnabled = settings->soundCityEnabled;
    defaults->cityVolume = settings->soundCityVolume;
    state->currentWindow = WindowSoundOptions;
    state->soundRedraw = 0;
    state->redrawRequested = 1;
}

/* Complete C owner of native 0x004032C0: Options > Speed. It saves the
 * live speeds as the window's cancel defaults. */
void SettingsSpeedOpen(SettingsActionState *state)
{
    const int32_t speed = state->settings->gameSpeed;
    const int32_t scroll = state->settings->scrollSpeed;
    state->defaults->gameSpeed = speed;
    state->defaults->scrollSpeed = scroll;
    state->currentWindow = WindowSpeedOptions;
    state->speedRedraw = 0;
    state->redrawRequested = 1;
}

/* Complete hot-C owners of native 0x00406100/0x00406140/0x00406170.
 * Keep paired stores interleaved and preserve DWORD versus WORD widths. */
void DropdownResetFourPairs(uint32_t first[4], uint32_t second[4])
{
    for (int32_t i = 0; i < 4; ++i) {
        first[i] = UINT32_MAX;
        second[i] = UINT32_MAX;
    }
}

void DropdownResetThreePairs(uint32_t first[3], uint32_t second[3])
{
    for (int32_t i = 0; i < 3; ++i) {
        first[i] = UINT32_MAX;
        second[i] = UINT32_MAX;
    }
}

void DropdownResetSixteenWordPairs(
    uint16_t first[16], uint16_t second[16])
{
    for (int32_t i = 0; i < 16; ++i) {
        first[i] = UINT16_MAX;
        second[i] = UINT16_MAX;
    }
}

static const ScenarioPlayerRuntime *Player(const AdvisorWindowButtons *b)
{
    return (const ScenarioPlayerRuntime *)(const void *)b->players + *b->currentPlayer;
}

/* Complete C translation of native 0x0040D130. Button 0 skips the advice
   while happiness is 100; button 1 skips it while no migration is under way
   and the soldiers present plus the enemy ticks sum above 3. */
void AdvisorOpenSummaryAdvice(const AdvisorWindowButtons *b)
{
    const int32_t button = *b->buttonParameter;
    if (button == 1) {
        if (Player(b)->migrationState == 0 &&
            Player(b)->kingdomSoldiersPresent + Player(b)->enemyPresenceTicks > 3) return;
    } else if (button == 0) {
        if (Player(b)->happiness == 100) return;
    }
    *b->currentWindow = WindowSummaryAdvice;
    *b->redrawRequested = 1;
}

/* Complete C translation of native 0x0040D1A0. */
void AdvisorOpenGodHelp(const AdvisorWindowButtons *b)
{
    *b->currentWindow = WindowGodHelp;
    *b->redrawRequested = 1;
}
