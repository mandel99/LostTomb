/* Game entry point and message loop. */
#include "runtime/GameMain.h"
#include "ui/WindowIds.h"

#include <string.h>

static void ShutdownAll(const GameMainOperations *o)
{
    o->step(o->userData, MainStepShutdownSound);
    o->step(o->userData, MainStepShutdownGame);
    o->step(o->userData, MainStepShutdownDraw);
}

static const char *LoadData(const GameMainOperations *o)
{
    if (o->loadModel(o->userData) == 0) {
        return "ERR:Exited Pharaoh, could not load model.";
    }
    if (o->loadFigures(o->userData) == 0) {
        return "ERR:Exited Pharaoh, could not load figures.";
    }
    if (o->loadTaxSentiment(o->userData) == 0) {
        return "ERR:Exited Pharaoh, could not load tax sentiment data.";
    }
    if (o->loadCampaign(o->userData, "campaign.txt") == 0) {
        return "ERR:Exited Pharaoh, could not load campaign data.";
    }
    if (o->loadAdvisorData(o->userData) == 0) {
        return "ERR:Exited Pharaoh, could not trade advisor recommendations.";
    }
    if (o->loadReasons(o->userData) == 0) {
        return "ERR:Exited Pharaoh, could not load reason table.";
    }
    return NULL;
}

static void Initialise(const GameMainContext *c, const GameMainOperations *o)
{
    o->step(o->userData, MainStepSound);
    o->log(o->userData, "OK :Direct sound initialised.");
    *c->editorActive = 0;
    *c->editorPreview = 0;
    *c->editorBrush = 2;
    *c->editorTool = 0;
    *c->alternateOverlay = 0;
    *c->royalTombTool = 0;
    *c->cheatAllowAll = 0;
    *c->debugGod = 0;
    *c->debugLevel = 1;
    *c->debugEffect = 0;
    *c->highlightedRow = -1;
    for (int32_t s = MainStepClearMessages; s <= MainStepMausoleum; ++s) {
        o->step(o->userData, (GameMainStep)s);
    }
    *c->storedPersonalSavings = 0;
    o->step(o->userData, MainStepMainMenu);
    *c->windowId = WindowLogoVideo;
    *c->redraw = 1;
    o->step(o->userData, MainStepShowWindow);
    *c->gameRunning = 1;
    o->log(o->userData, "OK :Launching game loop.");
}

int32_t GameMain(const GameMainContext *c, const GameMainOperations *o,
    void *instance)
{
    GameMainMessage message;
    uint8_t options[8] = {0x44};
    const char *error;
    int32_t setup;

    memset(c->startupBlock, 0, 0x44u * sizeof *c->startupBlock);
    memset(&message, 0, sizeof message);
    *c->gameRunning = 0;
    if (o->findCd(o->userData) == 0) {
        o->log(o->userData, "ERR:Exited Pharaoh, could not find CD drive information.");
        return 0;
    }
    if (o->loadText(o->userData, "Pharaoh_Text.eng", "Pharaoh_MM.eng") == 0) {
        o->log(o->userData,
            "ERR:Exited Pharaoh, 'Pharaoh_Text.eng' or 'Pharaoh_MM.eng' files not found or too large.");
        return 0;
    }
    o->readOptions(o->userData, options);
    *c->optionByte = options[0];
    o->step(o->userData, MainStepLoadSettingsText);
    o->log(o->userData, "OK :Game text loaded.");
    if (o->startDraw(o->userData, instance) == 0) {
        o->log(o->userData, "ERR:Exited Pharaoh, couldn't start direct draw.");
        o->coUninitialize(o->userData);
        return 0;
    }
    o->log(o->userData, "OK :Direct draw initialised.");
    setup = o->setup(o->userData);
    switch (setup) {
    case 1: error = "ERR:Exited Pharaoh, insufficient memory to run."; break;
    case 2: error = "ERR:Exited Pharaoh, Could not find main 'dat' file."; break;
    case 3: error = "ERR:Exited Pharaoh, Could not find 'the_empire.dat' file."; break;
    case -2:
        error = "ERR:Exited Pharaoh, bmp files have changed since sg2 was last run. "
            "Need to rerun sg2 abd get new project size";
        break;
    default:
        o->log(o->userData, "OK :Pharaoh setup.");
        error = LoadData(o);
        break;
    }
    if (error != NULL) {
        o->log(o->userData, error);
        ShutdownAll(o);
        return (int32_t)message.wParam;
    }
    Initialise(c, o);
    if (*c->playIntro != 0) {
        o->playVideo(o->userData, *c->videoMemory < 0xe9 ? "Binks\\low\\intro.bik"
            : "Binks\\high\\intro_big.bik", (*c->screenWidth - 0x1e0) / 2, (*c->screenHeight - 0x11e) / 2);
    }
    for (;;) {
        if (o->peekMessage(o->userData, &message) == 0) {
            if (*c->paused == 0 && *c->active != 0) {
                o->step(o->userData, MainStepFrame);
            } else {
                o->waitMessage(o->userData);
            }
        } else {
            if (o->getMessage(o->userData, &message) == 0) {
                break;
            }
            o->translateDispatch(o->userData, &message);
        }
        if (*c->quitRequested == 1) {
            o->postClose(o->userData, *c->window);
            *c->quitRequested = 0;
        }
    }
    ShutdownAll(o);
    return (int32_t)message.wParam;
}
