/* Game entry point and message loop. */
#include "pharaoh/runtime/game_main.h"
#include "pharaoh/ui/window_ids.h"

#include <string.h>

static void shutdown_all(const PharaohGameMainOperations *o)
{
    o->step(o->user_data, PHARAOH_MAIN_SHUTDOWN_SOUND);
    o->step(o->user_data, PHARAOH_MAIN_SHUTDOWN_GAME);
    o->step(o->user_data, PHARAOH_MAIN_SHUTDOWN_DRAW);
}

static const char *load_data(const PharaohGameMainOperations *o)
{
    if (o->load_model(o->user_data) == 0) {
        return "ERR:Exited Pharaoh, could not load model.";
    }
    if (o->load_figures(o->user_data) == 0) {
        return "ERR:Exited Pharaoh, could not load figures.";
    }
    if (o->load_tax_sentiment(o->user_data) == 0) {
        return "ERR:Exited Pharaoh, could not load tax sentiment data.";
    }
    if (o->load_campaign(o->user_data, "campaign.txt") == 0) {
        return "ERR:Exited Pharaoh, could not load campaign data.";
    }
    if (o->load_advisor_data(o->user_data) == 0) {
        return "ERR:Exited Pharaoh, could not trade advisor recommendations.";
    }
    if (o->load_reasons(o->user_data) == 0) {
        return "ERR:Exited Pharaoh, could not load reason table.";
    }
    return NULL;
}

static void initialise(const PharaohGameMainContext *c, const PharaohGameMainOperations *o)
{
    o->step(o->user_data, PHARAOH_MAIN_SOUND);
    o->log(o->user_data, "OK :Direct sound initialised.");
    *c->editor_active = 0;
    *c->g_605a38 = 0;
    *c->editor_brush = 2;
    *c->editor_tool = 0;
    *c->b_6de515 = 0;
    *c->b_6de514 = 0;
    *c->g_605a0c = 0;
    *c->g_605a08 = 0;
    *c->g_605a04 = 1;
    *c->g_605a00 = 0;
    *c->g_6059fc = -1;
    for (int32_t s = PHARAOH_MAIN_CLEAR_MESSAGES; s <= PHARAOH_MAIN_MAUSOLEUM; ++s) {
        o->step(o->user_data, (PharaohGameMainStep)s);
    }
    *c->g_6fdcb8 = 0;
    o->step(o->user_data, PHARAOH_MAIN_MAIN_MENU);
    *c->window_id = WindowLogoVideo;
    *c->redraw = 1;
    o->step(o->user_data, PHARAOH_MAIN_SHOW_WINDOW);
    *c->game_running = 1;
    o->log(o->user_data, "OK :Launching game loop.");
}

int32_t pharaoh_game_main(const PharaohGameMainContext *c, const PharaohGameMainOperations *o,
    void *instance)
{
    PharaohGameMainMessage message;
    uint8_t options[8] = {0x44};
    const char *error;
    int32_t setup;

    memset(c->startup_block, 0, 0x44u * sizeof *c->startup_block);
    memset(&message, 0, sizeof message);
    *c->game_running = 0;
    if (o->find_cd(o->user_data) == 0) {
        o->log(o->user_data, "ERR:Exited Pharaoh, could not find CD drive information.");
        return 0;
    }
    if (o->load_text(o->user_data, "Pharaoh_Text.eng", "Pharaoh_MM.eng") == 0) {
        o->log(o->user_data,
            "ERR:Exited Pharaoh, 'Pharaoh_Text.eng' or 'Pharaoh_MM.eng' files not found or too large.");
        return 0;
    }
    o->read_options(o->user_data, options);
    *c->option_byte = options[0];
    o->step(o->user_data, PHARAOH_MAIN_LOAD_SETTINGS_TEXT);
    o->log(o->user_data, "OK :Game text loaded.");
    if (o->start_draw(o->user_data, instance) == 0) {
        o->log(o->user_data, "ERR:Exited Pharaoh, couldn't start direct draw.");
        o->co_uninitialize(o->user_data);
        return 0;
    }
    o->log(o->user_data, "OK :Direct draw initialised.");
    setup = o->setup(o->user_data);
    switch (setup) {
    case 1: error = "ERR:Exited Pharaoh, insufficient memory to run."; break;
    case 2: error = "ERR:Exited Pharaoh, Could not find main 'dat' file."; break;
    case 3: error = "ERR:Exited Pharaoh, Could not find 'the_empire.dat' file."; break;
    case -2:
        error = "ERR:Exited Pharaoh, bmp files have changed since sg2 was last run. "
            "Need to rerun sg2 abd get new project size";
        break;
    default:
        o->log(o->user_data, "OK :Pharaoh setup.");
        error = load_data(o);
        break;
    }
    if (error != NULL) {
        o->log(o->user_data, error);
        shutdown_all(o);
        return (int32_t)message.w_param;
    }
    initialise(c, o);
    if (*c->play_intro != 0) {
        o->play_video(o->user_data, *c->video_memory < 0xe9 ? "Binks\\low\\intro.bik"
            : "Binks\\high\\intro_big.bik", (*c->screen_width - 0x1e0) / 2, (*c->screen_height - 0x11e) / 2);
    }
    for (;;) {
        if (o->peek_message(o->user_data, &message) == 0) {
            if (*c->paused == 0 && *c->active != 0) {
                o->step(o->user_data, PHARAOH_MAIN_FRAME);
            } else {
                o->wait_message(o->user_data);
            }
        } else {
            if (o->get_message(o->user_data, &message) == 0) {
                break;
            }
            o->translate_dispatch(o->user_data, &message);
        }
        if (*c->quit_requested == 1) {
            o->post_close(o->user_data, *c->window);
            *c->quit_requested = 0;
        }
    }
    shutdown_all(o);
    return (int32_t)message.w_param;
}
