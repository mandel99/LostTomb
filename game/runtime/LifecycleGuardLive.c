#include "runtime/LifecycleGuardLive.h"

void LifecycleGuardRunDirect(void *userData,
    LifecycleAction body, LifecycleAction cleanup, void *frame)
{
    (void)userData;
    (void)cleanup;
    body(frame);
}
