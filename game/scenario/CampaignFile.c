#include "scenario/CampaignFile.h"

#include "runtime/SettingsIni.h"

#include <stdio.h>
#include <string.h>

enum {
    CampaignPeriodCount = 9,
    CampaignLineBytes = 200,
    CampaignNameBytes = 50,
    CampaignErrorBytes = 300,
    CampaignFileShareDenyNone = 0x40,
    CampaignFirstChoiceCoordinate = 50,
    CampaignChoiceCoordinateStep = 50
};

static const char *const campaignSectionNames[13] = {
    "[MISSION_NAMES]",
    "[PREDYNASTIC_PERIOD]",
    "[ARCHAIC_PERIOD]",
    "[OLD_KINGDOM]",
    "[MIDDLE_KINGDOM]",
    "[NEW_KINGDOM]",
    "[VALLEY_OF_THE_KINGS]",
    "[RAMSES_II]",
    "[ANCIENT_CONQUERORS]",
    "[CLEOPATRAS_ALEXANDRIA]",
    "mission",
    "choicescreen",
    "choice"
};

static const char *const campaignPeriodNames[9] = {
    "[PREDYNASTIC_PERIOD]",
    "[ARCHAIC_PERIOD]",
    "[OLD_KINGDOM]",
    "[MIDDLE_KINGDOM]",
    "[NEW_KINGDOM]",
    "[VALLEY_OF_THE_KINGS]",
    "[RAMSES_II]",
    "[ANCIENT_CONQUERORS]",
    "[CLEOPATRAS_ALEXANDRIA]"
};

static const char campaignFileMode[] = "rb";

static int32_t CampaignSectionIndex(const char *token)
{
    for (int32_t index = 0;
         index < (int32_t)(sizeof(campaignSectionNames) /
                           sizeof(campaignSectionNames[0])); ++index) {
#if defined(_MSC_VER)
        if (_stricmp(token, campaignSectionNames[index]) == 0) {
            return index;
        }
#else
        const unsigned char *left = (const unsigned char *)token;
        const unsigned char *right =
            (const unsigned char *)campaignSectionNames[index];
        while (*left != '\0' && *right != '\0') {
            unsigned char leftByte = *left++;
            unsigned char rightByte = *right++;
            if (leftByte >= 'A' && leftByte <= 'Z') {
                leftByte = (unsigned char)(leftByte + ('a' - 'A'));
            }
            if (rightByte >= 'A' && rightByte <= 'Z') {
                rightByte = (unsigned char)(rightByte + ('a' - 'A'));
            }
            if (leftByte != rightByte) {
                break;
            }
        }
        if (*left == '\0' && *right == '\0') {
            return index;
        }
#endif
    }
    return -1;
}

static void CampaignResetPendingLinkFields(CampaignLink *link)
{
    link->mergeCount = 0;
    link->introId = -1;
    link->pathId = 0;
    link->missionId = -1;
    link->transitionTextId = -1;
    link->choiceCount = 0;
}

static void CampaignReportParseError(
    const CampaignFileOperations *operations, const char *filename,
    int32_t lineNumber, const char *sourceLine, const char *error)
{
    CampaignLogError(operations, filename, lineNumber, sourceLine,
        error);
}

void CampaignLinkInitialize(CampaignLink *link)
{
    /* Native leaves merge IDs and choice padding untouched. */
    link->period = UINT8_C(0xff);
    link->pathId = 0;
    link->mergeCount = 0;
    link->introId = -1;
    link->missionId = -1;
    link->transitionTextId = -1;
    link->reserved1 = -1;
    link->textId = -1;
    link->backgroundId = -1;

    for (uint32_t choice = 0; choice < 2; ++choice) {
        const int32_t coordinate =
            CampaignFirstChoiceCoordinate +
            (int32_t)choice * CampaignChoiceCoordinateStep;
        link->choices[choice].x = coordinate;
        link->choices[choice].y = coordinate;
        link->choices[choice].textId = -1;
        link->choices[choice].pathId = 0;
    }

    link->choiceCount = 0;
    link->played = 0;
}

