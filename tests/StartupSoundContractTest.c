#include "platform/WindowsSound.h"
#include "runtime/VideoPlayer.h"
#include <stdio.h>
#include <string.h>

static int trace[32], used, bad, playing;
static void Event(int value) { trace[used++] = value; }
static uint32_t WINAPI SampleStatus(uint32_t sample)
{ if (sample != 42) bad = 1; return playing ? 4u : 2u; }
static void WINAPI SampleEnd(uint32_t sample) { if (sample != 42) bad = 1; Event(1); }
static void WINAPI SampleInit(uint32_t sample) { if (sample != 42) bad = 1; Event(2); }
static int32_t WINAPI SampleFile(uint32_t sample, const void *data, int32_t flags)
{ if (sample != 42 || data == NULL || flags != 0) bad = 1; Event(3); return 1; }
static void WINAPI SampleLoops(uint32_t sample, int32_t value)
{ if (sample != 42 || value != 1) bad = 1; Event(4); }
static void WINAPI SamplePan(uint32_t sample, int32_t value)
{ if (sample != 42 || value != 64) bad = 1; Event(5); }
static void WINAPI SampleVolume(uint32_t sample, int32_t value)
{ if (sample != 42 || value != 100) bad = 1; Event(6); }
static void WINAPI SampleStart(uint32_t sample) { if (sample != 42) bad = 1; Event(7); }
static void CloseStream(void *data, uint32_t stream)
{ (void)data; Event((int)stream); }
static void MovieDevice(void *data, uint32_t device)
{ (void)data; if (device != 42) bad = 1; Event(4); }
static MovieProbeFile *Probe(void *data, const char *filename, const char *mode)
{ (void)data; (void)filename; (void)mode; return NULL; }
static void *MovieOpen(void *data, const char *filename, uint32_t flags)
{ (void)data; (void)filename; if (flags != 0) bad = 1; Event(5); return NULL; }
static void MovieError(void *data, const char *text)
{ (void)data; if (strcmp(text, "Unable to load BINK!\n") != 0) bad = 1; }

static int musicRunning, musicOpenFails;
static uint32_t MusicOpen(void *data, uint32_t driver, const char *filename, int32_t flags)
{
    (void)data;
    if (driver != 42 || flags != 0 || strcmp(filename, "audio\\music\\setup.mp3")) bad = 1;
    Event(11); return musicOpenFails ? 0u : 77u;
}
static int32_t MusicStatus(void *data, uint32_t stream)
{ (void)data; if (stream != 77) bad = 1; Event(15); return musicRunning ? 4 : 2; }
static void MusicLoops(void *data, uint32_t stream, uint32_t loops)
{ (void)data; if (stream != 77 || loops != 0) bad = 1; Event(12); }
static void MusicVolume(void *data, uint32_t stream, int32_t volume)
{ (void)data; if (stream != 77 || volume != 37) bad = 1; Event(13); }
static void MusicStart(void *data, uint32_t stream)
{ (void)data; if (stream != 77) bad = 1; Event(14); musicRunning = 1; }
static void MusicClose(void *data, uint32_t stream)
{ (void)data; if (stream != 77) bad = 1; Event(16); }

static int TestMenuMusic(void)
{
    WindowsSound sound = { 0 };
    sound.ready = 1; sound.state.waveDevice = 42;
    sound.streamOperations.ailOpenStream = MusicOpen;
    sound.streamOperations.ailStreamStatus = MusicStatus;
    sound.streamOperations.ailSetStreamLoopCount = MusicLoops;
    sound.streamOperations.ailSetStreamVolume = MusicVolume;
    sound.streamOperations.ailStartStream = MusicStart;
    sound.streamOperations.ailCloseStream = MusicClose;
    used = 0;
    WindowsSoundMenuMusic(&sound, 0, 37);
    if (used != 0) return 10;
    WindowsSoundMenuMusic(&sound, 1, 37);
    const int first[] = { 11, 12, 13, 14 };
    if (bad || used != 4 || memcmp(trace, first, sizeof(first))) return 11;
    used = 0;
    WindowsSoundMenuMusic(&sound, 1, 37);
    if (bad || used != 1 || trace[0] != 15) return 12;
    used = 0;
    WindowsSoundMenuMusic(&sound, 0, 37);
    if (bad || used != 1 || trace[0] != 15) return 13;
    used = 0; sound.ready = 0;
    WindowsSoundMenuMusic(&sound, 1, 37);
    if (used != 0) return 14;
    used = 0; sound.ready = 1; musicRunning = 0;
    WindowsSoundMenuMusic(&sound, 1, 37);
    const int replay[] = { 15, 16, 11, 12, 13, 14 };
    if (bad || used != 6 || memcmp(trace, replay, sizeof(replay))) return 15;
    used = 0; musicRunning = 0; musicOpenFails = 1;
    WindowsSoundMenuMusic(&sound, 1, 37);
    const int failed[] = { 15, 16, 11 };
    if (bad || used != 3 || memcmp(trace, failed, sizeof(failed)) ||
        sound.state.streamHandles[0] != 0) return 16;
    return 0;
}

int main(void)
{
    WindowsSound sound = { 0 };
    uint32_t sample = 42;
    char data = 0;
    sound.ready = 1; sound.buttonData = &data; sound.state.sampleHandles = &sample;
    sound.sampleStatus = SampleStatus; sound.sampleEnd = SampleEnd;
    sound.sampleInit = SampleInit; sound.sampleFile = SampleFile;
    sound.sampleLoops = SampleLoops; sound.samplePan = SamplePan;
    sound.sampleVolume = SampleVolume; sound.sampleStart = SampleStart;
    WindowsSoundButton(&sound, 100);
    const int expectedButton[] = { 1, 2, 3, 4, 5, 6, 7 };
    if (bad || used != 7 || memcmp(trace, expectedButton, sizeof(expectedButton))) return 1;
    playing = 1; WindowsSoundButton(&sound, 100);
    if (used != 7) return 2;

    VideoPlayer player = { 0 };
    VideoRuntimeState runtime = { 0 };
    VideoOpenOperations open = { 0 };
    DigitalSoundStreamCloseOperations streams = { 0 };
    sound.state.waveDevice = 42;
    sound.state.streamHandles[0] = 1; sound.state.streamHandles[1] = 2;
    sound.state.streamHandles[2] = 3;
    streams.ailCloseStream = CloseStream;
    open.soundManagerActive = 1; open.soundManager = &sound.state;
    open.soundOperations = &streams; open.setMovieSoundDevice = MovieDevice;
    open.openProbeFile = Probe; open.binkOpen = MovieOpen;
    open.outputDebugString = MovieError;
    used = 0;
    if (VideoPlayerPlay(&player, &runtime, "intro.bik", 0, 0, &open) != 0) return 3;
    const int expectedBink[] = { 1, 3, 2, 4, 5 };
    if (bad || used != 5 || memcmp(trace, expectedBink, sizeof(expectedBink))) return 4;
    const int musicResult = TestMenuMusic();
    if (musicResult != 0) return musicResult;
    puts("PASS: button/Bink contracts and 7 menu-music cases: gating, loop=0, volume, continuation, replay, open failure");
    return 0;
}
