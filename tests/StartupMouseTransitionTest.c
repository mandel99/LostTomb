#include "platform/WindowsStartupDispatch.h"
#include <stdio.h>

#define CHECK(condition) do { if (!(condition)) return __LINE__; } while (0)

int main(void)
{
    WindowsStartupDispatch dispatch = { 0 };
    dispatch.refresh.currentWindowId = 0x3c;
    /* Bink consumes the down event while skipping. Its orphan release must
       leave the newly selected intro screen waiting. */
    WindowsStartupDispatchMouse(&dispatch, WM_LBUTTONUP, 0);
    CHECK(dispatch.input.mouseLeftWentUp == 0);
    CHECK(dispatch.input.videoInputFlagA == 0);

    WindowsStartupDispatchMouse(&dispatch, WM_LBUTTONDOWN, 0);
    WindowsStartupDispatchMouse(&dispatch, WM_LBUTTONUP, 0);
    CHECK(dispatch.input.mouseLeftWentUp == 1);
    CHECK(dispatch.input.videoInputFlagA == 1);
    dispatch.input.mouseLeftWentUp = 0;
    dispatch.input.videoInputFlagA = 0;

    dispatch.refresh.currentWindowId = 0x13;
    WindowsStartupDispatchMouse(&dispatch, WM_LBUTTONDOWN, 0);
    dispatch.refresh.currentWindowId = 0x3c;
    WindowsStartupDispatchMouse(&dispatch, WM_LBUTTONUP, 0);
    CHECK(dispatch.input.mouseLeftWentUp == 0);
    CHECK(dispatch.input.videoInputFlagA == 0);

    WindowsStartupDispatchMouse(&dispatch, WM_RBUTTONUP, 0);
    CHECK(dispatch.input.mouseRightWentUp == 0);
    WindowsStartupDispatchMouse(&dispatch, WM_RBUTTONDOWN, 0);
    WindowsStartupDispatchMouse(&dispatch, WM_RBUTTONUP, 0);
    CHECK(dispatch.input.mouseRightWentUp == 1);
    CHECK(dispatch.input.videoInputFlagB == 1);
    puts("PASS: orphan release, new click, held transition, right click");
    return 0;
}
