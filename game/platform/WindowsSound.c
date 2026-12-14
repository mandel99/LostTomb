#include "platform/WindowsSound.h"
#include "ui/FrontMenuRender.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

_Static_assert(sizeof(DigitalSoundVersionInfo) == sizeof(OSVERSIONINFOA),
    "native GetVersionExA record");
static int32_t WindowsVersion(void *data, DigitalSoundVersionInfo *info)
{
    (void)data;
#pragma warning(push)
#pragma warning(disable:4996)
    return GetVersionExA((OSVERSIONINFOA *)(void *)info) != 0;
#pragma warning(pop)
}
static void Startup(void *data) { (void)((WindowsSound *)data)->startup(); }
static int32_t Preference(void *data, uint32_t id, uint32_t value)
{ return ((WindowsSound *)data)->preference(id, value); }
static int32_t WaveOpen(void *data, uint32_t *driver, uint32_t device,
    uint32_t flags, const DigitalSoundWaveFormat *format)
{
    (void)device;
    return ((WindowsSound *)data)->waveOpen(driver, NULL, flags, format);
}
static void DebugText(void *data, const char *text)
{ (void)data; OutputDebugStringA(text); }
static void *Allocate(void *data, uint32_t bytes)
{ (void)data; return calloc(1, bytes); }
static void Deallocate(void *data, void *pointer)
{ (void)data; free(pointer); }
static uint32_t SampleAllocate(void *data, uint32_t driver)
{ return ((WindowsSound *)data)->sampleAllocate(driver); }
static void SampleRelease(void *data, uint32_t sample)
{ if (sample != 0) ((WindowsSound *)data)->sampleRelease(sample); }
static void EndSample(void *data, uint32_t sample)
{ ((WindowsSound *)data)->sampleEnd(sample); }
static void EndSpatialSample(void *data, uint32_t sample)
{ ((WindowsSound *)data)->spatialSampleEnd(sample); }
static void FreeLockedMemory(void *data, uint32_t memory)
{ ((WindowsSound *)data)->memoryFreeLocked((void *)(uintptr_t)memory); }
static int32_t SampleStatus(void *data, uint32_t sample)
{ return (int32_t)((WindowsSound *)data)->sampleStatus(sample); }
static uint32_t ReadSampleFile(void *data, const char *name, uint32_t flags)
{
    return (uint32_t)(uintptr_t)((WindowsSound *)data)->fileRead(
        name,(int32_t)flags);
}
static void InitializeSample(void *data, uint32_t sample)
{ ((WindowsSound *)data)->sampleInit(sample); }
static void SetSampleFile(void *data, uint32_t sample,
    uint32_t memory, uint32_t flags)
{
    (void)((WindowsSound *)data)->sampleFile(
        sample,(const void *)(uintptr_t)memory,(int32_t)flags);
}
static void SetSampleLoops(void *data, uint32_t sample, uint32_t loops)
{ ((WindowsSound *)data)->sampleLoops(sample,(int32_t)loops); }
static void SetSamplePan(void *data, uint32_t sample, uint32_t pan)
{ ((WindowsSound *)data)->samplePan(sample,(int32_t)pan); }
static void SetSampleVolume(void *data, uint32_t sample, uint32_t volume)
{ ((WindowsSound *)data)->sampleVolume(sample,(int32_t)volume); }
static void SetSampleReverb(void *data, uint32_t sample,
    uint32_t level, uint32_t reflect, uint32_t decay)
{ ((WindowsSound *)data)->sampleReverb(sample,level,reflect,decay); }
static void StartSample(void *data, uint32_t sample)
{ ((WindowsSound *)data)->sampleStart(sample); }
static void CloseStream(void *data, uint32_t stream)
{ if (stream != 0) ((WindowsSound *)data)->streamClose(stream); }
static uint32_t OpenStream(void *data, uint32_t driver, const char *file, int32_t flags)
{ return ((WindowsSound *)data)->streamOpen(driver, file, flags); }
static int32_t StreamStatus(void *data, uint32_t stream)
{ return ((WindowsSound *)data)->streamStatus(stream); }
static int32_t StreamVolume(void *data, uint32_t stream)
{ return ((WindowsSound *)data)->streamVolume(stream); }
static void SetStreamVolume(void *data, uint32_t stream, int32_t volume)
{ ((WindowsSound *)data)->streamSetVolume(stream, volume); }
static void StreamLoops(void *data, uint32_t stream, uint32_t loops)
{ ((WindowsSound *)data)->streamLoops(stream, loops); }
static void StartStream(void *data, uint32_t stream)
{ ((WindowsSound *)data)->streamStart(stream); }

