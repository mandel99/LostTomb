#include "platform/WindowsGameInput.h"
#include "platform/WindowsClock.h"
#include "platform/WindowsStartupHost.h"
#include "runtime/SoundInitialization.h"
#include "runtime/SoundCatalogLive.h"
#include "runtime/MusicConfigLive.h"
#include <mmsystem.h>
#include <share.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

_Static_assert(sizeof(SoundNameEntry)==sizeof(DigitalSoundFileEntry),
    "native sound filename entry stride");
_Static_assert(offsetof(SoundNameEntry,buffer)==
    offsetof(DigitalSoundFileEntry,name),"native shared filename pointer");

static void *InputAllocateNames(void *data,uint32_t bytes)
{ (void)data;return calloc(1,bytes); }
static void InputConstructNames(void *data,SoundNameEntry *entries,int32_t count)
{
    (void)data;
    for(int32_t i=0;i<count;++i) (void)SoundNameEntryConstruct(&entries[i]);
}
static void InputFreeString(void *data,void *buffer);
/* Vector deleting destructor (flags 3): destroy the counted entries in reverse
   and free the new[] block that starts at the count DWORD. */
static SoundNameEntry *InputDeleteNames(void *data,SoundNameEntry *entries,
    uint32_t flags)
{
    uint32_t *const block=(uint32_t *)entries-1;
    (void)data;
    const SoundFileMemoryOperations release={.releaseBuffer=InputFreeString};
    for(uint32_t i=block[0];i>0;--i) SoundNameEntryDestroy(&entries[i-1],&release);
    if(flags&1u) free(block);
    return (SoundNameEntry *)block;
}
static void InputFreeString(void *data,void *buffer)
{ (void)data;free(buffer); }
static char *InputCopyString(void *data,const char *text)
{ (void)data;return _strdup(text); }
static void *InputOpenSound(void *data,const char *path,const char *mode,uint32_t flags)
{
    (void)data;
    if(path[0]=='\0')return NULL; /* Native empty-path fopen failure. */
    return _fsopen(path,mode,(int)flags);
}
static void InputCloseSound(void *data,void *file)
{ (void)data;(void)fclose(file); }

static const SoundFileMemoryOperations inputFileMemory={
    NULL,InputAllocateNames,InputConstructNames,InputDeleteNames,InputFreeString,
    InputCopyString};
static const SoundFileIdFileOperations inputFileOperations={
    NULL,InputOpenSound,InputCloseSound};

/* Reuse the actual500-entry table and19 interface registrations. Other sound
 * categories remain with their respective owners; this is not5394F0 credit. */
/* The paths of 0x0053B130, read from the pinned EXE. */
static const char *const walkerSoundPaths[51] = {
    "audio\\wavs\\hyena_r.wav", "audio\\wavs\\hyenaroam.wav", "audio\\wavs\\hyenaatk.wav",
    "audio\\wavs\\hyenadie.wav", "audio\\wavs\\lion_r.wav", "audio\\wavs\\liondie.wav",
    "audio\\wavs\\scorpion_r.wav", "audio\\wavs\\scorpiondie.wav", "audio\\wavs\\asp_r.wav",
    "audio\\wavs\\aspdie.wav", "audio\\wavs\\ostrich_r.wav", "audio\\wavs\\ostrichroam.wav",
    "audio\\wavs\\ostrichdie.wav", "audio\\wavs\\ostrichrun.wav", "audio\\wavs\\antelop_r.wav",
    "audio\\wavs\\anteloproam.wav", "audio\\wavs\\antelopdie.wav", "audio\\wavs\\anteloprun.wav",
    "audio\\wavs\\hippo_r.wav", "audio\\wavs\\hippoatk.wav", "audio\\wavs\\hippodie.wav",
    "audio\\wavs\\croc_r.wav", "audio\\wavs\\crocatk.wav", "audio\\wavs\\crocdie.wav",
    "audio\\wavs\\bird_r.wav", "audio\\wavs\\birdroam.wav", "audio\\wavs\\birddie.wav",
    "audio\\wavs\\sentry_atk.wav", "audio\\wavs\\police_atk.wav", "audio\\wavs\\arch_atk.wav",
    "audio\\wavs\\spear_atk.wav", "audio\\wavs\\chariot_atk.wav", "audio\\wavs\\chariot_die.wav",
    "audio\\wavs\\hunt_ant_atk.wav", "audio\\wavs\\hunt_ost_atk.wav", "audio\\wavs\\hunt_bird_atk.wav",
    "audio\\wavs\\sword_atk.wav", "audio\\wavs\\ship_arrow.wav", "audio\\wavs\\ship_die.wav",
    "audio\\wavs\\die1.wav", "audio\\wavs\\die2.wav", "audio\\wavs\\die3.wav",
    "audio\\wavs\\die4.wav", "audio\\wavs\\die5.wav", "audio\\wavs\\die6.wav",
    "audio\\wavs\\die7.wav", "audio\\wavs\\die8.wav", "audio\\wavs\\dieg1.wav",
    "audio\\wavs\\dieg2.wav", "audio\\wavs\\dieg3.wav", "audio\\wavs\\dieg4.wav",
};

