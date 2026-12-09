#ifndef PHARAOH_SCENARIO_CAMPAIGN_CONTINUE_H
#define PHARAOH_SCENARIO_CAMPAIGN_CONTINUE_H

#include "pharaoh/runtime/settings_ini.h"
#include "pharaoh/scenario/campaign_records.h"
#include "pharaoh/scenario/campaign_start.h"

#include <stdint.h>

typedef struct PharaohCampaignContinueState {
    const PharaohCampaignIndex *index; /* 0x006FDD08 */
    PharaohSettingsFile *settings; /* 0x00E38E58 */
    uint8_t *current_window_id; /* 0x00E38DDA */
    uint8_t *transition_mode; /* 0x00E38DD6 */
    uint8_t *redraw_requested; /* 0x00E38DCA */
    uint32_t *selected_choice; /* 0x007027A4 */
    /* 0x007056C4, 0x007056C8, 0x007056B8 and 0x007056C0. */
    int32_t *focus_ids[4];
    int32_t *previous_city_overlay; /* 0x00E94E10 */
    /* Current player's cells at 0x00EA5F8C and 0x00EA6018 + player*0x49D8. */
    uint32_t *city_state_word;
    int32_t *difficulty;
    int32_t maximum_difficulty; /* 0x00E39080 */
    int32_t *special_music_playing; /* 0x00F55B94 */
} PharaohCampaignContinueState;

typedef struct PharaohCampaignContinueOperations {
    void *user_data;
    void (*create_player)(void *user_data);          /* 0x00516C80 */
    void (*store_mission_records)(void *user_data);  /* 0x004188F0 */
    void (*begin_briefing)(void *user_data);         /* 0x004181E0 */
    void (*fade_music)(void *user_data, int32_t value); /* 0x0053B690 */
    void (*selection_failure)(void *user_data, uint32_t origin);
} PharaohCampaignContinueOperations;

/* Complete typed translation of native 0x00418220 for its reachable state
   domain. selection_failure must not return when the campaign invariant is
   violated, matching the terminal guard in the old verified C owner. */
void pharaoh_campaign_continue(PharaohCampaignContinueState *state,
    const PharaohCampaignContinueOperations *operations);

/* Native 0x00418350: restore the preceding campaign choice, when present. */
void pharaoh_campaign_briefing_back(PharaohCampaignContinueState *state);

typedef struct PharaohMissionReplayAvailabilityState {
    int32_t scenario_mode;              /* 0x00E38EBC */
    uint8_t game_is_replay;             /* 0x007027B4 */
    const char *scenario_filename;      /* 0x00E37078 */
    const char *maps_prefix;            /* 0x0057626C */
    const char *path_separator;         /* 0x005761D0 */
    const char *replay_save_name;       /* 0x0057BFC4 */
    const char *read_mode;              /* 0x005763BC */
} PharaohMissionReplayAvailabilityState;

typedef struct PharaohMissionReplayAvailabilityOperations {
    void *user_data;
    int32_t (*custom_map_replay_available)(void *user_data,
        const char *map_path);                               /* 0x005409D0 */
    const char *(*player_directory)(void *user_data);        /* 0x005169C0 */
    void *(*open_file)(void *user_data, const char *path,
        const char *mode);                                   /* 0x00561A0A */
    int32_t (*close_file)(void *user_data, void *file);      /* 0x00561994 */
} PharaohMissionReplayAvailabilityOperations;

/* Complete typed translation of native 0x004183D0. A custom map asks whether
   its map exists; a replayed campaign mission needs its replay autosave in
   the player directory. Native inputs guarantee that the assembled path fits
   its 100-byte stack buffer. */
uint8_t pharaoh_mission_replay_available(
    const PharaohMissionReplayAvailabilityState *state,
    const PharaohMissionReplayAvailabilityOperations *operations);

typedef struct PharaohMissionReplayState {
    int32_t scenario_mode;            /* 0x00E38EBC */
    uint8_t *game_is_replay;          /* 0x007027B4 */
    const char *scenario_filename;    /* 0x00E37078 */
    uint32_t *pending_load;           /* 0x006059E8 */
    uint8_t *briefing_flag;           /* 0x006FDCB4 */
    uint32_t *selection_flag;         /* 0x00605A3C */
    uint8_t *selection_byte;          /* 0x006DE515 */
    uint8_t *current_window_id;       /* 0x00E38DDA */
    uint8_t *redraw_requested;        /* 0x00E38DCA */
} PharaohMissionReplayState;

