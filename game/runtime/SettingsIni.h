#pragma once

#include "runtime/FileLoading.h"

#include <stddef.h>
#include <stdint.h>

enum {
    SettingsPlayerNameBytes = 32,
    SettingsPersonalSavingsMissions = 98,
    SettingsIniBufferBytes = 20000
};

typedef struct SettingsSavedWithGame {
    int32_t personalSavings[SettingsPersonalSavingsMissions];
    int32_t victoryVideoSenate;
} SettingsSavedWithGame;

typedef struct SettingsFile {
    int32_t desktopColorDepth;
    int32_t fullscreen;
    uint8_t paused;
    uint8_t unusedA;
    uint8_t cdDriveLetter;
    uint8_t soundEffectsEnabled;
    uint8_t soundMusicEnabled;
    uint8_t soundSpeechEnabled;
    uint8_t reserved1[2];
    int32_t displayMode;
    int32_t gameSpeed;
    int32_t scrollSpeed;
    char playerName[SettingsPlayerNameBytes];
    int32_t debugGridOverlay;
    uint8_t reserved2[12];
    int32_t lastAdvisor;
    int8_t missionId;
    uint8_t campaign;
    uint8_t previousCampaignLink;
    int8_t campaignLink;
    int32_t tooltips;
    int32_t startingFavor;
    int32_t personalSavingsLastMission;
    int32_t currentMissionId;
    int32_t isCustomScenario;
    uint8_t soundCityEnabled;
    uint8_t warnings;
    uint8_t monthlyAutosave;
    uint8_t pyramidSpeedup;
    int32_t soundEffectsVolume;
    int32_t soundMusicVolume;
    int32_t soundSpeechVolume;
    int32_t soundCityVolume;
    int32_t unusedB;
    int32_t ram;
    int32_t cpu;
    int32_t unusedC;
    int32_t displayModeStart;
    uint8_t reserved3[4];
    int32_t autosave;
    uint32_t messageFilter;
    SettingsSavedWithGame savedWithGame;
    int32_t difficulty;
    int32_t godsEnabled;
    uint8_t classicalNames;
    uint8_t checkCd;
    uint8_t reserved4[2];
} SettingsFile;

_Static_assert(sizeof(SettingsFile) == 0x234,
               "Pharaoh.inf settings record size");
_Static_assert(offsetof(SettingsFile, playerName) == 0x1c &&
               offsetof(SettingsFile, ram) == 0x80 &&
               offsetof(SettingsFile, cpu) == 0x84 &&
               offsetof(SettingsFile, checkCd) == 0x231,
               "Pharaoh.inf settings field offsets");

typedef struct SettingsIniOperations {
    void *(*allocate)(void *userData, uint32_t byteCount);
    void (*release)(void *userData, void *allocation);
    void (*showErrorStatus)(void *userData, const char *message);
} SettingsIniOperations;

typedef struct SettingsIniContext {
    const FileReadContext *files;
    const SettingsIniOperations *operations;
    void *userData;
    SettingsFile *settings;
} SettingsIniContext;

int32_t IniFindKey(const char *buffer, const char *key,
                             int32_t searchBytes);
int32_t IniFindByte(const char *buffer, char value,
                              int32_t searchBytes);
int32_t IniCompareBytes(const char *left, const char *right,
                                  int32_t byteCount);
int32_t IniParseInteger(const char *text);
int32_t IniToInteger(const char *text);
int32_t SettingsReadIni(const SettingsIniContext *context);
