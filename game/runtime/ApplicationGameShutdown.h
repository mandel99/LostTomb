#pragma once

#include "assets/SpriteAuxiliary.h"
#include "assets/SpriteLibraries.h"

#include <stdint.h>

typedef struct ShutdownOwnedInterface ShutdownOwnedInterface;

typedef struct ApplicationGameShutdownOperations {
    void *userData;
    void (*disposeInterface)(void *userData,
        ShutdownOwnedInterface *interfaceObject, int32_t flags);
} ApplicationGameShutdownOperations;

typedef struct ApplicationGameShutdownContext {
    ShutdownOwnedInterface **firstInterfaceSlot;
    ShutdownOwnedInterface **secondInterfaceSlot;
    const ApplicationGameShutdownOperations *interfaceOperations;
    SpriteAuxiliary **spriteAuxiliarySlot;
    const SpriteAuxiliaryReleaseOperations *auxiliaryOperations;
    SpriteLibraryResetState *spriteLibraries;
    const SpritePixelLoadContext *spritePixelContext;
} ApplicationGameShutdownContext;

/* Typed translation of 0x004E63B0. The two native interface types are
   unidentified; only their first vtable method and its flag are established. */
void ApplicationGameShutdown(
    const ApplicationGameShutdownContext *context);