Campaign *CampaignInitialize(Campaign *campaign)
{
    for (uint32_t index = 0; index < CampaignIndexCapacity; ++index) {
        CampaignLinkInitialize(&campaign->index.records[index].link);
    }

    campaign->index.count = 0;
    campaign->missionNameCount = 0;
    /* The native initializer clears exactly the 65-byte path field. */
    memset(campaign->savedGamePath, 0, sizeof(campaign->savedGamePath));
    return campaign;
}

uint8_t CampaignAddLink(CampaignIndex *index,
                                  const CampaignLink *link)
{
    if (index->count >= CampaignIndexCapacity ||
        link->period >= CampaignPeriodCount) {
        return 0;
    }

    index->records[index->count].link = *link;
    ++index->count;
    return 1;
}

/* Native 0x0041AD20: each blank or control byte shifts the rest of the string
 * left by one byte, so the vacated tail bytes become zero. */
void CampaignStripControlBytes(char *text)
{
    while (*text != '\0') {
        if ((uint8_t)*text > UINT8_C(0x20)) {
            ++text;
            continue;
        }
        for (char *cursor = text; cursor[0] != '\0'; ++cursor) cursor[0] = cursor[1];
    }
}

int32_t CampaignParseInteger(const CampaignTokenContext *c,
                                       int32_t *value)
{
    char *const token = ByteTokenize(c->tokenizer, NULL,
        *c->delimiters);
    const char *digit = token;

    if (token == NULL) {
        return 0;
    }
    if (*digit == '-') {
        ++digit;
    }
    for (; *digit != '\0'; ++digit) {
        if (CrtCharacterMaskFour(c->characters,
                (int32_t)(uint8_t)*digit) == 0u) {
            return 2;
        }
    }
    *value = IniToInteger(token);
    return 1;
}

int32_t CampaignParseShort(const CampaignTokenContext *c,
                                     int16_t *value)
{
    int32_t parsedValue;
    const int32_t result = CampaignParseInteger(c, &parsedValue);
    if (result == 1) {
        *value = (int16_t)parsedValue;
    }
    return result;
}

void CampaignLogError(
                                const CampaignFileOperations *operations,
                                const char *filename, int32_t lineNumber,
                                const char *sourceLine, const char *error)
{
    char message[CampaignErrorBytes];
    (void)snprintf(message, sizeof(message), "ERR: %s line %d: %s %s", filename,
        lineNumber, sourceLine, error);
    operations->reportMessage(operations->userData, message, 0, 0);
}

