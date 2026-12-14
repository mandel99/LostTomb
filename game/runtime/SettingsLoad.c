#include "runtime/SettingsLoad.h"
#include "runtime/DisplayModeIds.h"

#include "runtime/FileLoading.h"

#include <windows.h>

int32_t SettingsLoad(const SettingsLoadContext *context)
{
    SettingsFile *settings = context->settings;
    const SettingsIniContext iniContext = {
        context->files,
        context->iniOperations,
        context->iniUserData,
        settings
    };

    settings->desktopColorDepth = 16;
    settings->fullscreen = 1;
    settings->paused = 0;
    settings->unusedA = 0;
    settings->unusedB = 2;
    settings->ram = 15;
    settings->cpu = 66;
    settings->unusedC = 0;
    settings->cdDriveLetter = (uint8_t)'D';
    settings->soundEffectsEnabled = 1;
    settings->soundMusicEnabled = 1;
    settings->soundSpeechEnabled = 1;
    settings->soundCityEnabled = 1;
    settings->warnings = 1;
    settings->tooltips = 2;
    settings->gameSpeed = 90;
    settings->scrollSpeed = 70;
    settings->checkCd = 1;
    settings->difficulty = 2;
    settings->godsEnabled = 1;
    settings->soundEffectsVolume = 100;
    settings->soundMusicVolume = 80;
    settings->soundSpeechVolume = 100;
    settings->soundCityVolume = 100;
    settings->displayMode = DisplayMode640x480;

    (void)SettingsReadIni(&iniContext);
    if (settings->ram < SettingsMinimumRamForDefaultSpeed) {
        settings->gameSpeed = 100;
        settings->scrollSpeed = 100;
        settings->displayMode = DisplayMode640x480;
    }

    const int32_t screenWidth = GetSystemMetrics(
        ScreenMetricPrimaryWidth);
    if (screenWidth < SettingsScreenWidthLow) {
        settings->displayMode = DisplayMode640x480;
    } else if (screenWidth < SettingsScreenWidthMedium) {
        settings->displayMode = DisplayMode800x600;
    }
    settings->displayModeStart = settings->displayMode;

    CampaignStartContext campaign = context->campaign;
    campaign.settings = settings;
    SettingsStartCampaign(&campaign, 0);
    settings->lastAdvisor = 1;
    (void)LoadRawFile(context->files, "Pharaoh.inf", settings);
    settings->checkCd = 1;
    (void)SettingsReadIni(&iniContext);
    *context->startupFinalizationFlag = 1;
    settings->paused = 0;

    if (settings->tooltips == 2) {
        *context->menuIndexes->tooltipsPrimary = 4;
        *context->menuIndexes->tooltipsSecondary = 4;
    } else if (settings->tooltips == 1) {
        *context->menuIndexes->tooltipsPrimary = 3;
        *context->menuIndexes->tooltipsSecondary = 3;
    }
    if (settings->warnings == 1) {
        *context->menuIndexes->warnings = 6;
    }
    *context->menuIndexes->monthlyAutosave =
        (int16_t)((settings->autosave != 0) + 9);
    *context->menuIndexes->pyramidSpeedup =
        (int16_t)((settings->pyramidSpeedup != 0) + 4);
    *context->menuIndexes->classicalNames =
        (int16_t)((settings->classicalNames != 0) + 7);
    return 1;
}
