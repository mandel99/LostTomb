/* Mission briefing and victory speech backdrop. */
#include "pharaoh/ui/mission_speech_screen.h"

void pharaoh_mission_speech_screen_draw(const PharaohMissionSpeechScreenContext *c,
    const PharaohMissionSpeechScreenOperations *o)
{
    const int32_t kind = *c->screen_kind;
    int32_t image;

    *c->view_width = *c->screen_width;
    *c->view_x = (0x400 - *c->screen_width) / 2;
    *c->view_height = *c->screen_height;
    *c->view_y = (0x300 - *c->screen_height) / 2;
    if (kind == 1) {
        o->draw_image(o->user_data, *c->background_image, 0, 0);
        return;
    }
    if (kind != 0 && kind != 2) {
        return;
    }
    image = *c->background_image + (kind == 0 ? 1 : 0);
    if (kind == 2) {
        *c->speech_started = 1;
        *c->speech_pending = 1;
    }
    if (*c->speech_disabled != 0) {
        o->draw_image(o->user_data, image, 0, 0);
    } else if (*c->mission_id != 0x7f) {
        const int32_t id = *c->mission_id;
        const PharaohSpeechFileName *files;
        o->draw_image(o->user_data, image, 0, 0);
        if (kind == 0) {
            *c->speech_started = 1;
            *c->speech_pending = 1;
            files = *c->classic_campaign != 0 ? c->intro_classic_files : c->intro_files;
        } else {
            files = *c->classic_campaign == 0 ? c->victory_files : c->victory_classic_files;
        }
        o->play_speech(o->user_data, files[id]);
    }
    *c->redraw = 1;
}
