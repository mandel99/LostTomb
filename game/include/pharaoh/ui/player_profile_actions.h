#ifndef PHARAOH_UI_PLAYER_PROFILE_ACTIONS_H
#define PHARAOH_UI_PLAYER_PROFILE_ACTIONS_H

#include <stdint.h>

#include "pharaoh/runtime/file_list.h"

enum {
    /* Popup texts of the family screens. */
    PHARAOH_PLAYER_MESSAGE_DUPLICATE_FAMILY = 92,
    PHARAOH_PLAYER_MESSAGE_NAME_REQUIRED = 94
};

/* The accept action a family popup receives: the native passes the empty
   0x0051F780 or the new-family callback 0x00516C10. */
typedef enum PharaohPlayerPopupAccept {
    PHARAOH_PLAYER_POPUP_ACCEPT_NONE,
    PHARAOH_PLAYER_POPUP_ACCEPT_BEGIN_NEW_FAMILY
} PharaohPlayerPopupAccept;

typedef struct PharaohPlayerProfileActions {
    char *player_name;                 /* 0x00E38E74 */
    const PharaohFileList *profiles;   /* 0x00EADFA8 */
    int32_t *first_visible_profile;    /* 0x00EADFC8 */
    int32_t *selected_profile;         /* 0x00EADFCC */
    int32_t *clicked_row;              /* 0x00D3B198 */
    uint8_t *current_window_id;        /* 0x00E38DDA */
    uint8_t *notice_countdown;         /* 0x00D3B1B3 */
    uint8_t *redraw;                   /* 0x00E38DCA */
    const char *profile_pattern;       /* 0x005F80F0, Save\*.dat */
    char *record_path;                 /* 0x00EADDA0, 0x00516A20's buffer */
    char *directory_path;              /* 0x00EADEA4, 0x005169C0's buffer */
    void *user_data;
    void (*load_profiles)(void *user_data, const char *pattern); /* 0x00516B50 */
    void (*begin_new_family)(void *user_data); /* 0x00516C10 */
    void (*open_popup)(void *user_data, int32_t message,
        PharaohPlayerPopupAccept accept, int32_t button_count); /* 0x004264D0 */
    void (*show_main_menu)(void *user_data); /* 0x004CB6A0 */
    /* The campaign object 0x006FDD08 receives these in ECX. */
    int32_t (*load_campaign)(void *user_data, const char *filename); /* 0x0041AE40 */
    int32_t (*load_campaign_profile)(void *user_data, const char *path); /* 0x0041B680 */
    int32_t (*save_campaign_profile)(void *user_data, const char *path); /* 0x0041B8A0 */
    void *(*open_file)(void *user_data, const char *path,
        const char *mode); /* fopen 0x00561A0A */
    int32_t (*close_file)(void *user_data, void *file); /* fclose 0x00561994 */
    int32_t (*create_directory)(void *user_data, const char *path,
        void *security); /* CreateDirectoryA, IAT 0x0056F078 */
} PharaohPlayerProfileActions;

/* Native 0x00516990: opens the main menu for the named family. */
void pharaoh_player_profile_open_menu(const PharaohPlayerProfileActions *context);
/* Native 0x00516AB0: selects the clicked row and loads its profile. */
void pharaoh_player_profile_load_clicked(const PharaohPlayerProfileActions *context);
/* Native 0x00516BB0: reloads the family list and its selection. */
void pharaoh_player_profile_open_selection(const PharaohPlayerProfileActions *context);
/* Native 0x00516C80: creates the typed family unless it exists. */
void pharaoh_player_profile_accept_new(const PharaohPlayerProfileActions *context);

#endif
