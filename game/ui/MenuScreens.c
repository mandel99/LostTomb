#include "ui/MenuScreens.h"

#include "core/MemoryFill.h"

enum {
    FullRedraw = 1, PixelBytes = 2,
    GameTextGroup = 293, GameTitleEntry = 5, TitleCapacity = 200,
    PanelX = 128, PanelY = 40, PanelWidth = 24, PanelHeight = 21,
    TitleX = 140, TitleY = 60, TitleWidth = 368,
    PromptGroup = 13, PromptEntry = 7, PromptWidth = 320,
    PromptY = 462, PromptWhite = 65535
};

/* Native clear-surface helper and its byte-fill child reduce to memset.
 * Native DWORD multiplication wraps before the byte count is passed. */
void VideoClearDisplayBuffer(uint16_t *pixels,
    uint32_t screenWidth, uint32_t screenHeight)
{
    if (pixels != NULL) {
        const uint32_t bytes = screenHeight * screenWidth * PixelBytes;
        MemoryFillBytes((uint32_t *)(void *)pixels, bytes, 0);
    }
}

static void ClearScreen(const MenuScreenState *s)
{
    VideoClearDisplayBuffer(s->screenPixels,
        s->screenWidth, s->screenHeight);
}

void MainMenuDrawBackground(const MenuScreenContext *c)
{
    MenuScreenState *s = c->screen;
    const MenuScreenOperations *ops = c->operations;
    const LabelRenderer *labels = c->renderer->labels;
    int32_t savedExpansionControl;
    char title[TitleCapacity];

    if (s->redrawRequest == FullRedraw) {
        ClearScreen(s);
        ops->drawSprite(ops->context, s->backgroundImage,
            labels->originX, labels->originY);
    }
    ops->drawPanel(ops->context, labels->originX + PanelX,
        labels->originY + PanelY, PanelWidth, PanelHeight);
    TextSelect(c->text, GameTextGroup, GameTitleEntry);
    savedExpansionControl = s->textExpansionControl;
    s->textExpansionControl = 0;
    ops->expandEventText(ops->context, c->text->current, title, TitleCapacity);
    s->textExpansionControl = savedExpansionControl;
    ops->drawCenteredText(ops->context, title, labels->originX + TitleX,
        labels->originY + TitleY, TitleWidth, s->titleFont, 0);
    MainMenuDrawForeground(c->renderer, c->menu, c->sound,
        c->gameMenuRects);
}

const char logoWindowMusicPath[] = "audio\\music\\setup.mp3";

void LogoWindowDraw(const MenuScreenContext *c)
{
    const MenuScreenState *s = c->screen;
    const MenuScreenOperations *ops = c->operations;
    const LabelRenderer *labels = c->renderer->labels;

    if (c->menu->digitalSoundOk &&
        !c->sound->isPlaying(c->sound->context, 0) && c->menu->musicEnabled)
        c->sound->play(c->sound->context, logoWindowMusicPath, 0, 0);
    ClearScreen(s);
    ops->drawSprite(ops->context, s->logoImage, labels->originX, labels->originY);
    ops->drawCenteredLanguageUi(ops->context, PromptGroup, PromptEntry,
        (s->windowWidth - PromptWidth) / 2, labels->originY + PromptY,
        PromptWidth, s->promptFont, PromptWhite, labels->originX, labels->originY);
}
