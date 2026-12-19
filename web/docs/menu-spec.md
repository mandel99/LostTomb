# LostTomb front-end menu: specification for the browser port

Scope: logic only (screens, flow, actions, data, text ids, file paths, sounds). Pixel positions and hit boxes are omitted on purpose.

Conventions
- Text ids are written `group:index` (decimal), e.g. `293:5`. They refer to `Pharaoh_Text.eng` in the game folder. The English text is given only where a source comment states it; otherwise it is marked *(literal unverified)*.
- Window ids are decimal. They are the values of the `WindowId` enum in `game/ui/WindowIds.h`.
- Source file names refer to `game/ui/`, `game/platform/`, `game/scenario/` unless stated.
- "Unverified" marks an inference that the sources do not fully confirm.
- Button labels are the text id of the label, not the pixel layout.

---

## 1. Screen inventory

| # | Screen | Window id | Module (C) |
|---|---|---|---|
| S1 | Logo video (intro movie) | 68 (`WindowLogoVideo`) | `platform/WindowsStartupHost.c` |
| S2 | Logo screen | 60 (`WindowLogoScreen`) | `ui/MenuScreens.c` |
| S3 | Front menu (title) | 0 (`WindowFrontMenu`) | `ui/FrontMenu*.c`, `ui/MainMenu.c` |
| S4 | Player selection | 47 (`WindowPlayerSelection`) | `ui/PlayerSelection.c`, `ui/PlayerProfileActions.c` |
| S5 | Player name input | 54 (`WindowNameInput`) | `ui/PlayerSelection.c`, `ui/FamilyMenuActions.c` |
| S6 | Player name choices (letter grid / family name list) | 81 (`WindowNameList`) | `ui/PlayerSelection.c`, `ui/FamilyMenuActions.c` |
| S7 | Main menu (in-game title menu) | 48 (`WindowMainMenu`) | `ui/MainMenu.c`, `ui/MainMenuAction.c` |
| S8 | Campaign menu (family / periods) | 23 (`WindowCampaignMenu`) | `ui/CampaignMenu.c` |
| S9 | Family options | (unnamed; see S16) | `ui/FamilyOptions.c` |
| S10 | Map selection (custom maps / campaign missions) | 61 (`WindowMapSelection`) | `ui/CustomMapSelection.c`, `ui/MapSelection*.c` |
| S11 | Mission briefing | 53 (`WindowMissionBriefing`) | `ui/Briefing.c`, `ui/MissionViews.c` |
| S12 | Load/save game dialog | 13 (`WindowFileDialog`) | `ui/LoadSaveDialog.c`, `ui/LoadSaveActions.c`, `ui/FileSelector.c` |
| S13 | Save overwrite / delete confirm | (message box, `WindowModalMessageBox` 84) | `ui/FileDialogConfirm.c` |
| S14 | Display options | 10 (`WindowDisplayOptions`) | `ui/OptionsWindows.c`, `ui/SettingsActions.c` |
| S15 | Sound options | 11 (`WindowSoundOptions`) | same |
| S16 | Game options | 86 (`WindowGameOptions`) | same |
| S17 | Speed options | 12 (`WindowSpeedOptions`) | same |
| S18 | Difficulty options | 69 (`WindowDifficultyOptions`) | same |
| S19 | High scores | 83 (`WindowHighScores`) | `ui/HighScores.c` |
| S20 | Display-mode confirmation | 62 (`WindowDisplayConfirm`) | `ui/DisplayConfirmation.c` |
| S21 | Generic message box / popup | 84 / 63 | `ui/MenuDialog.c`, `ui/FrontMenuAction.c` |
| S22 | Exit confirmation | modal (uses S21) | `ui/FrontMenuAction.c` |

Background/title helper: `ui/TitleMenuBackground.c` (`TitleMenuBackgroundDraw`, `TitleMenuRedrawWindowZero`).

Ids that are drawn but never entered by code: 55 (`WindowCheatInput`) is used by the cheat window only (city context, out of scope); 90 is the family delete dialog id (`FamilyRequestDelete` opens it with the text dialog kind `FamilyDialogDeleteDynasty`; no name in `WindowIds.h`).

---

## 2. Startup sequence

