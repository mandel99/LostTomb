#include "ui/DispatchLeaf.h"
#include <string.h>

/* 0x004C5CC0 */
void WindowDispatchMode(const WindowModeDispatch *c)
{
    if (*c->mode != 0) c->modeNonzero();
    else c->modeZero();
}
