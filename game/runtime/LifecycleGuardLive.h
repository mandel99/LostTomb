#pragma once
/* A host must invoke cleanup on exceptional unwind, not on normal completion,
   then propagate the original exception. Cleanup may itself throw under the
   native C++ EH policy. No synthetic fs:[0] or stack frame is installed here. */
typedef void (*LifecycleAction)(void *frame);
typedef struct LifecycleGuardLive {
    void *userData;
    void (*run)(void *userData, LifecycleAction body,
                LifecycleAction cleanup, void *frame);
} LifecycleGuardLive;
/* Runs body only: C code raises no exceptions, so the unwind cleanup never
   runs. A guard for hosts without native exception unwinding. */
void LifecycleGuardRunDirect(void *userData,
    LifecycleAction body, LifecycleAction cleanup, void *frame);
