#include "pharaoh/runtime/lifecycle_guard_live.h"

void pharaoh_lifecycle_guard_run_direct(void *user_data,
    PharaohLifecycleAction body, PharaohLifecycleAction cleanup, void *frame)
{
    (void)user_data;
    (void)cleanup;
    body(frame);
}
