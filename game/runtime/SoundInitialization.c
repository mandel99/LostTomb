#include "runtime/SoundInitialization.h"

void SoundInitialize(
    const SoundInitializationContext *context)
{
    SoundInitializationState *state = context->state;
    const SoundInitializationOperations *operations =
        context->operations;

    *state->digitalOutputResult =
        DigitalSoundDeviceInitialize(context->digitalSound);
    (void)SoundFileTableResize(context->soundFileTable,
        SoundInitializationFileCapacity, context->fileMemory);
    MusicManagerSetEnabled(context->musicManager, 0);
    operations->loadMusicConfiguration(operations->userData,
        context->musicManager);
    MusicManagerSelectPopulationRange(context->musicManager,
        context->musicCategory, context->cityPopulation,
        SoundInitializationForceTrackSelection);
    *state->postConfigurationSentinel = -1;
    operations->registerObjectSoundFiles(operations->userData);
    operations->registerEnvironmentSoundFiles(operations->userData);
    SoundEffectFilesInitialize(context->interfaceSoundFileIds,
        context->interfaceSoundFileLoadContext);
    operations->registerFigureSoundFiles(operations->userData);
}