Source: `platform/WindowsBootstrap.c` (entry point), `platform/WindowsStartupHost.c`, `platform/WindowsStartupDispatch.c`.

1. Load configuration (`WindowsStartupHostLoad`). It must return `AppConfigurationReady` or startup stops.
2. Create the application window and load assets (`WindowsStartupHostOpenWindow`, `WindowsStartupHostLoadAssets`).
3. Load pre-intro data (`WindowsStartupHostLoadPreIntroData`).
4. Set the current window to S1 (`WindowLogoVideo`, 68). Open the sound device (`WindowsSoundOpen`), then `WindowsStartupHostFinishLoading`.
5. Play the intro movie unless the environment variable `LOSTTOMB_DIAGNOSTIC_WINDOW` is set (diagnostic bypass; the user-facing game always plays it).
   - Intro file: `Binks\low\intro.bik` if the screen height is below 233, otherwise `Binks\high\intro_big.bik`.
   - Playback is centred at (screen width − 480)/2 and (screen height − 286)/2 *(size constants read from `WindowsStartupHostPlayIntro`)*.
6. Bind the dispatcher (`WindowsStartupDispatchBind`). Its first screens are the logo screen (S2, window 60) and then the front menu (S3, window 0). *(The exact transition condition from logo to front menu is unverified; `WindowsStartupHost.c` only shows the two draw paths.)*
7. Music: the logo screen and front menu play `audio\music\setup.mp3` (see §9).
8. No player profile: the front menu is shown with S4 as the first real action. Choosing the Player button (action 0 of the front menu, §3.1) opens player selection. The main menu's Continue, Campaign, Load and Custom maps items need a profile (§3.2). A profile is required before the main menu opens: `PlayerProfileOpenMenu` shows the popup `PlayerMessageNameRequired` if the name is empty (text id not named in the sources read; *literal unverified*).
9. Right press on the player selection screen returns to the front menu (`WindowsStartupDispatch.c`, right-press branch, sets window 0).

---

## 3. Screens

### 3.1 Front menu (S3, window 0)

- Reached: after the logo screen; on Escape or right press from child screens that return to front; from map selection with `returnsToFrontMenu`.
- Background: boot background for window 0 (`WindowsStartupHostDrawBootBackground(host, WindowFrontMenu)`); the image group is chosen by the host (`LogoImageGroup` / state zero). *(exact sg3 file and group index: unverified, see §10)*
- Title/labels: group `30` (`FrontTextGroup`).
- Music: `audio\music\setup.mp3` on channel 0 while music is enabled and the digital sound device is ready (`FrontMenuUpdateMusic`).

Buttons (index = action; label id from `frontMenuLabels`):

| Index | Label | Action (`FrontMenuDispatchAction`) |
|---|---|---|
| 0 | `30:0` | Player selection: opens S4; clears `continueCampaignPending`. |
| 1 | `30:2` | Support: minimises the window (SW_MINIMIZE, 6), then opens the support web site with ShellExecute (show command 5). The URL is in `state->supportWebsite` *(value unverified)*. |
| 2 | `30:3` | Custom maps: campaign flow mode 2, returns to front menu after map selection, selection mode 3, list `MapSelectionListCustomMaps` (0), opens S10. |
| 3 | `30:5` | High scores: opens S19 (window 83). |
| 4 | `30:4` | Exit: posts a key-down of Escape (WM_KEYDOWN, VK_ESCAPE 27). |

- Right click on any button: ignored (`FrontMenuIgnoreSecondaryAction`).
- Input: press trigger (`GenericButtonTriggerPress`). The focus rectangle follows the cursor.
- Escape / exit confirmation (S22): stop video, body text `5:0`, title `5:1`, message box with yes/no buttons (type 4). "Yes" (result 6) sets close-requested. No (any other result) clears the mouse bits and stays.

### 3.2 Main menu (S7, window 48)

- Reached: from front menu? No. Reached from player selection (name accepted, `PlayerProfileOpenMenu`) and from the in-game menu (city). Also from the load dialog return (`loadDialogReturnWindow` = 48).
- Background: `MainMenuDrawBackground`. Full redraw clears the screen and draws the background sprite. Title text `293:5` *(literal "[playerName] family" per the comment in `game/ui/CampaignMenu.c` and `game/platform/WindowsMenuState.c`; unverified in the text file)*, expanded with the player name and drawn in the title font.
- Music: `setup.mp3` if digital sound is ready and not already playing and music is enabled (`MainMenuDrawForeground`).

