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
#endif