/* The paths of 0x0053BCF0, read from the pinned EXE. */
static const char *const environmentSoundPaths[48] = {
    "audio\\wavs\\desert_r.wav", "audio\\wavs\\desert1.wav", "audio\\wavs\\desert2.wav",
    "audio\\wavs\\desert3.wav", "audio\\wavs\\desert4.wav", "audio\\wavs\\desert5.wav",
    "audio\\wavs\\desert6.wav", "audio\\wavs\\desert7.wav", "audio\\wavs\\water_r.wav",
    "audio\\wavs\\water1.wav", "audio\\wavs\\water2.wav", "audio\\wavs\\water3.wav",
    "audio\\wavs\\water4.wav", "audio\\wavs\\water5.wav", "audio\\wavs\\water6.wav",
    "audio\\wavs\\water7.wav", "audio\\wavs\\rock_r.wav", "audio\\wavs\\rock1.wav",
    "audio\\wavs\\rock2.wav", "audio\\wavs\\rock3.wav", "audio\\wavs\\rock4.wav",
    "audio\\wavs\\rock5.wav", "audio\\wavs\\rock6.wav", "audio\\wavs\\rock7.wav",
    "audio\\wavs\\farm_r.wav", "audio\\wavs\\farm1.wav", "audio\\wavs\\farm2.wav",
    "audio\\wavs\\farm3.wav", "audio\\wavs\\farm4.wav", "audio\\wavs\\farm5.wav",
    "audio\\wavs\\farm6.wav", "audio\\wavs\\farm7.wav", "audio\\wavs\\flood_r.wav",
    "audio\\wavs\\flood1.wav", "audio\\wavs\\flood2.wav", "audio\\wavs\\flood3.wav",
    "audio\\wavs\\flood4.wav", "audio\\wavs\\flood5.wav", "audio\\wavs\\flood6.wav",
    "audio\\wavs\\flood7.wav", "audio\\wavs\\forest_r.wav", "audio\\wavs\\forest1.wav",
    "audio\\wavs\\forest2.wav", "audio\\wavs\\forest3.wav", "audio\\wavs\\forest4.wav",
    "audio\\wavs\\forest5.wav", "audio\\wavs\\forest6.wav", "audio\\wavs\\forest7.wav",
};

/* 0x0053BC80 takes no context: the catalog runs with this binding set. */
static const SoundVariantBindings *environmentBinding;
static void EnvironmentBind(int32_t id,const char *path,int32_t mode)
{
    SoundLoadVariant(environmentBinding,id,path,mode);
}
/* 0x0053BCF0 and 0x0053B130 follow the object sounds 0x00539D60 natively. */
static void InputBindCatalogs(WindowsGameInput *input,
    const SoundFileIdLoadContext *load)
{
    const SoundVariantBindings variants={input->environmentSounds,load};
    PhraseCatalogLive environment={.channels=(uint32_t *)(void *)input->environmentSounds,
        .bind=EnvironmentBind};
    WalkerCatalogLive walkers={.channels=input->walkerSounds,.load=load};
    memcpy((void *)environment.paths,environmentSoundPaths,sizeof environment.paths);
    memcpy((void *)walkers.paths,walkerSoundPaths,sizeof walkers.paths);
    environmentBinding=&variants;
    PhraseSoundInitializeCatalog(&environment);
    environmentBinding=NULL;
    WalkerSoundInitializeCatalog(&walkers);
}
/* The music manager is the native global 0x00E39180, built by its static
   constructor 0x004CDFC0; 0x00F55B98 holds the current track's delay. */
