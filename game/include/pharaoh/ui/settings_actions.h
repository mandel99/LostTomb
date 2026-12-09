#ifndef PHARAOH_UI_SETTINGS_ACTIONS_H
#define PHARAOH_UI_SETTINGS_ACTIONS_H

#include "pharaoh/runtime/settings_ini.h"
#include "pharaoh/runtime/digital_sound_stream.h"

/* Native saved defaults at 0060579C..006057C3: every slot is a DWORD,
 * including the saved copies of the live BYTE enable flags. */
typedef struct PharaohSettingsActionDefaults {
    int32_t scroll_speed;
    int32_t game_speed;
    int32_t city_volume;
    uint32_t city_enabled;
    int32_t effects_volume;
    uint32_t effects_enabled;
    int32_t speech_volume;
    uint32_t speech_enabled;
    int32_t music_volume;
    uint32_t music_enabled;
} PharaohSettingsActionDefaults;

typedef struct PharaohSettingsActionState {
    PharaohSettingsFile *settings; /* 0x00E38E58 */
    PharaohSettingsActionDefaults *defaults; /* 0x0060579C */
    PharaohDigitalSoundDeviceState *sound; /* 0x00E92BF8 */
    const PharaohDigitalSoundStreamCloseOperations *sound_operations;
    uint32_t button_parameter; /* 0x00D3B198 */
    uintptr_t window_handle; /* 0x00E39140 */
    uint8_t current_window; /* 0x00E38DDA */
    uint8_t redraw_requested; /* 0x00E38DCA */
    uint32_t option_flags; /* 0x006DE510 */
    uint32_t saved_option_flags; /* 0x00E38EF0 */
    uint32_t display_redraw; /* 0x00F53F18, also the difficulty window */
    uint32_t sound_redraw; /* 0x00F53F1C */
    uint32_t speed_redraw; /* 0x00F53F20 */
    uint32_t game_redraw; /* 0x00F53F4C */
    void *platform_context;
    /* PostMessageA, IAT 0x0056F174 */
    int32_t (*post_message)(void *platform_context, uintptr_t window,
        uint32_t message, uintptr_t wparam, intptr_t lparam);
} PharaohSettingsActionState;

void pharaoh_settings_post_fullscreen(PharaohSettingsActionState *state);
void pharaoh_settings_post_display_mode(PharaohSettingsActionState *state);
void pharaoh_settings_option_toggle(PharaohSettingsActionState *state);
void pharaoh_settings_sound_cancel(PharaohSettingsActionState *state);
void pharaoh_settings_sound_toggle(PharaohSettingsActionState *state);
void pharaoh_settings_music_volume_adjust(PharaohSettingsActionState *state);
void pharaoh_settings_speech_volume_adjust(PharaohSettingsActionState *state);
void pharaoh_settings_effects_volume_adjust(PharaohSettingsActionState *state);
void pharaoh_settings_city_volume_adjust(PharaohSettingsActionState *state);
void pharaoh_settings_speed_cancel(PharaohSettingsActionState *state);
void pharaoh_settings_scroll_speed_adjust(PharaohSettingsActionState *state);
void pharaoh_settings_return_to_city(PharaohSettingsActionState *state);
/* Native entry 0x00402BC0. */
void pharaoh_settings_display_open(PharaohSettingsActionState *state);
/* Native entry 0x00402BE0. */
void pharaoh_settings_options_open(PharaohSettingsActionState *state);
/* Native entry 0x00402E30. */
void pharaoh_settings_difficulty_open(PharaohSettingsActionState *state);
/* Native entry 0x00402EE0. */
void pharaoh_settings_sound_open(PharaohSettingsActionState *state);
/* Native entry 0x004032C0. */
void pharaoh_settings_speed_open(PharaohSettingsActionState *state);

void pharaoh_dropdown_reset_four_pairs(uint32_t first[4], uint32_t second[4]);
void pharaoh_dropdown_reset_three_pairs(uint32_t first[3], uint32_t second[3]);
void pharaoh_dropdown_reset_sixteen_word_pairs(
    uint16_t first[16], uint16_t second[16]);

/* Two advisor buttons that open the summary advice and god help windows.
   The player's city record is 0x49D8 bytes. */
typedef struct PharaohAdvisorWindowButtons {
    const int32_t *button_parameter;  /* 0x00D3B198 */
    const int32_t *current_player;    /* 0x00EAAC28 */
    const uint8_t *players;           /* 0x00EA1870 */
    uint8_t *current_window;          /* 0x00E38DDA */
    uint8_t *redraw_requested;        /* 0x00E38DCA */
} PharaohAdvisorWindowButtons;

void pharaoh_advisor_open_summary_advice(const PharaohAdvisorWindowButtons *b); /* 0x0040D130 */
void pharaoh_advisor_open_god_help(const PharaohAdvisorWindowButtons *b); /* 0x0040D1A0 */

#endif
