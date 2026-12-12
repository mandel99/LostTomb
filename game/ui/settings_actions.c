#include "pharaoh/ui/settings_actions.h"
#include "pharaoh/ui/window_ids.h"

#include <stddef.h>
#include "pharaoh/scenario/player_record.h"

_Static_assert(sizeof(PharaohSettingsActionDefaults) == 40,
    "ten native saved-default DWORDs");
_Static_assert(offsetof(PharaohSettingsFile, sound_effects_enabled) == 0x0b &&
    offsetof(PharaohSettingsFile, sound_music_enabled) == 0x0c &&
    offsetof(PharaohSettingsFile, sound_speech_enabled) == 0x0d &&
    offsetof(PharaohSettingsFile, sound_city_enabled) == 0x68 &&
    offsetof(PharaohSettingsFile, sound_effects_volume) == 0x6c &&
    offsetof(PharaohSettingsFile, sound_music_volume) == 0x70 &&
    offsetof(PharaohSettingsFile, sound_speech_volume) == 0x74 &&
    offsetof(PharaohSettingsFile, sound_city_volume) == 0x78,
    "native settings callback BYTE/DWORD offsets");

static void adjust_value(int32_t *value, uint32_t selected, uint32_t step)
{
    if (selected == 1) *value = (int32_t)((uint32_t)*value - step);
    else if (selected == 0) *value = (int32_t)((uint32_t)*value + step);
    if (*value < 0) *value = 0;
    else if (*value > 100) *value = 100;
}

/* Complete hot-C owner of native 0x00402C10. */
void pharaoh_settings_post_fullscreen(PharaohSettingsActionState *state)
{
    (void)state->post_message(state->platform_context,
        state->window_handle, 0x100, 0x75, 0);
    state->current_window = WindowCity;
    state->redraw_requested = 1;
}

/* Complete hot-C owner of native 0x00402C40; it does not set redraw. */
void pharaoh_settings_post_display_mode(PharaohSettingsActionState *state)
{
    const uint32_t selection = state->button_parameter;
    if (selection >= 1 && selection <= 3)
        (void)state->post_message(state->platform_context,
            state->window_handle, 0x100, 0x75u + selection, 0);
    state->current_window = WindowCity;
}

/* Complete hot-C owner of native 0x00402CC0, all thirteen jump-table cases. */
void pharaoh_settings_option_toggle(PharaohSettingsActionState *state)
{
    const uint32_t index = state->button_parameter - 1u;
    if (index > 12u) return;
    if (index < 12u) {
        state->option_flags ^= 2u << index;
        return;
    }
    const uint32_t flags = state->option_flags;
    state->current_window = WindowCity;
    state->redraw_requested = 1;
    state->saved_option_flags = flags;
}

/* Complete hot-C owner of native 0x00402F70. The existing clean Miles
 * stream owners are called in native order 0, 2, 1. Values are reloaded
 * after calls because controlled media endpoints may change live state. */
void pharaoh_settings_sound_cancel(PharaohSettingsActionState *state)
{
    PharaohSettingsFile *const settings = state->settings;
    const PharaohSettingsActionDefaults *const defaults = state->defaults;
    PharaohDigitalSoundDeviceState *const sound = state->sound;
    const PharaohDigitalSoundStreamCloseOperations *const ops =
        state->sound_operations;
    const uint8_t speech_enabled = (uint8_t)defaults->speech_enabled;
    const uint8_t music_enabled = (uint8_t)defaults->music_enabled;
    settings->sound_music_volume = defaults->music_volume;
    settings->sound_speech_enabled = speech_enabled;
    settings->sound_speech_volume = defaults->speech_volume;
    settings->sound_effects_enabled = (uint8_t)defaults->effects_enabled;
    settings->sound_effects_volume = defaults->effects_volume;
    settings->sound_music_enabled = music_enabled;
    settings->sound_city_enabled = (uint8_t)defaults->city_enabled;
    settings->sound_city_volume = defaults->city_volume;
    if (music_enabled == 0)
        pharaoh_digital_sound_stream_close(sound, 0, ops);
    pharaoh_digital_sound_stream_set_volume(sound, 0,
        settings->sound_music_volume, ops);
    pharaoh_digital_sound_set_music_volume(sound,
        settings->sound_music_volume, ops);
    pharaoh_digital_sound_stream_set_volume(sound, 2,
        settings->sound_city_volume, ops);
    pharaoh_digital_sound_set_city_volume(sound,
        settings->sound_city_volume, ops);
    pharaoh_digital_sound_stream_set_volume(sound, 1,
        settings->sound_speech_volume, ops);
    pharaoh_digital_sound_set_speech_volume(sound,
        settings->sound_speech_volume, ops);
    state->current_window = WindowCity;
    state->redraw_requested = 1;
}

