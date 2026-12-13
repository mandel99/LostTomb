/* Host binding of the city message channel to the running mission. */
#include "pharaoh/platform/windows_city_messages.h"

#include <string.h>

#include "pharaoh/platform/windows_game_input.h"
#include "pharaoh/runtime/city_warning_clear.h"
#include "pharaoh/runtime/digital_sound_device.h"
#include "pharaoh/scenario/saved_scene_native.h"

/* Same synchronous player as the game-input effect requests. */
static void play_effect(void *data, const PharaohSoundEffectPlayRequest *request)
{
    PharaohWindowsStartupHost *const host = data;
    const PharaohDigitalSoundRequest actual = {request->sample_match_tag,
        request->sound_file_id, request->volume, request->pan, request->loop_count};
    (void)pharaoh_digital_sound_play_sample(&host->sound.state,
        &host->sound.device_operations, &actual);
}

int32_t pharaoh_windows_city_messages_bind(PharaohWindowsCityMessages *m,
    PharaohWindowsStartupHost *host, PharaohMissionScene *scene,
    const PharaohWindowsCityMessageClock *clock, PharaohFileMediaRootContext *media,
    const PharaohFileDirectoryResetContext *directory, PharaohRichTextState *rich_text)
{
    const PharaohCityMessageScenarioReset *saved = pharaoh_mission_scene_messages(scene);
    PharaohMapSurfaceContext *surface = pharaoh_mission_scene_surface(scene);
    int32_t *newest = pharaoh_saved_scene_native_symbol(
        pharaoh_mission_scene_storage(scene), PHARAOH_SCENE_NATIVE_MESSAGE_NEWEST, 4);
    PharaohDigitalSoundDeviceContext player;

    if (m == NULL || host == NULL || saved == NULL || saved->messages == NULL
            || newest == NULL || host->game_input == NULL
            || *host->text_catalog.media_text == NULL || clock == NULL || rich_text == NULL) {
        return 0;
    }
    memset(m, 0, sizeof *m);
    m->host = host;
    m->editor_active = &host->editor_flag_605a3c;
    pharaoh_windows_game_input_bind_sound(host->game_input, host, &m->sound, &player);
    m->sound.request = &m->sound_request;
    m->sound_operations = (PharaohSoundEffectRequestOperations){host, play_effect};
    m->files = (PharaohFileExistsMediaFallbackContext){&host->file_size, media, directory};
    m->dialog = (PharaohMessageDialogOpenState){
        .has_phrases = &m->has_phrases, .phrase_count = &m->phrase_count,
        .dialog_words_a = m->words_a, .dialog_words_b = m->words_b,
        .message_id = &m->dialog_message, .message_parameter = &m->dialog_parameter,
        .dialog_state_aae0 = &m->dialog_aae0, .dialog_state_b130 = &m->dialog_b130,
        .dialog_state_b138 = &m->dialog_b138, .dialog_state_b12c = &m->dialog_b12c,
        .dialog_visible = &m->dialog_visible, .previous_window_id = &m->previous_window,
        .layouts = (const PharaohCityMessageMediaLayout *)(const void *)
            (host->text_catalog.media_index + 0x20),
        .messages = saved->messages, .shown_index = saved->shown_index,
        .event54_popup = &m->popup, .redraw_requested = clock->redraw,
        .current_window_id = &host->current_window_id, .rich_text = rich_text};
    m->queue = (PharaohCityMessageQueueContext){
        .window_id = &host->current_window_id, .delay = saved->queue_delay,
        .queue = saved->queue, .messages = saved->messages,
        .category = &m->category, .first = &m->first, .second = &m->second,
        .month = &m->month, .year = &m->year, .current_message = &m->current_message,
        .shown_index = saved->shown_index, .modal_reset = &m->modal_reset,
        .redraw = clock->redraw, .popup = &m->popup, .show_video = &m->show_video,
        .current_tick = (const int32_t *)(const void *)&host->game_input->mouse.current_time,
        .tooltip_id = &m->tooltip_id, .tooltip_tick = &m->tooltip_tick,
        /* Native MM index 0x00E209A0: 80-byte layouts start after 0x20 bytes. */
        .layouts = (const PharaohCityMessageMediaLayout *)(const void *)
            (host->text_catalog.media_index + 0x20),
        .strings = (const char *const *)(const void *)host->text_catalog.media_text,
        .files = &m->files, .dialog = &m->dialog};
    m->warnings = (PharaohCityWarningContext){
        .enabled = &host->settings.warnings, .construction_enabled = &host->current_window_id,
        .editor_active = m->editor_active,
        .orientation = (const uint32_t *)(const void *)surface->orientation,
        .time = &host->game_input->mouse.current_time, .state = m->warning_state,
        .redraw = &m->warning_redraw, .warnings = m->warning_slots,
        .selection = &host->text_selection,
        .font = pharaoh_windows_startup_host_native_font(host, 635), /* 0x00F56F8C */
        .glyph_map = pharaoh_bitmap_native_glyph_map(),
        .current_glyph = &host->bitmap_current_glyph};
    {
        /* The native slots 0x00E94E28 outlive a mission: the startup state
           init 0x00540B50 already ran 0x004E2AB0 on them, which centres
           every slot over the city view and stacks the rows of 0x005E44A8
           ({300, 30 + 25 * i}). These slots are new, so give them that. */
        PharaohCityWarningPositions positions;
        for (int32_t i = 0; i < PHARAOH_CITY_WARNING_COUNT; ++i) {
            positions[i][0] = 300;
            positions[i][1] = 30 + 25 * i;
        }
        const PharaohCityWarningClearContext clear = {
            .screen_width = host->graphics.screen_width,          /* 0x00E38DB0 */
            .warning_state = (int32_t *)(void *)m->warning_state, /* 0x00F53F34 */
            .warning_positions = &positions,                      /* 0x005E44A8 */
            .warnings = &m->warning_slots};                       /* 0x00E94E28 */
        pharaoh_city_warning_clear_all(&clear);
    }
    /* No event matches until the runtime binds the request dispatch. */
    static const int32_t no_events = 0;
    static const PharaohRequestDispatchContext no_requests = {.event_count = &no_events};
    m->policy = (PharaohCityMessagePolicyContext){
        .message_options = &host->settings.message_filter,
        .current_request = &m->current_request, .warnings = &m->warnings, .requests = &no_requests};
    m->publish = (PharaohCityMessagePublishContext){
        .ui = &m->queue, .policy = &m->policy, .sound = &m->sound,
        .sound_operations = &m->sound_operations, .current_year = clock->year,
        .current_month = clock->month,
        .messages_used = (uint32_t *)(void *)saved->messages_used,
        .next_sequence = (uint32_t *)(void *)saved->next_sequence,
        .posted_once = (uint32_t *)(void *)saved->posted_once, .newest_index = newest,
        .window_id = &host->current_window_id, .message_button_alert = &m->button_alert,
        .special_message_present = &m->special_present, .special_message_flag = clock->redraw};
    return m->warnings.font != NULL;
}
