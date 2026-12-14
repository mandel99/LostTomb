#include "ui/MessageBox.h"

#include <stdio.h>
#include <string.h>

#define CHECK(x) do { if (!(x)) { fprintf(stderr, "line %d: %s\n", \
    __LINE__, #x); return 1; } } while (0)

typedef struct TestDraw {
    int32_t panelX, panelY, panelW, panelH;
    int32_t innerCalls, innerW, centeredCalls, labelCalls, buttonCalls;
    int32_t labels[9];
    uint32_t colors[9];
} TestDraw;

typedef struct TestModal {
    uint8_t *window;
    int32_t frameCalls, closeCalls;
} TestModal;

static int32_t Measure(void *data, const char *text, int32_t font)
{
    (void)data;
    return (int32_t)strlen(text) * font;
}

static void Panel(void *data, int32_t x, int32_t y, int32_t w, int32_t h)
{
    TestDraw *const draw = data;
    draw->panelX = x; draw->panelY = y; draw->panelW = w; draw->panelH = h;
}

static void Inner(void *data, int32_t x, int32_t y, int32_t w, int32_t h)
{
    TestDraw *const draw = data;
    ++draw->innerCalls; draw->innerW = w; (void)x; (void)y; (void)h;
}

static void Centered(void *data, const char *text, int32_t x, int32_t y,
    int32_t width, int32_t font)
{
    TestDraw *const draw = data;
    ++draw->centeredCalls;
    (void)text; (void)x; (void)y; (void)width; (void)font;
}

static void Label(void *data, int32_t group, int32_t entry, int32_t x,
    int32_t y, int32_t width, int32_t font)
{
    TestDraw *const draw = data;
    draw->labels[draw->labelCalls++] = entry;
    (void)group; (void)x; (void)y; (void)width; (void)font;
}

static void Button(void *data, int32_t x, int32_t y, int32_t width,
    int32_t height, uint32_t color)
{
    TestDraw *const draw = data;
    draw->colors[draw->buttonCalls++] = color;
    (void)x; (void)y; (void)width; (void)height;
}

static int32_t NoMessage(void *data) { (void)data; return 0; }
static int32_t DispatchMessage(void *data) { (void)data; return 1; }
static void WaitMessage(void *data) { (void)data; }
static int32_t ModalFrame(void *data, const char *title, const char *body,
    uint32_t type)
{
    TestModal *const modal = data;
    CHECK(*modal->window == UINT8_C(0x54));
    (void)title; (void)body; (void)type;
    return ++modal->frameCalls == 2 ? 7 : -1;
}
static void PostClose(void *data) { ++((TestModal *)data)->closeCalls; }

int main(void)
{
    TestDraw draw = {0};
    MessageBoxState state = {0};
    const MessageBoxOperations ops = {
        &draw, Measure, Panel, Inner, Centered, Label, Button
    };

    state.screenWidth = 640; state.screenHeight = 480;
    state.titleFont = 2; state.bodyFont = 1; state.titleDrawFont = 3;
    state.focusedButton = 2;
    CHECK(MessageBoxDraw(&state, &ops, "Title", "Body", 4) == -1);
    CHECK(state.buttonCount == 2);
    CHECK(state.buttons[0].result == 6 && state.buttons[1].result == 7);
    CHECK(draw.panelX == 305 && draw.panelY == 190);
    CHECK(draw.panelW == 3 && draw.panelH == 7);
    CHECK(draw.innerCalls == 1 && draw.innerW == 2 &&
        draw.centeredCalls == 2);
    CHECK(draw.labelCalls == 2 && draw.labels[0] == 1 && draw.labels[1] == 0);
    CHECK(draw.buttonCalls == 2 && draw.colors[0] == 0 &&
        draw.colors[1] == UINT32_C(0xf800));
    CHECK(state.buttons[0].left == 310 && state.buttons[0].top == 260);
    CHECK(state.buttons[1].right == 330 && state.buttons[1].bottom == 285);
    MessageBoxSelect(&state, 0);
    CHECK(MessageBoxDraw(&state, &ops, "Title", "Body", 4) == 6);
    MessageBoxSelect(&state, 1);
    CHECK(MessageBoxDraw(&state, &ops, "Title", "Body", 4) == 7);

    {
        uint8_t window = 0, redraw = 0, closePending = 1;
        uint32_t unavailable = 0, ready = 1;
        TestModal modal = {&window, 0, 0};
        MessageBoxModalState modalState = {
            &state, &window, &redraw, &closePending, &unavailable, &ready
        };
        const MessageBoxModalOperations modalOps = {
            &modal, NoMessage, DispatchMessage, WaitMessage,
            ModalFrame, PostClose
        };
        CHECK(MessageBoxShow(&modalState, &modalOps,
            "Title", "Body", 4) == 7);
        CHECK(window == 0 && redraw == 1 && closePending == 0);
        CHECK(modal.frameCalls == 2 && modal.closeCalls == 1);
    }
    return 0;
}
