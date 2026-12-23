/* Host binding of the city message channel to the running mission. */
#include "platform/WindowsCityMessages.h"
#include "platform/WindowsNativeCells.h"

#include <string.h>

#include "platform/WindowsGameInput.h"
#include "runtime/CityWarningClear.h"
#include "runtime/DigitalSoundDevice.h"

/* Same synchronous player as the game-input effect requests. */
static void PlayEffect(void *data, const SoundEffectPlayRequest *request)
{
    WindowsStartupHost *const host = data;
    const DigitalSoundRequest actual = {request->sampleMatchTag,
        request->soundFileId, request->volume, request->pan, request->loopCount};
    (void)DigitalSoundPlaySample(&host->sound.state,
        &host->sound.deviceOperations, &actual);
}

int32_t WindowsCityMessagesBind(WindowsCityMessages *m,
    WindowsStartupHost *host, MissionScene *scene,
    const WindowsCityMessageClock *clock, FileMediaRootContext *media,
    const FileDirectoryResetContext *directory, RichTextState *richText)
{
    const CityMessageScenarioReset *saved = MissionSceneMessages(scene);
    MapSurfaceContext *surface = MissionSceneSurface(scene);
    int32_t *newest = MissionSceneStorage(scene)->destinations[ChunkNewestMessage];
    DigitalSoundDeviceContext player;

    if (m == NULL || host == NULL || saved == NULL || saved->messages == NULL
            || newest == NULL || host->gameInput == NULL
            || *host->textCatalog.mediaText == NULL || clock == NULL || richText == NULL) {
        return 0;
    }
    memset(m, 0, sizeof *m);
    m->host = host;
    /* Diagnostics compare the shown layout 0x00D3B124 by native address. */
    WindowsNativeCellRegister(0x00D3B124u, &m->dialogMessage, 4, "messages.dialogLayout");
    WindowsNativeCellRegister(0x00D3B180u, &m->dialogVisible, 4, "messages.dialogPicture");
    WindowsNativeCellRegister(0x00E950DCu, &m->popup, 4, "messages.popup");
    m->editorActive = &host->editorActive;
    WindowsGameInputBindSound(host->gameInput, host, &m->sound, &player);
    m->sound.request = &m->soundRequest;
    m->soundOperations = (SoundEffectRequestOperations){host, PlayEffect};
    m->files = (FileExistsMediaFallbackContext){&host->fileSize, media, directory};
    m->dialog = (MessageDialogOpenState){
        .hasPhrases = &m->hasPhrases, .phraseCount = &m->phraseCount,
        .dialogWordsA = m->wordsA, .dialogWordsB = m->wordsB,
        .messageId = &m->dialogMessage, .messageParameter = &m->dialogParameter,
        .dialogHistoryCount = &m->dialogHistoryCount, .dialogScroll = &m->dialogScroll,
        .dialogLineCount = &m->dialogLineCount, .dialogLinkState = &m->dialogLinkState,
        .dialogVisible = &m->dialogVisible, .previousWindowId = &m->previousWindow,
        .layouts = (const CityMessageMediaLayout *)(const void *)
            TextCatalogMediaLayouts(&host->textCatalog),
        .messages = saved->messages, .shownIndex = saved->shownIndex,
        .event54Popup = &m->popup, .redrawRequested = clock->redraw,
        .currentWindowId = &host->currentWindowId, .richText = richText};
    m->queue = (CityMessageQueueContext){
        .windowId = &host->currentWindowId, .delay = saved->queueDelay,
        .queue = saved->queue, .messages = saved->messages,
        .category = &m->category, .first = &m->first, .second = &m->second,
        .month = &m->month, .year = &m->year, .currentMessage = &m->currentMessage,
        .shownIndex = saved->shownIndex, .modalReset = &m->modalReset,
        .redraw = clock->redraw, .popup = &m->popup, .showVideo = &m->showVideo,
        .currentTick = (const int32_t *)(const void *)&host->gameInput->mouse.currentTime,
        .tooltipId = &m->tooltipId, .tooltipTick = &m->tooltipTick,
        /* Native MM index 0x00E209A0: the 80-byte layouts start at 0x00E209B8;
           the media offset 0x00E209F4 is 0x3C into a layout. */
        .layouts = (const CityMessageMediaLayout *)(const void *)
            TextCatalogMediaLayouts(&host->textCatalog),
        .strings = (const char *const *)(const void *)host->textCatalog.mediaText,
        .files = &m->files, .dialog = &m->dialog};
    m->warnings = (CityWarningContext){
        .enabled = &host->settings.warnings, .constructionEnabled = &host->currentWindowId,
        .editorActive = m->editorActive,
        .orientation = (const uint32_t *)(const void *)surface->orientation,
        .time = &host->gameInput->mouse.currentTime, .state = m->warningState,
        .redraw = &m->warningRedraw, .warnings = m->warningSlots,
        .selection = &host->textSelection,
        .font = WindowsStartupHostNativeFont(host, 635), /* 0x00F56F8C */
        .glyphMap = BitmapNativeGlyphMap(),
        .currentGlyph = &host->bitmapCurrentGlyph};
    {
        /* The native slots 0x00E94E28 outlive a mission: the startup state
           init 0x00540B50 already ran 0x004E2AB0 on them, which centres
           every slot over the city view and stacks the rows of 0x005E44A8
           ({300, 30 + 25 * i}). These slots are new, so give them that. */
        CityWarningPositions positions;
        for (int32_t i = 0; i < CityWarningCount; ++i) {
            positions[i][0] = 300;
            positions[i][1] = 30 + 25 * i;
        }
        const CityWarningClearContext clear = {
            .screenWidth = host->graphics.screenWidth,          /* 0x00E38DB0 */
            .warningState = (int32_t *)(void *)m->warningState, /* 0x00F53F34 */
            .warningPositions = &positions,                      /* 0x005E44A8 */
            .warnings = &m->warningSlots};                       /* 0x00E94E28 */
        CityWarningClearAll(&clear);
    }
    /* No event matches until the runtime binds the request dispatch. */
    static const int32_t noEvents = 0;
    static const RequestDispatchContext noRequests = {.eventCount = &noEvents};
    m->policy = (CityMessagePolicyContext){
        .messageOptions = &host->settings.messageFilter,
        .currentRequest = &m->currentRequest, .warnings = &m->warnings, .requests = &noRequests};
    m->publish = (CityMessagePublishContext){
        .ui = &m->queue, .policy = &m->policy, .sound = &m->sound,
        .soundOperations = &m->soundOperations, .currentYear = clock->year,
        .currentMonth = clock->month,
        .messagesUsed = (uint32_t *)(void *)saved->messagesUsed,
        .nextSequence = (uint32_t *)(void *)saved->nextSequence,
        .postedOnce = (uint32_t *)(void *)saved->postedOnce, .newestIndex = newest,
        .windowId = &host->currentWindowId, .messageButtonAlert = &m->buttonAlert,
        .specialMessagePresent = &m->specialPresent, .specialMessageFlag = clock->redraw};
    return m->warnings.font != NULL;
}
