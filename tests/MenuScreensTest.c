#include "ui/MenuScreens.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(x) do { if (!(x)) { fprintf(stderr, "line %d: %s\n", __LINE__, #x); exit(1); } } while (0)
static char trace[64];
static size_t used;
static int playing;
static MenuScreenState screen;
static void Event(char c) { trace[used++] = c; trace[used] = 0; }
void TextSelect(TextSelection *s, int32_t group, int32_t entry)
{ CHECK(group == 293 && entry == 5); s->current = "title"; Event('T'); }
void MainMenuDrawForeground(const MenuRenderer *r,
    const MainMenuState *s, const MainMenuSound *a, const MenuRect *rects)
{ (void)r; (void)s; (void)a; (void)rects; CHECK(screen.textExpansionControl == 17); Event('F'); }
static void Sprite(void *c, int32_t image, int32_t x, int32_t y)
{ (void)c; CHECK(image == 11 || image == 12); CHECK(x == 8 && y == 10); CHECK(screen.screenPixels[0] == 0); Event('S'); }
static void Panel(void *c, int32_t x, int32_t y, int32_t w, int32_t h)
{ (void)c; CHECK(x == 136 && y == 50 && w == 24 && h == 21); Event('P'); }
static void Expand(void *c, const char *s, char *d, int32_t n)
{ (void)c; CHECK(!strcmp(s,"title") && n == 200); CHECK(screen.textExpansionControl == 0); memcpy(d,"expanded",sizeof("expanded")); Event('E'); }
static void Title(void *c, const char *s, int32_t x, int32_t y, int32_t w, int32_t f, int32_t color)
{ (void)c; CHECK(!strcmp(s,"expanded")); CHECK(x == 148 && y == 70 && w == 368 && f == 13 && color == 0); CHECK(screen.textExpansionControl == 17); Event('D'); }
static void Prompt(void *c, int32_t g, int32_t e, int32_t x, int32_t y,
    int32_t w, int32_t f, int32_t color, int32_t ox, int32_t oy)
{ (void)c; CHECK(g == 13 && e == 7 && x == 240 && y == 472 && w == 320 && f == 14 && color == 65535 && ox == 8 && oy == 10); Event('L'); }
static int32_t IsPlaying(void *c, int32_t channel)
{ (void)c; CHECK(channel == 0); Event('Q'); return playing; }
static void Play(void *c, const char *path, int32_t channel, int32_t flags)
{ (void)c; CHECK(!strcmp(path,"audio\\music\\setup.mp3") && channel == 0 && flags == 0); Event('M'); }
static void Update(void *c, int32_t mode)
{ (void)c; (void)mode; CHECK(0); }

int main(void)
{
    uint16_t pixels[8];
    LabelRenderer labels = {0};
    MenuRenderer renderer = {0};
    MainMenuState menu = {0};
    TextSelection selection = {0};
    MainMenuSound sound = {NULL, Update, IsPlaying, Play};
    MenuScreenOperations ops = {NULL, Sprite, Panel, Expand, Title, Prompt};
    MenuScreenContext c = {&screen, &selection, &renderer, &menu, &sound, &ops, NULL};
    int redraw, digital, music, busy, i;
    labels.originX = 8; labels.originY = 10; renderer.labels = &labels;
    screen.screenPixels = pixels; screen.screenWidth = 3; screen.screenHeight = 2;
    screen.windowWidth = 800; screen.backgroundImage = 11; screen.logoImage = 12;
    screen.titleFont = 13; screen.promptFont = 14; screen.textExpansionControl = 17;
    for (redraw = 0; redraw < 3; ++redraw) {
        for (i = 0; i < 8; ++i) pixels[i] = 123;
        screen.redrawRequest = (uint8_t)redraw; used = 0;
        MainMenuDrawBackground(&c);
        CHECK(!strcmp(trace, redraw == 1 ? "SPTEDF" : "PTEDF"));
        for (i = 0; i < 8; ++i) CHECK(pixels[i] == (redraw == 1 && i < 6 ? 0 : 123));
    }
    for (digital = 0; digital < 2; ++digital) for (music = 0; music < 2; ++music)
        for (busy = 0; busy < 2; ++busy) {
            menu.digitalSoundOk = digital; menu.musicEnabled = (uint8_t)music;
            playing = busy; used = 0;
            LogoWindowDraw(&c);
            CHECK(!strcmp(trace, !digital ? "SL" : music && !busy ? "QMSL" : "QSL"));
        }
    puts("menu screens: 3 redraw cases and 8 music cases passed (controlled C endpoints)");
    return 0;
}
