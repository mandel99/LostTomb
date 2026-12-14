#include "ui/MessageTokens.h"

#include <stdio.h>
#include "religion/GodIds.h"

enum {
    LoadUnits = 100,
    RankTextFirst = 11,
    ResourceNameTextFirst = 54,
    ForeignArmyTextFirst = 28,
    MessageGods = 5
};

static bool RequestAmountIsInLoads(int32_t resource)
{
    switch (resource) {
        case MessageResourceStone:
        case MessageResourceLimestone:
        case MessageResourceGranite:
        case MessageResourceSandstone:
        case MessageResourceMarble:
        case MessageResourceChariots:
        case MessageResourceWeapons:
        case MessageResourceDeben:
            return false;
        default:
            return true;
    }
}

static int16_t ShownMessageCity(const MessageTokenContext *context)
{
    return context->message->phrases[context->useAlternate ?
        MessagePhraseReasonCity : MessagePhraseCity];
}

static int16_t ShownMessageResource(const MessageTokenContext *context)
{
    return context->message->phrases[context->useAlternate ?
        MessagePhraseReasonItem : MessagePhraseItem];
}

static const char *FormatNumber(TextBuffer buffer, int32_t value)
{
    (void) snprintf(buffer.data, buffer.capacity, "%d", value);
    return buffer.data;
}

int32_t MessageInvasionRunning(
    const MessageTokenContext *context)
{
    const void *event = context->nextInvasion(context->userData, NULL);
    while (event != NULL) {
        if (context->eventIsRunning(context->userData, event)) {
            return 1;
        }
        event = context->nextInvasion(context->userData, event);
    }
    return 0;
}

const char *MessageTokenRequestAmount(
    MessageTokenContext *context)
{
    int32_t amount =
        context->message->phrases[MessagePhraseDeliveredAmount];
    int32_t resource = context->message->phrases[MessagePhraseItem];
    if (RequestAmountIsInLoads(resource)) {
        amount *= LoadUnits;
    }
    return FormatNumber(context->requestAmountBuffer, amount);
}

const char *MessageTokenPlayerRank(
    const MessageTokenContext *context)
{
    return context->lookupText(context->userData, TextGroupPlayerRanks,
        context->playerRank + RankTextFirst);
}

const char *MessageTokenPlayerName(
    MessageTokenContext *context)
{
    if (context->playerTitleId != 0) {
        const char *title = context->lookupText(context->userData,
            TextGroupPlayerIncarnations, context->playerTitleId);
        (void) snprintf(context->titleBuffer.data, context->titleBuffer.capacity,
            context->playerTitleFormat, context->playerName, title);
        return context->titleBuffer.data;
    }
    return context->playerName;
}

const char *MessageTokenCityName(
    const MessageTokenContext *context)
{
    int32_t group = context->classicalCityNames ?
        TextGroupCityNamesClassical : TextGroupCityNames;
    int32_t nameId = context->cities[ShownMessageCity(context)].nameId;
    return context->lookupText(context->userData, group, nameId);
}

const char *MessageTokenAmount(MessageTokenContext *context)
{
    int32_t amount = context->message->phrases[context->useAlternate ?
        MessagePhraseReasonAmount : MessagePhraseAmount];
    if (RequestAmountIsInLoads(ShownMessageResource(context))) {
        amount *= LoadUnits;
    }
    return FormatNumber(context->amountBuffer, amount);
}

const char *MessageTokenResourceName(
    const MessageTokenContext *context)
{
    return context->lookupText(context->userData,
        TextGroupResourceNames,
        ShownMessageResource(context) + ResourceNameTextFirst);
}

const char *MessageTokenTimeAllotted(
    MessageTokenContext *context)
{
    return FormatNumber(context->timeAllottedBuffer,
        context->message->phrases[MessagePhraseMonthsToComply]);
}

const char *MessageTokenTravelTime(
    MessageTokenContext *context)
{
    return FormatNumber(context->travelTimeBuffer,
        context->message->phrases[MessagePhraseMonthsToComply]);
}

const char *MessageTokenTimeUntilAttack(
    MessageTokenContext *context)
{
    return FormatNumber(context->timeUntilAttackBuffer,
        context->message->phrases[MessagePhraseMonthsLeft]);
}

const char *MessageTokenReasonPhrase(
    MessageTokenContext *context)
{
    context->useAlternate = true;
    context->formatEventText(context->userData,
        context->message->phrases[MessagePhraseText],
        context->reasonPhraseBuffer.data, context->reasonPhraseBuffer.capacity,
        context->useAlternate);
    context->useAlternate = false;
    return context->reasonPhraseBuffer.data;
}

const char *MessageTokenPharaohName(
    const MessageTokenContext *context)
{
    return context->lookupText(context->userData,
        TextGroupPharaohNames, context->nameId);
}

const char *MessageTokenForeignArmy(
    const MessageTokenContext *context)
{
    return context->lookupText(context->userData, TextGroupEnemyNames,
        (int32_t) context->enemyType + ForeignArmyTextFirst);
}

const char *MessageTokenGod(
    const MessageTokenContext *context)
{
    const uint8_t *variants = (const uint8_t *)
        &context->message->phrases[MessagePhraseVariants];
    uint8_t god = variants[context->useAlternate ? Ra : 0];
    if (god >= MessageGods) {
        god = Osiris;
    }
    return context->lookupText(
        context->userData, TextGroupGodNames, god);
}
