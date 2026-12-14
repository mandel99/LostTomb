#include "ui/FrontMenuRender.h"

enum {
    FrontMenuMusicChannel = 0,
    FrontMenuMusicFlags = 0
};

void FrontMenuUpdateMusic(int32_t soundOutputReady,
    int32_t musicEnabled, const MainMenuSound *sound)
{
    if (soundOutputReady != 0 &&
        sound->isPlaying(sound->context,
            FrontMenuMusicChannel) == 0 &&
        musicEnabled != 0) {
        sound->play(sound->context,
            "audio\\music\\setup.mp3", FrontMenuMusicChannel,
            FrontMenuMusicFlags);
    }
}

void FrontMenuRenderWindowZero(
    const FrontMenuRenderContext *context)
{
    FrontMenuUpdateMusic(context->soundOutputReady,
        context->musicEnabled, context->sound);

    /* Native 0x0051F780 is a no-op; the next effect is the 0x004180C0 draw. */
    FrontMenuDraw(context->renderer, context->menuState,
        context->buttonRectangles, context->buttonLabels);
}