static int32_t MenuMusicPlaying(void *data, int32_t channel)
{
    WindowsSound *const sound = data;
    return DigitalSoundStreamIsPlaying(&sound->state,
        (uint32_t)channel, &sound->streamOperations);
}
static void MenuMusicPlay(void *data, const char *filename, int32_t channel,
    int32_t loops)
{
    WindowsSound *const sound = data;
    (void)DigitalSoundStreamPlay(&sound->state, filename,
        (uint32_t)channel, (uint32_t)loops, &sound->streamOperations);
}

void WindowsSoundMenuMusic(WindowsSound *sound,
    int32_t enabled, int32_t volume)
{
    const MainMenuSound menuSound = {
        sound, NULL, MenuMusicPlaying, MenuMusicPlay };
    sound->state.streamMusicVolume = volume;
    FrontMenuUpdateMusic(sound->ready, enabled, &menuSound);
}

void WindowsSoundEffect(WindowsSound *sound,
    SoundEffectRequestState *requestState, int32_t effectSlot)
{
    const DigitalSoundDeviceContext player={
        &sound->state,&sound->deviceOperations};
    SoundEffectRequestPlay(requestState,&player,effectSlot);
}

int32_t WindowsSoundOpen(WindowsSound *sound)
{
    memset(sound, 0, sizeof(*sound));
    sound->module = LoadLibraryA("mss32.dll");
    if (sound->module == NULL) return 0;
#define BIND(field, symbol) do { \
    FARPROC entry = GetProcAddress(sound->module, symbol); \
    if (entry == NULL) goto failed; \
    memcpy(&sound->field, &entry, sizeof(sound->field)); \
} while (0)
    BIND(startup, "_AIL_startup@0");
    BIND(shutdown, "_AIL_shutdown@0");
    BIND(preference, "_AIL_set_preference@8");
    BIND(waveOpen, "_AIL_waveOutOpen@16");
    BIND(waveClose, "_AIL_waveOutClose@4");
    BIND(sampleAllocate, "_AIL_allocate_sample_handle@4");
    BIND(sampleRelease, "_AIL_release_sample_handle@4");
    BIND(sampleInit, "_AIL_init_sample@4");
    BIND(sampleFile, "_AIL_set_sample_file@12");
    BIND(sampleVolume, "_AIL_set_sample_volume@8");
    BIND(samplePan, "_AIL_set_sample_pan@8");
    BIND(sampleLoops, "_AIL_set_sample_loop_count@8");
    BIND(sampleStart, "_AIL_start_sample@4");
    BIND(sampleStatus, "_AIL_sample_status@4");
    BIND(sampleEnd, "_AIL_end_sample@4");
    BIND(spatialSampleEnd, "_AIL_end_3D_sample@4");
    BIND(fileRead, "_AIL_file_read@8");
    BIND(memoryFreeLocked, "_AIL_mem_free_lock@4");
    BIND(sampleReverb, "_AIL_set_sample_reverb@16");
    BIND(streamClose, "_AIL_close_stream@4");
    BIND(streamOpen, "_AIL_open_stream@12");
    BIND(streamStatus, "_AIL_stream_status@4");
    BIND(streamVolume, "_AIL_stream_volume@4");
    BIND(streamSetVolume, "_AIL_set_stream_volume@8");
    BIND(streamLoops, "_AIL_set_stream_loop_count@8");
    BIND(streamStart, "_AIL_start_stream@4");