/* Complete hot-C owner of native 0x00403060. Preserve the parameter reload
 * after each stream close; a chain of independent tests is intentional. */
void pharaoh_settings_sound_toggle(PharaohSettingsActionState *state)
{
    PharaohSettingsFile *const settings = state->settings;
    PharaohDigitalSoundDeviceState *const sound = state->sound;
    const PharaohDigitalSoundStreamCloseOperations *const ops =
        state->sound_operations;
    uint32_t selected = state->button_parameter;
    if (selected == 1) {
        if (settings->sound_music_enabled == 0) {
            settings->sound_music_enabled = 1;
            state->redraw_requested = 1;
            return;
        }
        settings->sound_music_enabled = 0;
        pharaoh_digital_sound_stream_close(sound, 0, ops);
        selected = state->button_parameter;
    }
    if (selected == 2) {
        if (settings->sound_speech_enabled == 0) {
            settings->sound_speech_enabled = 1;
            state->redraw_requested = 1;
            return;
        }
        settings->sound_speech_enabled = 0;
        pharaoh_digital_sound_stream_close(sound, 1, ops);
        selected = state->button_parameter;
    }
    if (selected == 3) {
        const uint8_t previous = settings->sound_effects_enabled;
        state->redraw_requested = 1;
        settings->sound_effects_enabled = previous == 0;
        return;
    }
    if (selected == 4) {
        if (settings->sound_city_enabled == 0) {
            settings->sound_city_enabled = 1;
            state->redraw_requested = 1;
            return;
        }
        settings->sound_city_enabled = 0;
        pharaoh_digital_sound_stream_close(sound, 2, ops);
    }
    state->redraw_requested = 1;
}

/* Complete hot-C owner of native 0x00403130. */
void pharaoh_settings_music_volume_adjust(PharaohSettingsActionState *state)
{
    PharaohSettingsFile *const settings = state->settings;
    PharaohDigitalSoundDeviceState *const sound = state->sound;
    const PharaohDigitalSoundStreamCloseOperations *const ops =
        state->sound_operations;
    adjust_value(&settings->sound_music_volume,
        state->button_parameter, 1);
    pharaoh_digital_sound_stream_set_volume(sound, 0,
        settings->sound_music_volume, ops);
    pharaoh_digital_sound_set_music_volume(sound,
        settings->sound_music_volume, ops);
    state->redraw_requested = 1;
}

/* Complete hot-C owner of native 0x004031A0. */
void pharaoh_settings_speech_volume_adjust(PharaohSettingsActionState *state)
{
    PharaohSettingsFile *const settings = state->settings;
    PharaohDigitalSoundDeviceState *const sound = state->sound;
    const PharaohDigitalSoundStreamCloseOperations *const ops =
        state->sound_operations;
    adjust_value(&settings->sound_speech_volume,
        state->button_parameter, 1);
    pharaoh_digital_sound_stream_set_volume(sound, 1,
        settings->sound_speech_volume, ops);
    pharaoh_digital_sound_set_speech_volume(sound,
        settings->sound_speech_volume, ops);
    state->redraw_requested = 1;
}

/* Complete hot-C owner of native 0x00403210. */
void pharaoh_settings_effects_volume_adjust(PharaohSettingsActionState *state)
{
    adjust_value(&state->settings->sound_effects_volume,
        state->button_parameter, 1);
    state->redraw_requested = 1;
}

/* Complete hot-C owner of native 0x00403270. */
void pharaoh_settings_city_volume_adjust(PharaohSettingsActionState *state)
{
    adjust_value(&state->settings->sound_city_volume,
        state->button_parameter, 1);
    pharaoh_digital_sound_set_city_volume(state->sound,
        state->settings->sound_city_volume, state->sound_operations);
    state->redraw_requested = 1;
}

/* Complete hot-C owner of native 0x004032F0. */
void pharaoh_settings_speed_cancel(PharaohSettingsActionState *state)
{
    const int32_t speed = state->defaults->game_speed;
    const int32_t scroll = state->defaults->scroll_speed;
    state->settings->game_speed = speed;
    state->settings->scroll_speed = scroll;
    state->current_window = WindowCity;
    state->redraw_requested = 1;
}

/* Complete hot-C owner of native 0x00403390. */
void pharaoh_settings_scroll_speed_adjust(PharaohSettingsActionState *state)
{
    adjust_value(&state->settings->scroll_speed,
        state->button_parameter, 10);
    state->redraw_requested = 1;
}

/* Complete hot-C owner of native 0x004EA760. */
void pharaoh_settings_return_to_city(PharaohSettingsActionState *state)
{
    state->current_window = WindowCity;
    state->redraw_requested = 1;
}

