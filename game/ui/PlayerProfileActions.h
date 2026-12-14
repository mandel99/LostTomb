#pragma once

#include <stdint.h>

#include "runtime/FileList.h"

enum {
    /* Popup texts of the family screens. */
    PlayerMessageDuplicateFamily = 92,
    PlayerMessageNameRequired = 94
};

/* The accept action a family popup receives: the native passes the empty
   0x0051F780 or the new-family callback 0x00516C10. */
typedef enum PlayerPopupAccept {
    PlayerPopupAcceptNone,
    PlayerPopupAcceptBeginNewFamily
} PlayerPopupAccept;

typedef struct PlayerProfileActions {
    char *playerName;                 /* 0x00E38E74 */
    const FileList *profiles;   /* 0x00EADFA8 */
    int32_t *firstVisibleProfile;    /* 0x00EADFC8 */
    int32_t *selectedProfile;         /* 0x00EADFCC */
    int32_t *clickedRow;              /* 0x00D3B198 */
    uint8_t *currentWindowId;        /* 0x00E38DDA */
    uint8_t *noticeCountdown;         /* 0x00D3B1B3 */
    uint8_t *redraw;                   /* 0x00E38DCA */
    const char *profilePattern;       /* 0x005F80F0, Save\*.dat */
    char *recordPath;                 /* 0x00EADDA0, 0x00516A20's buffer */
    char *directoryPath;              /* 0x00EADEA4, 0x005169C0's buffer */
    void *userData;
    void (*loadProfiles)(void *userData, const char *pattern); /* 0x00516B50 */
    void (*beginNewFamily)(void *userData); /* 0x00516C10 */
    void (*openPopup)(void *userData, int32_t message,
        PlayerPopupAccept accept, int32_t buttonCount); /* 0x004264D0 */
    void (*showMainMenu)(void *userData); /* 0x004CB6A0 */
    /* The campaign object 0x006FDD08 receives these in ECX. */
    int32_t (*loadCampaign)(void *userData, const char *filename); /* 0x0041AE40 */
    int32_t (*loadCampaignProfile)(void *userData, const char *path); /* 0x0041B680 */
    int32_t (*saveCampaignProfile)(void *userData, const char *path); /* 0x0041B8A0 */
    void *(*openFile)(void *userData, const char *path,
        const char *mode); /* fopen 0x00561A0A */
    int32_t (*closeFile)(void *userData, void *file); /* fclose 0x00561994 */
    int32_t (*createDirectory)(void *userData, const char *path,
        void *security); /* CreateDirectoryA, IAT 0x0056F078 */
} PlayerProfileActions;

/* Native 0x00516990: opens the main menu for the named family. */
void PlayerProfileOpenMenu(const PlayerProfileActions *context);
/* Native 0x00516AB0: selects the clicked row and loads its profile. */
void PlayerProfileLoadClicked(const PlayerProfileActions *context);
/* Native 0x00516BB0: reloads the family list and its selection. */
void PlayerProfileOpenSelection(const PlayerProfileActions *context);
/* Native 0x00516C80: creates the typed family unless it exists. */
void PlayerProfileAcceptNew(const PlayerProfileActions *context);
