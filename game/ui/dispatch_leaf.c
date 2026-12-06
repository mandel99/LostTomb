#include "pharaoh/ui/dispatch_leaf.h"
#include <string.h>

/* 0x004C5CC0 */
void pharaoh_window_dispatch_mode(const PharaohWindowModeDispatch *c)
{
    if (*c->mode != 0) c->mode_nonzero();
    else c->mode_zero();
}