int32_t CampaignLoad(Campaign *campaign,
                              const char *filename,
                              const CampaignFileOperations *operations)
{
    CampaignLink pendingLink;
    const CampaignTokenContext *const tokens = operations->tokens;
    char line[CampaignLineBytes];
    char originalLine[CampaignLineBytes];
    char generatedError[CampaignLineBytes];
    int32_t lineNumber = 0;
    uint8_t missionNamesSection = 0;
    uint8_t succeeded = 1;

    CampaignLinkInitialize(&pendingLink);
    void *file = operations->open(operations->userData, filename,
        campaignFileMode, CampaignFileShareDenyNone);
    if (file == NULL) {
        return 0;
    }

    (void)CampaignInitialize(campaign);
    while (operations->readLine(operations->userData, line,
            (int32_t)sizeof(line), file) != NULL) {
        const size_t lineBytes = strlen(line) + 1;
        memcpy(originalLine, line, lineBytes);
        ++lineNumber;
        CampaignStripControlBytes(line);
        if (line[0] == ';' || line[0] == '\0') {
            continue;
        }

        char *token = ByteTokenize(tokens->tokenizer, line,
            *tokens->delimiters);
        if (token == NULL) {
            continue;
        }
        const int32_t section = CampaignSectionIndex(token);
        if (section == 0) {
            missionNamesSection = 1;
            continue;
        }
        if (section >= 1 && section <= CampaignPeriodCount) {
            missionNamesSection = 0;
            if (pendingLink.missionId >= 0) {
                if (CampaignAddLink(&campaign->index,
                        &pendingLink) == 0) {
                    CampaignReportParseError(operations, filename, lineNumber,
                        originalLine, operations->emptyText);
                    succeeded = 0;
                    continue;
                }
                CampaignResetPendingLinkFields(&pendingLink);
            }
            pendingLink.period = (uint8_t)(section - 1);
            continue;
        }

        if (section == 10) {
            int32_t parseResult;
            int32_t parsedValue;

            if (missionNamesSection != 0) {
                CampaignReportParseError(operations, filename, lineNumber,
                    originalLine, "bad mission name");
                succeeded = 0;
                continue;
            }
            if (pendingLink.missionId >= 0) {
                if (CampaignAddLink(&campaign->index,
                        &pendingLink) == 0) {
                    CampaignReportParseError(operations, filename, lineNumber,
                        originalLine, "failed to add mission link");
                    succeeded = 0;
                    continue;
                }
                CampaignResetPendingLinkFields(&pendingLink);
            }

            parseResult = CampaignParseInteger(tokens,
                &pendingLink.missionId);
            if (parseResult != 1 || pendingLink.missionId < 0 ||
                pendingLink.missionId >= campaign->missionNameCount) {
                CampaignReportParseError(operations, filename, lineNumber,
                    originalLine, "bad mission id");
                succeeded = 0;
                continue;
            }

            parseResult = CampaignParseInteger(tokens,
                &pendingLink.introId);
            if (parseResult != 1) {
                CampaignReportParseError(operations, filename, lineNumber,
                    originalLine, "bad intro id");
                succeeded = 0;
                continue;
            }
            parseResult = CampaignParseInteger(tokens,
                &pendingLink.transitionTextId);
            if (parseResult != 1) {
                CampaignReportParseError(operations, filename, lineNumber,
                    originalLine, "bad transition text id");
                succeeded = 0;
                continue;
            }
            parseResult = CampaignParseInteger(tokens,
                &parsedValue);
            if (parseResult == 2) {
                CampaignReportParseError(operations, filename, lineNumber,
                    originalLine, "bad path_id");
                succeeded = 0;
                continue;
            }
            if (parseResult == 1) {
                if (parsedValue < 0 || parsedValue > UINT8_MAX) {
                    CampaignReportParseError(operations, filename, lineNumber,
                        originalLine, "bad path_id");
                    succeeded = 0;
                    continue;
                }
                pendingLink.pathId = (uint8_t)parsedValue;
                pendingLink.mergeCount = 0;
                for (uint32_t merge = 0; merge < 5; ++merge) {
                    if (ByteTokenize(tokens->tokenizer, NULL,
                            *tokens->delimiters) == NULL) {
                        break;
                    }
                    parseResult = CampaignParseInteger(
                        tokens, &parsedValue);
                    if (parseResult == 0) {
                        break;
                    }
                    if (parseResult == 2 || parsedValue < 0 ||
                        parsedValue > UINT8_MAX) {
                        CampaignReportParseError(operations, filename,
                            lineNumber, originalLine, "bad merge id");
                        succeeded = 0;
                        break;
                    }
                    pendingLink.mergeIds[merge] = (uint8_t)parsedValue;
                    ++pendingLink.mergeCount;
                }
            }
            continue;
        }

        if (section == 11) {
            int32_t parseResult;
            if (pendingLink.missionId < 0) {
                pendingLink.missionId = 0x7f;
            }
            if (missionNamesSection != 0) {
                CampaignReportParseError(operations, filename, lineNumber,
                    originalLine, "bad mission name");
                succeeded = 0;
                continue;
            }
            parseResult = CampaignParseInteger(tokens,
                &pendingLink.backgroundId);
            if (parseResult != 1) {
                CampaignReportParseError(operations, filename, lineNumber,
                    originalLine, "bad background id");
                succeeded = 0;
                continue;
            }
            parseResult = CampaignParseInteger(tokens,
                &pendingLink.textId);
            if (parseResult != 1) {
                CampaignReportParseError(operations, filename, lineNumber,
                    originalLine, "bad text id");
                succeeded = 0;
            }
            continue;
        }

        if (section == 12) {
            int32_t parsedValue;
            int32_t parseResult;
            if (missionNamesSection != 0) {
                CampaignReportParseError(operations, filename, lineNumber,
                    originalLine, "bad mission name");
                succeeded = 0;
                continue;
            }
            if (pendingLink.choiceCount >= 2) {
                CampaignReportParseError(operations, filename, lineNumber,
                    originalLine, "too many choices");
                succeeded = 0;
                continue;
            }

            CampaignChoice *choice =
                &pendingLink.choices[pendingLink.choiceCount];
            parseResult = CampaignParseInteger(tokens,
                &parsedValue);
            if (parseResult != 1 || parsedValue < 0 ||
                parsedValue > UINT8_MAX) {
                CampaignReportParseError(operations, filename, lineNumber,
                    originalLine, "bad path_id");
                succeeded = 0;
                continue;
            }
            choice->pathId = (uint8_t)parsedValue;
            parseResult = CampaignParseInteger(tokens,
                &choice->x);
            if (parseResult != 1) {
                CampaignReportParseError(operations, filename, lineNumber,
                    originalLine, "bad x value");
                succeeded = 0;
                continue;
            }
            parseResult = CampaignParseInteger(tokens,
                &choice->y);
            if (parseResult != 1) {
                CampaignReportParseError(operations, filename, lineNumber,
                    originalLine, "bad y value");
                succeeded = 0;
                continue;
            }
            parseResult = CampaignParseShort(tokens,
                &choice->textId);
            if (parseResult != 1) {
                CampaignReportParseError(operations, filename, lineNumber,
                    originalLine, "bad text id");
                succeeded = 0;
                continue;
            }
            ++pendingLink.choiceCount;
            continue;
        }

        if (missionNamesSection == 0) {
            CampaignReportParseError(operations, filename, lineNumber,
                originalLine, "unrecognized line");
            succeeded = 0;
            continue;
        }

        int32_t lastCharacter = (int32_t)strlen(originalLine) - 1;
        while (lastCharacter >= 0 &&
               (uint8_t)originalLine[lastCharacter] < UINT8_C(0x21)) {
            originalLine[lastCharacter] = '\0';
            --lastCharacter;
        }
        if (lastCharacter + 2 < CampaignNameBytes + 1) {
            if (lastCharacter > 0) {
                if (campaign->missionNameCount > 99) {
                    CampaignReportParseError(operations, filename, lineNumber,
                        originalLine, "max missions exceeded");
                    succeeded = 0;
                    continue;
                }
                memcpy(campaign->missionNames[campaign->missionNameCount],
                    originalLine, (size_t)lastCharacter + 2);
                ++campaign->missionNameCount;
            }
        } else {
            CampaignReportParseError(operations, filename, lineNumber,
                originalLine, "mission name too long");
            succeeded = 0;
        }
    }

    if (pendingLink.missionId >= 0) {
        if (CampaignAddLink(&campaign->index, &pendingLink) == 0) {
            CampaignReportParseError(operations, filename, lineNumber,
                originalLine, "failed to add mission link");
            succeeded = 0;
        }
    }

    for (int32_t linkIndex = 0; linkIndex < campaign->index.count;
         ++linkIndex) {
        const CampaignLink *link =
            &campaign->index.records[linkIndex].link;
        if (link->choiceCount > 1) {
            for (int32_t choiceIndex = 0;
                 choiceIndex < link->choiceCount; ++choiceIndex) {
                if (CampaignFindMission(&campaign->index,
                        link->period, linkIndex, choiceIndex) < 0) {
                    (void)snprintf(generatedError, sizeof(generatedError),
                        "%s mission %d: choice %d not found",
                        campaignPeriodNames[link->period],
                        link->missionId,
                        link->choices[choiceIndex].pathId);
                    CampaignReportParseError(operations, filename, lineNumber,
                        operations->emptyText, generatedError);
                    succeeded = 0;
                }
            }
        }
    }

    memset(campaign->missionRecords, 0, sizeof(campaign->missionRecords));
    (void)operations->close(operations->userData, file);
    return succeeded;
}

Campaign *CampaignStaticInit(Campaign *campaign)
{
    return CampaignInitialize(campaign);
}
