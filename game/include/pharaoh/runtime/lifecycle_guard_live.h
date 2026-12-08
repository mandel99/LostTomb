#ifndef PHARAOH_LIFECYCLE_GUARD_LIVE_H
#define PHARAOH_LIFECYCLE_GUARD_LIVE_H
/* A host must invoke cleanup on exceptional unwind, not on normal completion,
   then propagate the original exception. Cleanup may itself throw under the
   native C++ EH policy. No synthetic fs:[0] or stack frame is installed here. */
typedef void (*PharaohLifecycleAction)(void *frame);
typedef struct PharaohLifecycleGuardLive {
    void *user_data;
    void (*run)(void *user_data, PharaohLifecycleAction body,
                PharaohLifecycleAction cleanup, void *frame);
} PharaohLifecycleGuardLive;
/* Runs body only: C code raises no exceptions, so the unwind cleanup never
   runs. A guard for hosts without native exception unwinding. */
void pharaoh_lifecycle_guard_run_direct(void *user_data,
    PharaohLifecycleAction body, PharaohLifecycleAction cleanup, void *frame);
#endif
