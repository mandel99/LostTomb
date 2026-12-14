#include "runtime/ApplicationGameShutdown.h"

enum {
    ApplicationGameShutdownInterfaceFlags = 1
};

static void DisposeOwnedInterface(
    ShutdownOwnedInterface **interfaceSlot,
    const ApplicationGameShutdownOperations *operations)
{
    ShutdownOwnedInterface *const interfaceObject = *interfaceSlot;

    if (interfaceObject != 0) {
        operations->disposeInterface(operations->userData,
            interfaceObject, ApplicationGameShutdownInterfaceFlags);
        *interfaceSlot = 0;
    }
}

void ApplicationGameShutdown(
    const ApplicationGameShutdownContext *context)
{
    DisposeOwnedInterface(context->firstInterfaceSlot,
        context->interfaceOperations);
    DisposeOwnedInterface(context->secondInterfaceSlot,
        context->interfaceOperations);
    SpriteAuxiliaryReleaseSlot(context->spriteAuxiliarySlot,
        context->auxiliaryOperations);
    SpriteLibrariesReset(context->spriteLibraries,
        context->spritePixelContext);
}