Buttons (action = index; label `293:i`, except index 0):

| Index | Label | Visible when | Action (`MainMenuDispatchAction`) |
|---|---|---|---|
| 0 | `293:0` "Continue"; `293:7` when no continue is possible | always | `MainMenuRunContinue` |
| 1 | `293:1` | `canStart` | `MainMenuRunCampaign` |
| 2 | `293:2` | `hasSaves` | `MainMenuRunLoadSave` |
| 3 | `293:3` | always | `MainMenuRunCustomMaps` |
| 4 | `293:4` | always | Change player: opens S4, window 47. |

- Continue (`MainMenuRunContinue`): stops the sound. If a save is available (`selectedSaveAvailable`), loads the selected save file, clears editor and overlay flags, and goes to the city (window 1). Otherwise sets period 0, family mode, and opens the campaign menu (window 23).
- Campaign (`MainMenuRunCampaign`): requires `menuActive`. If there is no campaign history and the restart confirmation (`confirmCampaignRestart`) returns 7 (No), nothing happens. If a campaign period is open (`campaignPeriodOpen`), opens S8 in explore-history mode. Otherwise opens S10 with mode 2 (campaign list `MapSelectionListCampaignMissions` = 1).
- Load (`MainMenuRunLoadSave`): only if the save directory has files. Opens S12 (load mode) and returns to window 48 afterwards.
- Custom maps (`MainMenuRunCustomMaps`): `customScenario` = 2, list = custom maps (0), mode = 3, opens S10.

### 3.3 Player selection (S4, window 47)

- Reached: front menu button 0, main menu button 4.
- Background: group `ImageGroupPlayerBackground` (boot background for window 47).
- Title: text `292:3`.
- Panel: list of up to `PlayerSelectionVisibleRows` profiles, font 636/637, with the focused or selected row drawn in the highlight font.
- Buttons (focus index 13..16 map to buttons 0..3; label group `292`):

| Index | Label | Action |
|---|---|---|
| 0 | `292:0` | Accept/choose the profile; opens main menu when a name is set (`PlayerProfileOpenMenu`). |
| 1 | `292:1` | New player: opens S5 (window 54) via `PlayerProfileAcceptNew`/`FamilyBeginNew`. |
| 2 | `292:2` | Delete: opens the confirmation (S13-style, `PlayerSelectionConfirmDelete`). |
| 3 | `292:4` | Back to front menu (window 0). |

*(The mapping of the four labels to actions is inferred from the label ids and the button table order; unverified.)*

