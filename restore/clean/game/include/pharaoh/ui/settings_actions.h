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
    PharaohSettingsFile *settings;
    PharaohSettingsActionDefaults *defaults;
    PharaohDigitalSoundDeviceState *sound;
    const PharaohDigitalSoundStreamCloseOperations *sound_operations;
    uint32_t button_parameter;
    uintptr_t window_handle;
    uint8_t current_window;
    uint8_t redraw_requested;
    uint32_t option_flags;
    uint32_t saved_option_flags;
    uint32_t dropdown_latch;
    uint32_t sound_latch;
    uint32_t speed_latch;
    uint32_t display_latch;
    void *platform_context;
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
void pharaoh_settings_sound_open(PharaohSettingsActionState *state);
void pharaoh_settings_options_open(PharaohSettingsActionState *state);
void pharaoh_settings_speed_open(PharaohSettingsActionState *state);
void pharaoh_settings_sound_apply(PharaohSettingsActionState *state);
void pharaoh_settings_speed_apply(PharaohSettingsActionState *state);

void pharaoh_dropdown_reset_four_pairs(uint32_t first[4], uint32_t second[4]);
void pharaoh_dropdown_reset_three_pairs(uint32_t first[3], uint32_t second[3]);
void pharaoh_dropdown_reset_sixteen_word_pairs(
    uint16_t first[16], uint16_t second[16]);

#endif
