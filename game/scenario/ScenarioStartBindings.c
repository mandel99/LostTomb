#include "scenario/ScenarioStartBindings.h"
#include "core/StaticObjects.h"

static void ResetPairs(void *data)
{
    const ScenarioStartBindings *const b = data;
    NativePairsSetMinusOne004de140(b->scene->destinations[130]);
}
static void BuildMenu(void *data)
{
    BuildMenuUpdate(((ScenarioStartBindings *)data)->buildMenu);
}
static void Sidebar(void *data)
{
    SidebarUpdateBuildButtons(
        ((ScenarioStartBindings *)data)->buildMenu);
}
static void Messages(void *data)
{
    CityMessageInitializeScenario(
        ((ScenarioStartBindings *)data)->messages);
}
static void Records(void *data)
{
    const ScenarioStartBindings *const b = data;
    MissionRecordsApply(b->records,b->recordOperations);
}
static void Profile(void *data)
{
    const ScenarioStartBindings *const b = data;
    WalkerActionProfileInitialize(b->profile,b->queryFrequency);
}
void ScenarioBindStartSteps(ScenarioStartMissionContext *start,
    ScenarioStartBindings *b)
{
    start->stepsUserData = b;
    start->gameIsReplay = b->scene->view.gameIsReplay;
    start->players = b->scene->view.players;
    start->currentPlayer = b->scene->view.currentPlayer;
    start->resetNativePairs = ResetPairs;
    start->finalSteps[0] = BuildMenu;
    start->finalSteps[1] = Sidebar;
    start->finalSteps[2] = Messages;
    start->finalSteps[3] = Records;
    start->initializeWalkerActions = Profile;
    b->records->settings = start->settings;
    b->records->finished = &b->scene->missionRecords.finished;
    b->records->started = &b->scene->missionRecords.started;
    b->records->tutorialLegionsMessagePosted =
        start->tutorialLegionsMessagePosted;
    b->messages->messages = b->scene->destinations[77];
    b->messages->queueDelay = b->scene->destinations[78];
    b->messages->nextSequence = b->scene->destinations[79];
    b->messages->currentId = b->scene->destinations[80];
    b->messages->populationShown = b->scene->destinations[81];
    b->messages->counts = b->scene->destinations[82];
    b->messages->delays = b->scene->destinations[83];
}
