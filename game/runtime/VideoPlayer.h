#pragma once

#include <stdint.h>
#include "runtime/DigitalSoundStream.h"

enum VideoSoundStreamId {
    VideoStreamMusic = 0,
    VideoStreamSpeech = 1,
    VideoStreamCity = 2
};

typedef struct VideoPlayer {
    uint32_t savedMode;
    uint8_t stopped;
    uint8_t reserved[3];
    void *window;
    void *buffer;
    void *movie;
    int32_t x;
    int32_t y;
} VideoPlayer;

typedef struct VideoPlayerBackend {
    void *userData;
    void (*closeMovie)(void *userData, void *movie); /* IAT 0x0056F25C */
    void (*closeBuffer)(void *userData, void *buffer); /* IAT 0x0056F260 */
} VideoPlayerBackend;

typedef struct BinkMovieHeader {
    uint32_t width;
    uint32_t height;
    uint32_t reserved08;
    uint32_t reserved0c;
    uint32_t frameCount;
    uint32_t frameNumber;
} BinkMovieHeader;

typedef struct VideoMessage {
    void *window;
    uint32_t messageId;
    uintptr_t wparam;
    intptr_t lparam;
    uint32_t time;
    int32_t pointX;
    int32_t pointY;
} VideoMessage;

typedef struct VideoRuntimeState {
    uint8_t *displayMode; /* 0x00E38DDA */
    uint8_t *redrawRequested; /* 0x00E38DCA */
    uint32_t *displayTransitionActive; /* 0x005E06B0 */
    int32_t videoSystemActive; /* 0x006FDC54 */
    int32_t switchDisplayMode; /* 0x00E38E5C */
    uint32_t previousDisplayMode; /* 0x00E38E68 */
    uint32_t screenWidth; /* 0x00E38DB0 */
    uint32_t screenHeight; /* 0x00E38DAC */
    uint8_t movieDriveLetter; /* 0x00E38E62 */
} VideoRuntimeState;

typedef struct VideoLoopOperations {
    void *userData;
    void *binkUserData;
    void *blitUserData;
    const VideoPlayerBackend *playerBackend;
    void (*clearSurfaces)(void *userData); /* 0x00426F60 */
    void (*releaseDisplayDevice)(void *userData, uint32_t releaseDevice); /* 0x004D01E0 */
    void (*setDisplayMode)(void *userData, uint32_t mode); /* 0x004CFDC0 */
    void (*resetVideoBuffers)(void *userData); /* 0x00414BD0 */
    void (*redrawBackground)(void *userData); /* 0x004E2AB0 */
    int32_t (*initializeDisplayDevice)(void *userData); /* 0x004D0220 */
    void (*updateDisplayConfirmation)(void *userData); /* 0x00402DA0 */
    uint32_t (*tick)(void *userData); /* IAT 0x0056F12C */
    void (*binkDoFrame)(void *userData, void *movie); /* IAT 0x0056F234 */
    void (*binkNextFrame)(void *userData, void *movie); /* IAT 0x0056F248 */
    void (*blitMovie)(void *userData, VideoPlayer *player); /* 0x00413470 */
    const char *(*binkLastError)(void *userData); /* IAT 0x0056F244 */
    void (*reportBinkError)(void *userData, const char *prefix,
                              const char *detail, int32_t code); /* 0x004CE6E0 */
    int32_t (*peekRemoveMessage)(void *userData,
                                   VideoMessage *message); /* IAT 0x0056F184 */
    void (*translateMessage)(void *userData,
                              const VideoMessage *message); /* IAT 0x0056F18C */
    void (*dispatchMessage)(void *userData,
                             const VideoMessage *message); /* IAT 0x0056F188 */
    void (*binkService)(void *userData, void *movie); /* IAT 0x0056F250 */
    int32_t (*binkWait)(void *userData, void *movie); /* IAT 0x0056F240 */
    void (*showCursor)(void *userData, int32_t visible); /* IAT 0x0056F194 */
} VideoLoopOperations;

typedef struct MovieProbeFile MovieProbeFile;

typedef struct VideoOpenOperations {
    void *userData;
    void *binkUserData;
    const VideoLoopOperations *loopOperations;
    /* The open sound device, or NULL without digital sound. */
    DigitalSoundDeviceState *const *soundDevice; /* 0x012663AC */
    DigitalSoundDeviceState *soundManager; /* 0x00E92BF8 */
    const DigitalSoundStreamCloseOperations *soundOperations;
    const void *const *openMiles; /* 0x0056F23C: the BinkOpenMiles import */
    const char *probeMode; /* 0x005763BC "rb" */
    const char *openError; /* 0x0057639C */
    int32_t (*setSoundSystem)(void *userData, const void *openMiles,
                                uint32_t soundDevice); /* IAT 0x0056F238 */
    MovieProbeFile *(*openProbeFile)(void *userData,
                                               const char *filename,
                                               const char *mode); /* 0x00561A0A */
    int32_t (*closeProbeFile)(void *userData,
                                MovieProbeFile *file); /* 0x00561994 */
    void *(*binkOpen)(void *userData, const char *filename,
                       uint32_t flags); /* IAT 0x0056F24C */
    void (*outputDebugString)(void *userData,
                                const char *message); /* IAT 0x0056F0F8 */
} VideoOpenOperations;

enum VideoMessageId {
    VideoMessageKeyDown = 0x0100,
    VideoMessageSystemKeyDown = 0x0104,
    VideoMessageLeftButtonDown = 0x0201
};

/* Original entry 0x004133D0. Initializes only the fields written by the
   native member function; savedMode, coordinates and padding are preserved. */
void VideoPlayerInitialize(VideoPlayer *player,
                                     void *window);

/* Original entry 0x004133F0. Releases the movie before its buffer. */
void VideoPlayerClose(VideoPlayer *player,
                                const VideoPlayerBackend *backend);

/* Original entry 0x00413420. Returns the native low-byte success value. */
uint8_t VideoPlayerEnd(VideoPlayer *player,
                                 VideoRuntimeState *state,
                                 const VideoPlayerBackend *backend);

/* Original entry 0x00413690. Runs the Bink frame and Windows message loop. */
void VideoPlayerPlayLoop(VideoPlayer *player,
                                    VideoRuntimeState *state,
                                    const VideoLoopOperations *operations);

/* Original entry 0x00413580. Returns the native low-byte open result. */
uint8_t VideoPlayerPlay(VideoPlayer *player,
                                  VideoRuntimeState *state,
                                  const char *filename, int32_t x, int32_t y,
                                  const VideoOpenOperations *operations);