/* Complete C owner of native 0x00402BC0: Options > Display. */
void pharaoh_settings_display_open(PharaohSettingsActionState *state)
{
    state->current_window = WindowDisplayOptions;
    state->display_redraw = 0;
    state->redraw_requested = 1;
}

/* Complete hot-C owner of native 0x00402BE0. */
void pharaoh_settings_options_open(PharaohSettingsActionState *state)
{
    const uint32_t flags = state->saved_option_flags;
    state->current_window = WindowGameOptions;
    state->option_flags = flags;
    state->game_redraw = 0;
    state->redraw_requested = 1;
}

/* Complete C owner of native 0x00402E30: Options > Difficulty. It shares
 * the display window's redraw cell. */
void pharaoh_settings_difficulty_open(PharaohSettingsActionState *state)
{
    state->current_window = WindowDifficultyOptions;
    state->display_redraw = 0;
    state->redraw_requested = 1;
}

/* Complete C owner of native 0x00402EE0: Options > Sound. It saves the
 * live sound settings as the window's cancel defaults. Only AL/AH of the
 * native packed DWORD survive; live enable flags remain BYTEs, saved flags
 * DWORDs. */
void pharaoh_settings_sound_open(PharaohSettingsActionState *state)
{
    const PharaohSettingsFile *const settings = state->settings;
    PharaohSettingsActionDefaults *const defaults = state->defaults;
    const uint8_t music_enabled = settings->sound_music_enabled;
    const uint8_t speech_enabled = settings->sound_speech_enabled;
    defaults->music_volume = settings->sound_music_volume;
    defaults->music_enabled = music_enabled;
    defaults->speech_volume = settings->sound_speech_volume;
    defaults->speech_enabled = speech_enabled;
    defaults->effects_enabled = settings->sound_effects_enabled;
    defaults->effects_volume = settings->sound_effects_volume;
    defaults->city_enabled = settings->sound_city_enabled;
    defaults->city_volume = settings->sound_city_volume;
    state->current_window = WindowSoundOptions;
    state->sound_redraw = 0;
    state->redraw_requested = 1;
}

/* Complete C owner of native 0x004032C0: Options > Speed. It saves the
 * live speeds as the window's cancel defaults. */
void pharaoh_settings_speed_open(PharaohSettingsActionState *state)
{
    const int32_t speed = state->settings->game_speed;
    const int32_t scroll = state->settings->scroll_speed;
    state->defaults->game_speed = speed;
    state->defaults->scroll_speed = scroll;
    state->current_window = WindowSpeedOptions;
    state->speed_redraw = 0;
    state->redraw_requested = 1;
}

/* Complete hot-C owners of native 0x00406100/0x00406140/0x00406170.
 * Keep paired stores interleaved and preserve DWORD versus WORD widths. */
void pharaoh_dropdown_reset_four_pairs(uint32_t first[4], uint32_t second[4])
{
    for (int32_t i = 0; i < 4; ++i) {
        first[i] = UINT32_MAX;
        second[i] = UINT32_MAX;
    }
}

void pharaoh_dropdown_reset_three_pairs(uint32_t first[3], uint32_t second[3])
{
    for (int32_t i = 0; i < 3; ++i) {
        first[i] = UINT32_MAX;
        second[i] = UINT32_MAX;
    }
}

void pharaoh_dropdown_reset_sixteen_word_pairs(
    uint16_t first[16], uint16_t second[16])
{
    for (int32_t i = 0; i < 16; ++i) {
        first[i] = UINT16_MAX;
        second[i] = UINT16_MAX;
    }
}

static const PharaohScenarioPlayerRuntime *player(const PharaohAdvisorWindowButtons *b)
{
    return (const PharaohScenarioPlayerRuntime *)(const void *)b->players + *b->current_player;
}

/* Complete C translation of native 0x0040D130. Button 0 skips the advice
   while happiness is 100; button 1 skips it while no migration is under way
   and the soldiers present plus the enemy ticks sum above 3. */
void pharaoh_advisor_open_summary_advice(const PharaohAdvisorWindowButtons *b)
{
    const int32_t button = *b->button_parameter;
    if (button == 1) {
        if (player(b)->migration_state == 0 &&
            player(b)->kingdom_soldiers_present + player(b)->enemy_presence_ticks > 3) return;
    } else if (button == 0) {
        if (player(b)->happiness == 100) return;
    }
    *b->current_window = WindowSummaryAdvice;
    *b->redraw_requested = 1;
}

/* Complete C translation of native 0x0040D1A0. */
void pharaoh_advisor_open_god_help(const PharaohAdvisorWindowButtons *b)
{
    *b->current_window = WindowGodHelp;
    *b->redraw_requested = 1;
}
