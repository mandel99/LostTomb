#include "scenario/ScenarioStartBindings.h"
#include "core/StaticObjects.h"

static void ResetPairs(void *data)
{
    const ScenarioStartBindings *const b = data;
    NativeSavedPairsReset(b->scene->destinations[ChunkCityBookmarks]);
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
    b->messages->messages = b->scene->destinations[ChunkMessages];
    b->messages->nextSequence = b->scene->destinations[ChunkNextMessageSequence];

    b->messages->currentId = b->scene->destinations[ChunkNewestMessage];
    b->messages->populationShown = b->scene->destinations[ChunkPopulationMilestones];
    b->messages->counts = b->scene->destinations[ChunkMessageCounts];
    b->messages->delays = b->scene->destinations[ChunkMessageDelays];
}
