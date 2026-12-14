#include "ui/FrontMenuAction.h"

#include <stdio.h>

#define CHECK(x) do { if (!(x)) { fprintf(stderr, "line %d\n", __LINE__); \
    return 1; } } while (0)

typedef struct TestContext { int32_t result, step, failed; } TestContext;
#define EXPECT(context, x) do { if (!(x)) (context)->failed = 1; } while (0)
static void Stop(void *data)
{ TestContext *const c = data; EXPECT(c, ++c->step == 1); }
static const char *Body(void *data, int32_t group, int32_t entry)
{ TestContext *const c = data; EXPECT(c, ++c->step == 2); EXPECT(c, group == 5 && entry == 0); return "body"; }
static const char *Title(void *data, int32_t group, int32_t entry)
{ TestContext *const c = data; EXPECT(c, ++c->step == 3); EXPECT(c, group == 5 && entry == 1); return "title"; }
static int32_t Show(void *data, const char *titleText,
    const char *bodyText, uint32_t type)
{
    TestContext *const context = data;
    EXPECT(context, ++context->step == 4); EXPECT(context, type == 4);
    EXPECT(context, titleText[0] == 't' && bodyText[0] == 'b');
    return context->result;
}

int main(void)
{
    uint8_t mouse = 3, close = 0, redraw = 0;
    FrontMenuExitState state = {&mouse, &close, &redraw};
    TestContext context = {7, 0, 0};
    const FrontMenuExitOperations operations = {
        &context, Stop, Body, Title, Show
    };
    FrontMenuConfirmExit(&state, &operations);
    CHECK(mouse == 0 && close == 0 && redraw == 0 && context.step == 4 &&
        context.failed == 0);
    mouse = 3; context.result = 6; context.step = 0; context.failed = 0;
    FrontMenuConfirmExit(&state, &operations);
    CHECK(mouse == 0 && close == 1 && redraw == 1 && context.step == 4 &&
        context.failed == 0);
    return 0;
}