static MusicManager inputMusic;
static uint32_t inputMusicDelayMs;
/* strtok 0x00561DB1 and strtol 0x00562DCB read the CRT state: the token
   position and the C-locale character table 0x00604C58 (width 1, no
   locale handle 0x0126648C). */
static ByteTokenizer inputMusicTokenizer;
static const uint32_t inputMusicLocale=0;
static const int32_t inputMusicWidth=1;
static const uint16_t *inputMusicCharacterTable;
static const uint8_t inputMusicNoDrive=0;

/* 0x005394F0 after the file table: disable the manager 0x00539A40, read
   music.txt 0x00539250 and force the population range 0x00539730 for the
   mission 0x00E38EA8 and the population 0x00EA1894 of start-up. */
static void InputInitializeMusic(WindowsStartupHost *host)
{
    const CrtLocaleCaseContext locale={&inputMusicLocale,
        &inputMusicWidth,&inputMusicCharacterTable,NULL,NULL};
    const CrtIntegerParseLive parse={&locale,host->crtError.errnoValue};
    const MusicConfigLive config={
        .destination=&inputMusic,.globalManager=&inputMusic,
        .drive=&inputMusicNoDrive,.tokenizer=&inputMusicTokenizer,
        .open=&host->crt.streamOpen,.parse=&parse,
        .readLine=WindowsCrtRuntimeFgets,
        .close=WindowsCrtRuntimeFclose,
        .configPath="music.txt",.textMode="rt",.binaryMode="rb",
        .delimiters=" ,\t\n",.ambientMarker="AMBIENT",.ambientFlag="A",
        .localFormat="audio\\music\\%s",
        /* The original CD fallback 0x005F905C stays commented out:
               .mediaFormat="%c:\\audio\\music\\%s" with the drive 0x00E38E62.
           A track missing locally (music.txt names Hapj-A.mp3, Jrj-Hb-sd.mp38
           and amber.mp3A) keeps its relative path, so no CD drive is touched;
           the zero drive cell prints nothing through the precision-0 %d. */
        .mediaFormat="%.0daudio\\music\\%s"};
    inputMusicCharacterTable=__pctype_func();
    MusicGlobalConstruct(&inputMusic);
    MusicManagerSetEnabled(&inputMusic,0);
    MusicReadConfigLive(&config);
    /* No city is loaded yet: the population cell is still zero. */
    MusicManagerSelectPopulationRange(&inputMusic,
        host->settings.missionId,0,
        SoundInitializationForceTrackSelection);
}

MusicManager *WindowsGameInputMusic(
    const WindowsGameInput *input,uint32_t **delayMs)
{
    if(input==NULL||!input->filesInitialized)return NULL;
    *delayMs=&inputMusicDelayMs;
    return &inputMusic;
}

static void InputBindSoundFiles(WindowsGameInput *input,
    WindowsStartupHost *host)
{
    if(!input->filesInitialized){
        const SoundFileIdLoadContext load={
            &input->files,&inputFileMemory,&inputFileOperations,0};
        SoundFileTableConstruct(&input->files,&input->tableBytes);
        (void)SoundFileTableResize(&input->files,
            SoundInitializationFileCapacity,&inputFileMemory);
        InputInitializeMusic(host);
        const BuildingSoundFileContext buildings={input->buildingSounds,&load};
        BuildingSoundFilesInitialize(&buildings);
        InputBindCatalogs(input,&load);
        SoundEffectFilesInitialize(&input->effects,&load);
        input->filesInitialized=1;
    }
    host->sound.state.soundFileCount=input->files.count;
    host->sound.state.soundFiles=(DigitalSoundFileEntry *)(void *)input->files.entries;
}
static SoundEffectRequestState InputSoundState(
    WindowsGameInput *input,WindowsStartupHost *host)
{
    const SoundEffectRequestState state={host->sound.ready,
        (uint8_t)(host->settings.soundEffectsEnabled!=0),
        (const int32_t *)(const void *)input->effects.values,
        host->settings.soundEffectsVolume,&input->request};
    return state;
}
static void InputPlaySound(void *data,const SoundEffectPlayRequest *request)
{
    WindowsStartupHost *const host=data;
    const DigitalSoundRequest actual={request->sampleMatchTag,
        request->soundFileId,request->volume,request->pan,request->loopCount};
    (void)DigitalSoundPlaySample(&host->sound.state,
        &host->sound.deviceOperations,&actual);
}
static void InputCursorPosition(void *data,MousePoint *point)
{
    POINT actual;
    const MouseUpdateState *const mouse=data;
    /* Native4CF210 ignores GetCursorPos's return. Its valid-sample contract
     * is the same as the existing complete C owner. The native runs
     * fullscreen with its client at the screen origin; a window placed
     * elsewhere reports the same client-relative point as WM_MOUSEMOVE,
     * held inside the client like the fullscreen cursor. */
    (void)GetCursorPos(&actual);
    int32_t x=actual.x-mouse->viewportLeft,y=actual.y-mouse->viewportTop;
    const int32_t width=mouse->viewportRight-mouse->viewportLeft;
    const int32_t height=mouse->viewportBottom-mouse->viewportTop;
    if(width>0&&height>0) {
        x=x<0?0:x>=width?width-1:x;
        y=y<0?0:y>=height?height-1:y;
    }
    point->x=x;point->y=y;
}