- Data: `FileList` of `Save\*.dat` (pattern `profilePattern`). Names are the file names with the extension removed (`FileRemoveExtension`), sorted case-insensitively (`FileListCompareCaseInsensitive`). Each profile record is `save\<name>.dat` (`PlayerRecordPath`). The family directory is `save\<name>\` (`PlayerDirectoryPath`).
- Selecting a row (`PlayerProfileLoadClicked`): sets the selected profile, copies the name, removes the extension, loads the campaign profile from the record path, and redraws.
- Scrolling: up/down arrows and mouse-wheel-style directions change `firstVisibleProfile` by one, only when the list is longer than the visible rows. The scrollbar drags proportionally (`PlayerSelectionDragScrollbar`).
- Opening (`PlayerProfileOpenSelection`): reloads profiles, clears the name, sets window 47, resets scroll, selects the previous row. If the list is empty, it starts a new family (`beginNewFamily`).
- Accepting a new name (`PlayerProfileAcceptNew`): trims spaces (`PlayerNameTrim`). Empty name: reopens selection. If `save\<name>.dat` already exists, popup `PlayerMessageDuplicateFamily` with accept action `PlayerPopupAcceptBeginNewFamily`. Otherwise it loads `campaign.txt` into a fresh campaign, writes the profile record, creates the family directory, reloads the list, selects the new name, and opens the main menu.
- Delete confirmed (`PlayerSelectionConfirmDelete`, accepted = 1): deletes `save\<name>.dat`, every `save\<name>\*.sav`, then the directory. Then reloads the profile list. Cancelled: only reloads.

### 3.4 Player name input (S5, window 54) and name list (S6, window 81)

- S5 (window 54): title `31:0`, prompt `13:5` (label on the Accept-side button), edit field with the current name (text drawn with the caret). Accept button focus = 2. The field accepts keyboard input (`TextInputFieldInitialize` with field 1).
  - Opened by `FamilyBeginNew` (clears the name, `prepareTextEditor`, window 54) and by `PlayerSelection` new player.
- S6 (window 81): a 2-column grid of 42 entries of text group `197` (indices 0..41, with 0 and 21 unused as selectable); a button `18:3` at the bottom. Focus and selected entries use fonts 638/639.
  - Opened by `FamilyOpenNameChoices` (window 81). Closed by `FamilyCloseNameChoices` (clears edit state, window 54).
  - `FamilyChooseName`: copies the chosen entry into the family name, prepares the text editor, cursor and selection, and highlights the row.

### 3.5 Family options (S9)

Entered from the family-level menu. Actions (`FamilyOptions.c`):

| Action | Condition | Effect |
|---|---|---|
| Resume (`FamilyResumeAction`) | always | Stops menu sound. If a saved game is available: loads the saved family, sets selected family 0, game not loaded, opens the city (window 1). Else: clears transient flags and opens the campaign menu (window 23). |
| Custom missions (`FamilyCustomMissionsAction`) | `campaignAvailable` | If the campaign has no entries: text dialog `5:141` / `5:142`; "No" (7) cancels. Then: if resume mode, opens the campaign menu (23) with mission selection pending; else opens map selection in campaign-missions mode (2) with source 1. |
| Editor (`FamilyEditorAction`) | `editorAvailable` | Prepares the editor map name, sets next window to the main menu (48). |
| Edit map (`FamilyEditMapAction`) | always | Editor mode 2, opens map selection with mode 3 and source 0. |

Name choices (S6) and delete: see §3.4 and §3.3. `FamilyRequestDelete` opens dialog 90 (`FamilyDialogDeleteDynasty`, two buttons).

### 3.6 Campaign menu (S8, window 23)

- Reached: main menu Campaign (explore mode) and Continue (family mode); family resume; custom-mission family option; after a campaign mission ends (`CampaignContinue.c` sets the family view for the next period).
- Modes (`CampaignMenuMode`): 0 `CampaignMenuFamily` (the family's history: only the latest period starts), 1 `CampaignMenuExploreHistory` (open individual missions or campaigns).
- Title: text `293:5` in family mode, `293:6` ("Explore History") in explore mode. The title image depends on the selected period (period image group + offset).
- Rows: 9 period rows (periods 0..8). Each row label is the period name from `294:(period*4)` *(exact literals unverified)*; the row is enabled as described in §4.
- Explore mode extra buttons: two (indices 9 and 10) with labels `294:38` and `294:39`. These open the individual missions (`CampaignMenuOpenIndividualMissions`, which sets the map-selection list to campaign missions) or the campaign list (`CampaignMenuOpenCampaigns`, which returns to the campaign menu).
- Footer text: `294:41` and `294:42` in both family and explore modes (literal unverified).
- Unavailable selected row: text `294:36` in family mode, `294:37` in explore mode, plus `44:217` *(unverified)*.
- Start (`CampaignMenuStartSelected`):
  - Family mode and the selected period is not the latest: nothing happens.
  - Period below 5: plays the period movie (`campaignPeriodMovies[period][small or big]`, size chosen from the video memory value 233). Then the campaign starts for the period.
  - Mission id 127 (value 127): opens the briefing for the first mission; otherwise the normal campaign flow.
- Period movies (small/big): pre_dynastic (`Binks\low\pre_dynastic_small.bik` / `Binks\high\pre_dynastic_big.bik`), archaic, old_kingdom, middle_kingdom, new_king (`Binks\...\<name>_small.bik` / `_big.bik`).
- Briefing from campaign (`CampaignBeginBriefing`): timed transition (1000 ms) to the briefing window 53, message id from `CampaignBriefingMessageId`.
  - If the campaign is not a custom scenario and the link is valid: message = link's introId. With classical names off, return it. If the link's mission is 127: return 200. Otherwise message = mission id + 200 *(exact text-group mapping unverified)*.
- Win movie after chapter 5 (`CampaignContinue.c`): `Binks\low\win_grand_small.bik` or `Binks\high\win_grand_big.bik` (size by CPU value 233).

### 3.7 Map selection (S10, window 61)

- Lists (`MapSelectionList`): 0 custom maps (`maps\*.map`, pattern `customMapPattern`), 1 campaign missions (`CampaignMenuOpenIndividualMissions`). The list has 17 buttons and 13 visible rows *(from the enum comment)*.
- Panel mode (`MapSelectionInfoObjectives` / rating): 2 shows prior results and offers `44:221` "Show Mission Objectives"; 3 shows rating objectives and offers `44:220` "Show Prior Results". Individual missions open on 2; custom maps open on 3.
- Difficulty buttons: visible for campaign missions (`MapSelectionDifficultyButtonsVisible`); `MapSelectionAdjustDifficulty` cycles the difficulty.
- Activation (`MapSelectionActivate`, by row):
  - Custom map (entry kind 0): loads `maps\<name>.map` as a custom scenario (`loadCustomMap`, flag 1). Redraws.
  - Campaign mission (kinds 1 and 2): stores the mission id as the warning text id, loads the campaign mission (`loadCampaignMission`), redraws.
  - Other kinds: ignored.
- Start (`MapSelectionStart`): plays the restore sound; ignores kinds above 1. `gameIsReplay` = 3 for campaign missions, 0 for custom maps. Calls `prepareStart`, loads the selected scenario, then either enters the campaign (replay 3) or opens the city (window 1) with transition mode 2.
- Back (`MapSelectionBack`): if the map selection returns to the front menu, opens window 0; otherwise shows the main menu.
- Scroll: `CustomMapSelectionScroll` / `MapSelectionScrollButton`, drag via `CustomMapSelectionDragScrollbar`. Only when more than the visible rows exist.
- Invasions and linked events (`MapSelectionInvasions.c`): counts invasion events in the scenario and marks linked events; shown in the mission info panel. Rating (`MapSelectionRating.c`) sums the rating values for the panel.
- Mission info text: group `298` (group 298): entries 6, 7, 8 used by `DrawBriefing`; entry `7` first, then `6` and `8` (exact labels *unverified*). Title `293:6` expanded with the mission name.

### 3.8 Mission briefing (S11, window 53)

- Reached: after campaign start (`CampaignBeginBriefing`), or when a mission choice is resolved.
- Draws the title and subtitle of the message (`BriefingDraw`), difficulty, goal lines with numbers (`DrawGoalNumber`), hint text (`BriefingHint`), and a scrollable rich-text body. Scroll position and drag are kept in state; `started` is cleared when entering.
- Trade tooltip: `BriefingTradeTooltipResource` picks the trade resource icon for a tooltip (no text ids read).
- Input: scroll and close via `BriefingHandleInput` / `BriefingWindowInput` *(exit behaviour: unverified; the close action is in `WindowsStartupDispatch.c`)*.
- Transition: after the briefing, the mission starts (campaign flow, §3.6).

### 3.9 Load/save dialog (S12, window 13) and confirmations (S13)

Modes (`LoadSaveActions.c`): load = 1, save = 0, delete = 2.

- Entry (`EnterDialog`): file list = `save\<playerName>\*.sav` (through the family directory). Clears the name buffer, copies the default name, activates the text input, and moves the cursor home then end.
- Load (`LoadSaveEnterLoad`), Save (`LoadSaveEnterSave`), Delete (`LoadSaveEnterDelete`): call `EnterDialog` with the mode.
- Row select (`LoadSaveSelectRow`): ignores rows at or past the file count. Copies the chosen file name into the load-name buffer (dialog 13) or the alternate buffer, and activates the text input.
- Scroll (`LoadDialogScroll`), drag (`LoadDialogDragScrollbar`), and visible row selection (`LoadDialogSelectVisible`) follow the same pattern as §3.3.

Confirm (`FileDialogConfirm`), button 1 = accept (button 0 = nothing):
1. Remove the extension from the entered name, append `.sav`, build `<family dir>\<name>`.
2. Load or delete: the file must exist, else the name is reverted and nothing happens.
   - Load: closes the sound, then loads the game from the path.
   - Delete: deletes the save file.
3. Save:
   - If the file already exists: text `5:110` / `5:111` (overwrite question), message box with yes/no. No (7) reverts the name and stops.
   - Saves the game. If `campaignReplay` = 1, also copies the replay path and saves the profile.
4. Final: removes the extension and keeps the last file name.

Replay file: `autosave_replay.sav` (`WindowsStartupDispatch.c`). Last-game file: `last.sav` (`WindowsMissionRuntime.c`).

Map file dialog (window 16, editor): `FileSelector.c` lists `maps\*.map` when in map mode; otherwise `\*.sav` in the family directory.

### 3.10 Options screens (S14 to S18)

Text groups: display `42`, sound `46`, speed `45`, difficulty `153`, game options `310`, plus `15` and `44` where labels are shared. Label ids for the items are read from the calls in `OptionsWindows.c` (e.g. `42:0` title on display; `45:2` game speed; `45:3` scroll speed; `46:10`/`46:11` sound labels) *(exact item-label mapping unverified for each row)*.

- **Display (window 10)**: fullscreen/windowed choice (group 42, index 1 or 2 depending on the current state). Choosing a display mode posts a message (see §6). `SettingsPostDisplayMode` accepts modes 1 to 3 and returns to the city (window 1). `SettingsPostFullscreen` posts the fullscreen message and returns to the city.
- **Sound (window 11)**: four toggles (music, speech, effects, city sounds). Each toggle flips its flag. Turning music or speech or city off closes that audio stream (streams 0, 1, 2). Effects has no stream to close. Volume items for music, speech, effects and city are adjusted in steps of 1 clamped to 0..100 (`AdjustValue`), and the stream volume and the device volume are set together.
- **Sound cancel**: restores the ten saved default values (`SettingsActionDefaults`) and returns to the city.
- **Game options (window 86)**: twelve option bits (`gameOptionFlags`, bit n = `2 << n`) toggled by buttons 1..12. Button 13 returns to the city and saves the flags.
- **Speed (window 12)**: game speed and scroll speed, shown as percentages (`Percent`). Left/right adjust them.
- **Difficulty (window 69)**: choice among the difficulty levels (`difficulty + 1`), group 153, index 8 is the confirm/back item *(unverified)*. Model files are chosen per difficulty: `Pharaoh_Model_VeryEasy.txt`, `Pharaoh_Model_Easy.txt`, `Pharaoh_Model_Normal.txt`, `Pharaoh_Model_Hard.txt`, `Pharaoh_Model_Impossible.txt`, plus the matching `Figure_model_*.txt` and `Tax_Sentiment_Model_*.txt` (`WindowsStartupHost.c`).

Settings are stored in the settings file (`SettingsFile`); `settings.campaignLinks` is the campaign link table (see §4).

### 3.11 High scores (S19, window 83)

- Data: `save\highscore.jas` (`HighScoreUpdateLive.c`, `WindowsStartupDispatch.c`). Fixed-size table of records (`HighScoreRecord`, capacity `HighScoreCapacity`). Each record has a `valid` flag. Only valid records are shown and counted (`validCount`).
- Rows: name, score, and numeric fields, drawn with text and number helpers. A row with no valid records shows the empty-table text (`drawLanguage`). The record's mission name comes from the campaign mission catalogue (`missionNames`).
- Order: the stored table order; sorting is unverified (no sort call seen in the sources read).
- Scroll buttons: first/previous (direction 0) and next (direction 1). Scrolling needs more valid records than `HighScoreVisibleRows`. The scrollbar drags proportionally.
- Back: the focused button returns to the front menu (window 0) *(exact button index unverified)*.
- Keyboard: none recorded beyond the dispatcher's global Escape handling.

### 3.12 Display-mode confirmation (S20, window 62)

- Opened only when the current display mode is higher than the confirmed mode and greater than 1 (`DisplayConfirmationOpen`). Records the opening time and the previous window.
- Timeout (`DisplayConfirmationTimeout`): posts a key-down of virtual key 118 (VK_F7) and returns to the previous window.
- OK (`DisplayCheckButtonOk`): confirms the mode and returns to the previous window.

### 3.13 Generic message box and popups (S21)

- `MenuDialogAccept` / `MenuDialogReject` call the responder with accepted 1 or 0 (`MenuDialog.c`).
- Message box result codes used by the menus: type 4 = yes/no; result 6 = yes; result 7 = no.
- Popups used by the player screens: `PlayerMessageNameRequired` (accept: none), `PlayerMessageDuplicateFamily` (accept: begin new family). Message ids are not named in the sources read.

---

## 4. Campaign structure

Data: `campaign.txt` (loaded by `PlayerProfileAcceptNew` and `WindowsStartupHost.c`). Campaign state per family is saved in `save\<name>.dat` (`saveCampaignProfile`).

- `CampaignIndex`: list of `CampaignRecord` (each a `CampaignLink`), with a count.
- `CampaignLink` fields used by the menus:
  - `period` (0..8): which period (family row) the link belongs to.
  - `pathId`, `mergeIds[5]`, `mergeCount`: branching/merge information (unverified use in menus).
  - `introId`: the briefing message source.
  - `missionId`: the scenario mission number (127 = special, see §3.6).
  - `textId`, `transitionTextId`, `backgroundId`.
  - `choices[2]`, `choiceCount`: more than one choice means the mission choice window 52 is shown (`CampaignHasChoices`).
  - `played`: set when the mission has been won or unlocked.
- Periods: 9 rows in the campaign menu (0..8). Periods 0..4 have movies. Period 4 is the last movie chapter *(name mapping: pre-dynastic, archaic, old kingdom, middle kingdom, new kingdom, from `CampaignMenu.c`)*. Periods 5..8 have no movie in the menu (unverified, no movie list for them).

### Unlock rules (as the menus use them)

- `CampaignPeriodOpen(period)`: true if any link in the period is `played` and the campaign has no unfinished mission for it (`CampaignFindMission` < 0). Period 5 or above (`campaignCategory > 4`) always returns true. *(Exact meaning of the `CampaignFindMission` test: unverified.)*
- `CampaignAnyMissionPlayed`: true if any link is played.
- `CampaignAnyPeriodOpen`: true if any of periods 0..8 is open.
- `MissionIsUnlocked(missionId, finalMissionId, finalMissionUnlocked)`: true unless the mission equals the final mission and the final mission is not unlocked.
- `CampaignUnlockAll`: sets `played` on every link (cheat unlock, see §5).
- Family row availability (campaign menu, family mode): row `i` is available if `i` is not the latest period (`latestPeriod`) and the row's period is valid and its lock mask is set (`CampaignMenuPeriodLockMask`, bits above 255). *(Mask semantics: unverified.)*
- Explore mode: a row is available if the period is valid and its lock mask is clear. *(Unverified mapping against the family rule.)*
- `latestPeriod`: after a chapter ends (`CampaignContinue.c`), it is set to the settings campaign value + 1. Chapter 5 plays the win movie. Chapters below 9 set the selected period and open the family view.

---

## 5. Keyboard and mouse shortcuts (menu context)

- Escape on the front menu: opens the exit confirmation (S22).
- Escape on the startup dispatcher: `WindowsStartupDispatchEscape` (behaviour per window: unverified).
- Right press on player selection: returns to front menu (window 0).
- Right press on front-menu buttons: ignored.
- Right release during a timed transition: ends the transition and opens the stored window (`WindowTimedTransition`, id 4).
- Cheat input (window 85) and Alt+F unlock: city context only; out of scope here.
- Text input: name input, save/load name, and map name use the text input field; Home and End move the cursor (`KeyboardHome`, `KeyboardEnd`).

---

## 6. Settings file and display actions

- Settings struct fields used by menus: `soundEffectsEnabled`, `soundMusicEnabled`, `soundSpeechEnabled`, `soundCityEnabled` (bytes), `soundEffectsVolume`, `soundMusicVolume`, `soundSpeechVolume`, `soundCityVolume` (dwords), `campaignLink`, `classicalNames`, `missionId`, `campaign`, `cpu` (used for movie size selection).
- Display mode messages: window message 256 (WM_KEYDOWN) with key values 117 (fullscreen), 118 (F7 for confirm timeout), and 117 plus the selected mode (1..3) for display modes. Used only internally; web port should map these to direct calls.

---

## 7. Sounds and music

| Where | File | Behaviour |
|---|---|---|
| Logo screen, front menu, main menu | `audio\music\setup.mp3` | Looped on channel 0 while music is enabled and digital sound is ready. |
| Mission runtime | `audio\music\battle.mp3` | Not a menu track (out of scope). |
| Button click | `audio\wavs\button.wav` | Loaded by `WindowsSound.c` *(where it is played from the menus: unverified)*. |
| Restore on map start | `playRestoreSound` *(file name unverified)* | Played when starting from map selection. |
| Campaign mission intermezzo | `wavs\Fanfare_Nu1.wav`, `wavs\Fanfare_Nu5.wav` | Not a menu track. |

Music enable and volume are taken from `SettingsFile`. Stopping music on Continue and resume calls `stopMenuSound`.

---

## 8. Data sources summary

| Data | Source | Order |
|---|---|---|
| Player profiles | `Save\*.dat` in the game folder (names without extension) | Case-insensitive sort |
| Family save files | `save\<name>\*.sav` | Scan order (unverified sort) |
| Custom maps | `maps\*.map` | Scan order (unverified sort) |
| High scores | `save\highscore.jas`, fixed table | Stored order |
| Campaign | `campaign.txt` (index), `save\<name>.dat` (progress) | Stored order |
| Editor guide | `mission editor guide.txt` | Help text |

Path note: the game uses `\` separators in paths. The web port should map them to its own file-API paths.

---

## 9. Text ids used by the menus (quick reference)

| Group | Used by |
|---|---|
| 30 | Front menu labels (`0`, `2`, `3`, `4`, `5`) |
| 292 | Player selection title (3) and buttons (0, 1, 2, 4) |
| 293 | Main menu title (5), campaign family/explore titles (5, 6), main menu items (0..4, 7) |
| 294 | Campaign menu rows, footers (41, 42), explore buttons (38, 39), unavailable messages (36, 37) |
| 197 | Name choices grid (0..41) |
| 31 | Name input header (0) |
| 13 | Prompts and name input buttons (5, 8), start-button prompt (7 on the logo screen) |
| 18 | Name choices button (3) |
| 5 | Confirm/popup messages (0, 1, 110, 111, 141, 142) |
| 42, 45, 46, 153, 310, 15, 44 | Options screens |
| 298 | Mission briefing and map selection goals (6, 7, 8) |
| 44 | Mission objectives buttons (220, 221), unavailable (217) |
| 62 | Demo notice (9) *(unused by menus)* |

Literal English text is not recorded in the sources read, except where a comment states it. All literals above are *unverified* until checked against the text file.

---

## 10. Open questions

1. Exact sg3 background file and image group/index for each screen. Resolved in `web/js/ui/menuImages.js`: the sprite tag equals the sg3 group number in `Pharaoh_Unloaded.sg3` (tag 7 logo `C3title.BMP`, tag 14 front menu `title.bmp`, tag 29 player selection `FE_Registry.BMP`, tag 31 family menu `FE_ChooseGame.BMP`, tag 11 options `Senate.bmp`, tag 18 mission backdrop `0_fired.BMP`). Campaign titles and map selection use tag 28 (`Picture9.bmp`) and, from id 19 on, tag 37 of `expansion.sg3`. Still open: the briefing background (the C only shows the 181x140 picture tag 28), high scores, and the load/save dialog (drawn with panels, no sprite seen). Open bug: `web/js/assets/spriteCache.js` `imageIndex()` returns the 1-based `firstImage + offset` but `decodeSg3Image` takes a 0-based index, so `groupUrl()` shows the image after the one meant; it should return `firstImage - 1 + offset`. Note: `web/js/ui/menuImages.js` depends on that fix.
2. Which of the four player-selection labels (`292:0`, `292:1`, `292:2`, `292:4`) maps to which action; the sources show the table but not the handler per button.
3. Exact label mapping for the options screens and the text id for each item.
4. Whether `CampaignFindMission` / lock-mask semantics match the intended family unlock rule.
5. Sort order for save files and custom maps (no sort call seen).
6. Transition condition from the logo screen to the front menu, and whether a first-run "no profile" path is special.
7. Behaviour of Escape in each child window (only front menu is confirmed).
8. Literal English text for all `Pharaoh_Text.eng` ids (needs the text file, not in these sources).
9. Support web site URL (`state->supportWebsite`) value.
10. Music and sound file for the restore sound and button click on menus.