typedef struct PharaohMissionReplayOperations {
    void *user_data;
    void *(*open_file)(void *user_data, const char *path, /* 0x00561A0A */
        const char *mode);
    void (*close_file)(void *user_data, void *file); /* 0x00561994 */
    void (*load_saved_game)(void *user_data, const char *path); /* 0x004D51B0 */
    void (*show_main_menu)(void *user_data); /* 0x004CB6A0 */
    void (*begin_briefing)(void *user_data); /* 0x004181E0 */
    void (*load_custom_map)(void *user_data, const char *filename, /* 0x005405B0 */
        int32_t mode);
    const char *(*player_directory)(void *user_data); /* 0x005169C0 */
} PharaohMissionReplayOperations;

/* Complete typed translation of native 0x00418510. Ghidra has no function
   object at this dispatcher jump target; every instruction through its RET at
   0x00418632 was verified with the REA/Ghidra listing decoder. */
void pharaoh_mission_replay(PharaohMissionReplayState *state,
    const PharaohMissionReplayOperations *operations);
/* Native 0x004EA830, the defeat dialog's replay button: a jump to
   0x00418510. */
void pharaoh_defeat_replay_mission(PharaohMissionReplayState *state,
    const PharaohMissionReplayOperations *operations);

typedef struct PharaohMissionAdvanceState {
    PharaohCampaignIndex *index;                   /* 0x006FDD08 */
    PharaohSettingsFile *settings;                 /* 0x00E38E58 */
    /* The current player's cells at player*0x49D8 + 0x00EA5B48 and
       + 0x00EA5CC0. */
    uint32_t current_city_value_a;
    uint32_t current_city_value_b;
    uint32_t *last_city_value_a;                   /* 0x00E38EB0 */
    uint32_t *last_city_value_b;                   /* 0x00E38EB4 */
    uint32_t *mission_run_count;                   /* 0x00E38EB8 */
    int32_t scenario_mode;                         /* 0x00E38EBC */
    uint8_t *game_is_replay;                       /* 0x007027B4 */
    /* Three DWORDs at player*0x49D8 + 0x00EA5D40. */
    uint32_t *city_end_values;
    uint32_t *selection_flag;                      /* 0x00605A3C */
    uint8_t *selection_byte;                       /* 0x006DE515 */
    uint32_t *map_campaign_mode;                   /* 0x00704DB0 */
    uint32_t *map_mode;                            /* 0x00704DAC */
    uint8_t *selected_choice;                      /* 0x007027A4 */
    uint32_t *latest_period;                       /* 0x007027B0 */
    uint32_t *selected_period;                     /* 0x007027AC */
    uint32_t *campaign_menu_mode;                  /* 0x006FDC98 */
    uint8_t *current_window_id;                    /* 0x00E38DDA */
    uint8_t *redraw_requested;                     /* 0x00E38DCA */
    uint32_t *simulation_flag_a;                   /* 0x00BC9694 */
    uint32_t *simulation_flag_b;                   /* 0x00E94E0C */
    int32_t screen_width;                          /* 0x00E38DB0 */
    int32_t screen_height;                         /* 0x00E38DAC */
    void *campaign;                                /* 0x006FDD08 */
    const PharaohMissionBuildingRecord *buildings; /* 0x007999D8 */
    int32_t building_count;
    PharaohMissionSpecialPositions *special_positions; /* 0x0070278C */
    void *video_player;                            /* 0x006FDC54 */
    const char *win_movie_small;                   /* 0x0057BFF8 */
    const char *win_movie_big;                     /* 0x0057BFD8 */
} PharaohMissionAdvanceState;

typedef struct PharaohMissionAdvanceOperations {
    void *user_data;
    const char *(*record_path)(void *user_data);   /* 0x00516A20 */
    /* Profile save on the campaign (thiscall); its result is unused. */
    uint8_t (*save_profile)(void *campaign, const char *path); /* 0x0041B8A0 */
    void (*store_mission_records)(void *user_data); /* 0x004188F0 */
    void (*show_map_selection)(void *user_data);   /* 0x0041F870 */
    void (*begin_briefing)(void *user_data);       /* 0x004181E0 */
    /* Video play on the player (thiscall). */
    void (*play_video)(void *player, const char *path,
        int32_t x, int32_t y);                     /* 0x00413580 */
    void (*show_main_menu)(void *user_data);       /* 0x004CB6A0 */
} PharaohMissionAdvanceOperations;

/* Complete typed translation of native 0x00418640. A nonnegative result from
   pharaoh_campaign_find_mission is an index within the campaign record count. */
void pharaoh_mission_advance(PharaohMissionAdvanceState *state,
    const PharaohMissionAdvanceOperations *operations);

#endif