void WindowsGameInputMessage(WindowsGameInput *input,
    uint32_t message,intptr_t parameter)
{
    if(message!=WM_MOUSEMOVE&&message!=WM_LBUTTONDOWN&&message!=WM_LBUTTONUP&&
        message!=WM_RBUTTONDOWN&&message!=WM_RBUTTONUP)return;
    if(message==WM_LBUTTONDOWN){input->leftMessage=1;input->mouse.rawButtonBits|=1;}
    if(message==WM_LBUTTONUP)input->mouse.rawButtonBits&=UINT8_C(0xfe);
    if(message==WM_RBUTTONDOWN)input->mouse.rawButtonBits|=2;
    if(message==WM_RBUTTONUP)input->mouse.rawButtonBits&=UINT8_C(0xfd);
    input->mouse.cursorSampleX=(int16_t)(uint16_t)(uint32_t)parameter;
    input->mouse.cursorSampleY=(int16_t)(uint16_t)((uint32_t)parameter>>16);
}

void WindowsDiagnosticLog(const char *line)
{
    char path[MAX_PATH];
    OutputDebugStringA(line);
    if (GetEnvironmentVariableA("LOSTTOMB_DIAGNOSTIC_LOG", path, sizeof(path)) > 0 &&
        GetEnvironmentVariableA("LOSTTOMB_DIAGNOSTIC_LOG", path, sizeof(path)) < sizeof(path)) {
        FILE *const file = fopen(path, "a");
        if (file != NULL) {
            (void)fputs(line, file);
            (void)fclose(file);
        }
    }
}

/* Diagnostic-only scripted mouse (LOSTTOMB_DIAGNOSTIC_MOUSE). Syntax:
   "frame,x,y,buttons;..." with game-logical x/y and buttons bit0 = left down,
   bit1 = right down. An event takes effect at the given update count and holds
   until the next event. It writes only the raw sample and raw button bits, so
   the native MouseUpdate transitions run unchanged. Each applied event
   and each update while scripted logs one line with OutputDebugString. */
typedef struct DiagnosticMouseEvent {
    uint32_t frame;
    int32_t x, y;
    uint8_t buttons;
} DiagnosticMouseEvent;

static DiagnosticMouseEvent diagnosticEvents[64];
static uint32_t diagnosticEventCount, diagnosticNextEvent, diagnosticFrame;
static int32_t diagnosticActive, diagnosticLoaded;
static DiagnosticMouseEvent diagnosticCurrent;
static int32_t diagnosticControlled, diagnosticMousePlaced;