#undef BIND
    sound->deviceOperations.userData = sound;
    sound->deviceOperations.getWindowsVersion = WindowsVersion;
    sound->deviceOperations.ailStartup = Startup;
    sound->deviceOperations.ailSetPreference = Preference;
    sound->deviceOperations.waveOutOpen = WaveOpen;
    sound->deviceOperations.outputDebugString = DebugText;
    sound->deviceOperations.allocateBytes = Allocate;
    sound->deviceOperations.deallocateBytes = Deallocate;
    sound->deviceOperations.allocateSampleHandle = SampleAllocate;
    sound->deviceOperations.releaseSampleHandle = SampleRelease;
    sound->deviceOperations.endSample = EndSample;
    sound->deviceOperations.endSpatialSample = EndSpatialSample;
    sound->deviceOperations.freeLockedMemory = FreeLockedMemory;
    sound->deviceOperations.sampleStatus = SampleStatus;
    sound->deviceOperations.fileRead = ReadSampleFile;
    sound->deviceOperations.initializeSample = InitializeSample;
    sound->deviceOperations.setSampleFile = SetSampleFile;
    sound->deviceOperations.setSampleLoopCount = SetSampleLoops;
    sound->deviceOperations.setSamplePan = SetSamplePan;
    sound->deviceOperations.setSampleVolume = SetSampleVolume;
    sound->deviceOperations.setSampleReverb = SetSampleReverb;
    sound->deviceOperations.startSample = StartSample;
    sound->state.sampleRate = 22050;
    sound->state.bitsPerSampleSource = 16;
    sound->state.channels = 2;
    sound->state.streamMusicVolume = 100;
    sound->state.sampleVolume = 100;
    sound->state.streamSpeechVolume = 100;
    sound->state.streamCityVolume = 100;
    const DigitalSoundDeviceContext device = {
        &sound->state, &sound->deviceOperations };
    if (DigitalSoundDeviceInitialize(&device) == 0) goto failed;
    sound->ready = 1;
    sound->streamOperations.userData = sound;
    sound->streamOperations.ailCloseStream = CloseStream;
    sound->streamOperations.ailOpenStream = OpenStream;
    sound->streamOperations.ailStreamStatus = StreamStatus;
    sound->streamOperations.ailStreamVolume = StreamVolume;
    sound->streamOperations.ailSetStreamVolume = SetStreamVolume;
    sound->streamOperations.ailSetStreamLoopCount = StreamLoops;
    sound->streamOperations.ailStartStream = StartStream;
    FILE *file = NULL;
    if (fopen_s(&file, "audio\\wavs\\button.wav", "rb") == 0 && file != NULL) {
        if (fseek(file, 0, SEEK_END) == 0) {
            const long bytes = ftell(file);
            if (bytes > 0 && fseek(file, 0, SEEK_SET) == 0) {
                sound->buttonData = malloc((size_t)bytes);
                if (sound->buttonData != NULL &&
                    fread(sound->buttonData, 1, (size_t)bytes, file) != (size_t)bytes) {
                    free(sound->buttonData);
                    sound->buttonData = NULL;
                }
            }
        }
        (void)fclose(file);
    }
    return 1;
failed:
    WindowsSoundClose(sound);
    return 0;
}

void WindowsSoundButton(WindowsSound *sound, int32_t volume)
{
    if (sound->ready == 0 || sound->buttonData == NULL ||
        sound->state.sampleHandles == NULL) return;
    const uint32_t sample = sound->state.sampleHandles[0];
    if (sample == 0) return;
    /* Native 0055F0E8 suppresses an already playing request with the same
       file and match tag. This boot adapter owns only the button sample. */
    if (sound->sampleStatus(sample) == 4) return;
    sound->sampleEnd(sample);
    sound->sampleInit(sample);
    if (sound->sampleFile(sample, sound->buttonData, 0) == 0) return;
    if (volume < 0) volume = 0;
    if (volume > 100) volume = 100;
    sound->sampleLoops(sample, SoundEffectRequestLoopCount);
    sound->samplePan(sample, SoundEffectRequestPanCenter);
    /* Native 0055F0E8 forwards the request volume to Miles unchanged. */
    sound->sampleVolume(sample, volume);
    sound->sampleStart(sample);
}

void WindowsSoundClose(WindowsSound *sound)
{
    if (sound->module == NULL) return;
    for (uint32_t i = 0; i < 3; ++i) {
        if (sound->state.streamHandles[i] != 0)
            DigitalSoundStreamClose(&sound->state, i,
                &sound->streamOperations);
    }
    if (sound->state.sampleHandles != NULL) {
        for (int32_t i = 0; i < sound->state.sampleCount; ++i) {
            const uint32_t sample = sound->state.sampleHandles[i];
            if (sample != 0) {
                sound->sampleEnd(sample);
                sound->sampleRelease(sample);
            }
        }
    }
    if (sound->state.cacheEntries != NULL && sound->memoryFreeLocked != NULL) {
        for (int32_t i=0;i<sound->state.sampleCount;++i) {
            const uint32_t memory=sound->state.cacheEntries[i].lockedData;
            if (memory!=0) sound->memoryFreeLocked((void *)(uintptr_t)memory);
        }
    }
    if (sound->state.waveDevice != 0) sound->waveClose(sound->state.waveDevice);
    if (sound->shutdown != NULL && sound->deviceOperations.userData != NULL)
        sound->shutdown();
    free(sound->state.sampleHandles);
    free(sound->state.auxiliaryHandles);
    free(sound->state.samples);
    free(sound->state.cacheEntries);
    free(sound->buttonData);
    FreeLibrary(sound->module);
    memset(sound, 0, sizeof(*sound));
}
