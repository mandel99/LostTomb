#include "runtime/GameStateInitialization.h"
#include "map/OrientationIds.h"

enum {
    StartupPlayerNameMaxLength = 31,
    StartupPlayerNameWidth = 104,
    StartupDialogMaxLength = 32,
    StartupDialogWidth = 280,
    StartupMapTitleMaxLength = 24,
    StartupMapTitleWidth = 280,
    StartupMapDescriptionMaxLength = 500,
    StartupMapDescriptionWidth = 400,
    StartupCheatMaxLength = 256,
    StartupCheatWidth = 280
};

/* Complete C translation of Pharaoh.exe 0x00540B50. Its children are
   0x00481F20 (map ring offsets), 0x00430530, 0x004DDEC0 or 0x004DDF20 by
   0x00F53F78 (viewport without or with the sidebar), 0x004DDF90, 0x004DE080,
   0x004CDD60 (random pool), six 0x004CC560 text fields and 0x004E2AB0
   (city warnings). Startup 0x00413ED0 and the new-game setup 0x00540A10
   both call it. */
void GameStateInitialize(const GameStateInitContext *c)
{
    const GameStateInitState *const state = c->state;

    if (state->victoryState != NULL) *state->victoryState = 0;
    if (state->unusedStateFlag != NULL) *state->unusedStateFlag = 0;
    if (state->debugInvalid != NULL) *state->debugInvalid = 0;
    if (state->debugEvolution != NULL) *state->debugEvolution = 0;
    if (state->debugBuilding != NULL) *state->debugBuilding = 0;
    if (state->debugWalker != NULL) *state->debugWalker = 0;
    MapRingInitialize(c->mapRing);
    if (state->cityViewOrientation != NULL) *state->cityViewOrientation = OrientationTop;
    CityViewCalculateLookup(c->cityView, OrientationTop);

    if (c->viewportMode == 1) {
        CityViewSetViewportWithoutSidebar(c->cityView);
    } else {
        CityViewSetViewportWithSidebar(c->cityView);
    }

    *(state->savedCameraX != NULL ? state->savedCameraX :
        c->cityView->state->cameraX) = 109;
    *(state->savedCameraY != NULL ? state->savedCameraY :
        c->cityView->state->cameraY) = 218;
    if (state->mapViewOrientation != NULL) *state->mapViewOrientation = OrientationTop;
    CityViewCalculateMapBounds(c->cityView);
    CityViewCheckCameraBoundaries(c->cityView);
    RandomGeneratorFillPool(c->randomGenerator);
    *c->textInputState->activeField = 0;

    TextInputFieldInitialize(c->textInputState,
        StartupTextFieldScenarioName,
        c->textBuffers->playerNameBuffer,
        StartupPlayerNameMaxLength,
        StartupPlayerNameWidth, 1,
        c->textFormatPrimary);
    TextInputFieldInitialize(c->textInputState,
        StartupTextFieldFileDialogName,
        c->textBuffers->fileDialogName, StartupDialogMaxLength,
        StartupDialogWidth, 1, c->textFormatSecondary);
    TextInputFieldInitialize(c->textInputState,
        StartupTextFieldMapName,
        c->textBuffers->scenarioMapName, StartupDialogMaxLength,
        StartupDialogWidth, 1, c->textFormatSecondary);
    TextInputFieldInitialize(c->textInputState,
        StartupTextFieldEntry5,
        c->textBuffers->mapTitleBuffer,
        StartupMapTitleMaxLength,
        StartupMapTitleWidth, 0, c->textFormatPrimary);
    TextInputFieldInitialize(c->textInputState,
        StartupTextFieldEntry6,
        c->textBuffers->mapDescriptionBuffer,
        StartupMapDescriptionMaxLength,
        StartupMapDescriptionWidth, 0, c->textFormatPrimary);
    TextInputFieldInitialize(c->textInputState,
        StartupTextFieldCheat,
        c->textBuffers->cheatInputText,
        StartupCheatMaxLength,
        StartupCheatWidth, 0, c->textFormatPrimary);
    CityWarningClearAll(c->cityWarningClear);
}