static void LoadDiagnosticMouse(void)
{
    char script[1024];
    const DWORD length = GetEnvironmentVariableA("LOSTTOMB_DIAGNOSTIC_MOUSE",
        script, sizeof(script));
    diagnosticLoaded = 1;
    /* LOSTTOMB_DIAGNOSTIC_CONTROL: the control file drives the scripted
       mouse from its first frame (WindowsGameInputDiagnosticMouseSet). */
    /* LOSTTOMB_DIAGNOSTIC_LIVE=1 keeps the control file for observation
       commands (dump, poke, state, walkers) but leaves the real mouse and
       keyboard to the player. */
    if (GetEnvironmentVariableA("LOSTTOMB_DIAGNOSTIC_LIVE", NULL, 0) > 0) return;
    if (GetEnvironmentVariableA("LOSTTOMB_DIAGNOSTIC_CONTROL", NULL, 0) > 0) {
        diagnosticControlled = 1;
        diagnosticActive = 1;
        return;
    }
    if (length == 0 || length >= sizeof(script)) return;
    char *cursor = script;
    while (*cursor != '\0' && diagnosticEventCount < 64) {
        char *next = NULL;
        const unsigned long frame = strtoul(cursor, &next, 0);
        if (next == cursor || *next != ',') break;
        cursor = next + 1;
        const long x = strtol(cursor, &next, 0);
        if (next == cursor || *next != ',') break;
        cursor = next + 1;
        const long y = strtol(cursor, &next, 0);
        if (next == cursor || *next != ',') break;
        cursor = next + 1;
        const unsigned long buttons = strtoul(cursor, &next, 0);
        if (next == cursor) break;
        diagnosticEvents[diagnosticEventCount].frame = (uint32_t)frame;
        diagnosticEvents[diagnosticEventCount].x = (int32_t)x;
        diagnosticEvents[diagnosticEventCount].y = (int32_t)y;
        diagnosticEvents[diagnosticEventCount].buttons = (uint8_t)buttons;
        ++diagnosticEventCount;
        cursor = next;
        if (*cursor == ';') ++cursor;
    }
    diagnosticActive = diagnosticEventCount != 0;
}

/* Applies the script for this update. The sample is the logical position
   converted back to the sample space: sample = logical*viewport/render. */
static void ApplyDiagnosticMouse(MouseUpdateState *mouse)
{
    if (diagnosticLoaded == 0) LoadDiagnosticMouse();
    if (diagnosticActive == 0) return;
    ++diagnosticFrame;
    while (diagnosticNextEvent < diagnosticEventCount &&
        diagnosticEvents[diagnosticNextEvent].frame <= diagnosticFrame) {
        diagnosticCurrent = diagnosticEvents[diagnosticNextEvent++];
        {
            char line[160];
            (void)snprintf(line, sizeof(line),
                "LostTomb: diagnostic mouse event frame %u logical %d,%d buttons %u\n",
                (unsigned)diagnosticFrame, (int)diagnosticCurrent.x,
                (int)diagnosticCurrent.y, (unsigned)diagnosticCurrent.buttons);
            WindowsDiagnosticLog(line);
        }
    }
    /* Until the first event the scripted cursor rests at the render centre,
       so the real cursor never reaches the game (no edge scroll from it). */
    /* A control file that has not placed the cursor yet keeps it centred
       as well: a cursor at 0,0 scrolls the city and that stops its ticks. */
    if ((diagnosticNextEvent == 0 && diagnosticControlled == 0) ||
            (diagnosticControlled != 0 && diagnosticMousePlaced == 0)) {
        diagnosticCurrent.x = mouse->cursorScaleX / 2;
        diagnosticCurrent.y = mouse->cursorScaleY / 2;
        diagnosticCurrent.buttons = 0;
    }
    const int64_t renderW = mouse->cursorScaleX;
    const int64_t renderH = mouse->cursorScaleY;
    const int64_t viewW = (int64_t)mouse->viewportRight - mouse->viewportLeft;
    const int64_t viewH = (int64_t)mouse->viewportBottom - mouse->viewportTop;
    if (renderW <= 0 || renderH <= 0 || viewW <= 0 || viewH <= 0) return;
    /* MouseUpdate overwrites the sample with the real cursor while
       cursorSampleEnabled is set; a scripted sample must survive that. */
    mouse->cursorSampleEnabled = 0;
    mouse->cursorSampleX = (int16_t)((int64_t)diagnosticCurrent.x * viewW / renderW);
    mouse->cursorSampleY = (int16_t)((int64_t)diagnosticCurrent.y * viewH / renderH);
    mouse->rawButtonBits = diagnosticCurrent.buttons;
}

/* Diagnostic-only: tells the startup dispatch that the mouse is scripted, so
   it can move its own press latches from the native cells the script writes
   instead of the Win32 messages it never receives. */
int32_t WindowsGameInputDiagnosticMouseActive(void)
{
    if(diagnosticLoaded==0) LoadDiagnosticMouse();
    return diagnosticActive;
}

uint32_t WindowsGameInputDiagnosticMouseFrame(void)
{
    return diagnosticFrame;
}

void WindowsGameInputDiagnosticMouseSet(int32_t x, int32_t y,
    uint8_t buttons)
{
    if(diagnosticLoaded==0) LoadDiagnosticMouse();
    if(diagnosticControlled==0) return;
    diagnosticCurrent.x=x;diagnosticCurrent.y=y;diagnosticCurrent.buttons=buttons;
    diagnosticMousePlaced=1;
}

int32_t WindowsGameInputDiagnosticMouseFinished(void)
{
    return diagnosticActive!=0&&diagnosticControlled==0&&diagnosticEventCount!=0&&diagnosticNextEvent==diagnosticEventCount&&
        diagnosticFrame>=diagnosticEvents[diagnosticEventCount-1].frame+60u;
}

MouseUpdateStatus WindowsGameInputUpdate(
    WindowsGameInput *input,WindowsStartupHost *host)
{
    InputBindSoundFiles(input,host);
    MouseUpdateState *const mouse=&input->mouse;
    mouse->cursorSampleEnabled=host->cityScrollRequested; /*E38DCC*/
    mouse->cursorScaleX=host->graphics.renderWidth; /*E38D9C*/
    mouse->cursorScaleY=host->graphics.renderHeight; /*E38D98*/
    mouse->viewportLeft=host->videoScreenBounds.left;
    mouse->viewportTop=host->videoScreenBounds.top;
    mouse->viewportRight=host->videoScreenBounds.right;
    mouse->viewportBottom=host->videoScreenBounds.bottom;
    mouse->currentTime=WindowsTimeMs(); /* E92E0C */
    /* The native fullscreen cursor cannot leave the screen, so pushing past
       an edge holds the sample on it for the 0x004CF660 edge test. A cursor
       that left this window between two WM_MOUSEMOVE messages is held on the
       nearest client edge the same way while the game window is active. */
    if(WindowsGameInputDiagnosticMouseActive()==0&&
        GetForegroundWindow()==(HWND)host->windowStartup.window.window) {
        POINT actual;
        const int32_t width=mouse->viewportRight-mouse->viewportLeft;
        const int32_t height=mouse->viewportBottom-mouse->viewportTop;
        if(width>0&&height>0&&GetCursorPos(&actual)) {
            const int32_t x=actual.x-mouse->viewportLeft,y=actual.y-mouse->viewportTop;
            if(x<0||y<0||x>=width||y>=height) {
                mouse->cursorSampleX=(int16_t)(x<0?0:x>=width?width-1:x);
                mouse->cursorSampleY=(int16_t)(y<0?0:y>=height?height-1:y);
            }
        }
    }
    ApplyDiagnosticMouse(mouse);
    SoundEffectRequestState sound=InputSoundState(input,host);
    const SoundEffectRequestOperations soundOps={host,InputPlaySound};
    const MouseUpdateOperations mouseOps={mouse,InputCursorPosition};
    return MouseUpdate(mouse,&mouseOps,&sound,&soundOps);
}

void WindowsGameInputEffect(WindowsGameInput *input,
    WindowsStartupHost *host,int32_t slot)
{
    InputBindSoundFiles(input,host);
    SoundEffectRequestState sound=InputSoundState(input,host);
    WindowsSoundEffect(&host->sound,&sound,slot);
}
void WindowsGameInputBindSound(WindowsGameInput *input,
    WindowsStartupHost *host,SoundEffectRequestState *state,
    DigitalSoundDeviceContext *player)
{
    InputBindSoundFiles(input,host);
    *state=InputSoundState(input,host);
    *player=(DigitalSoundDeviceContext){&host->sound.state,&host->sound.deviceOperations};
}
const int32_t *WindowsGameInputWalkerSounds(const WindowsGameInput *input)
{
    return input!=NULL&&input->filesInitialized?
        (const int32_t *)(const void *)input->walkerSounds:NULL;
}
const int32_t *WindowsGameInputAmbientSounds(const WindowsGameInput *input,
    const int32_t **buildingRows)
{
    _Static_assert(sizeof(SoundVariants)==48&&sizeof(BuildingSoundBank)==20,
        "ambient sample row strides");
    if(input==NULL||!input->filesInitialized) return NULL;
    *buildingRows=(const int32_t *)(const void *)input->buildingSounds;
    return (const int32_t *)(const void *)input->environmentSounds;
}
void WindowsGameInputClose(WindowsGameInput *input,
    WindowsStartupHost *host)
{
    if(input->filesInitialized){
        host->sound.state.soundFiles=NULL;host->sound.state.soundFileCount=0;
        SoundFileTableDestroy(&input->files,&input->tableBytes,&inputFileMemory);
        input->filesInitialized=0;
    }
    host->gameInput=NULL;
}
