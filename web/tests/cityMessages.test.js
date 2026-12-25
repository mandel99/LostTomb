/** Tests of the city message queue, publication, popup policy, categories and token expansion. */
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  MESSAGE_CAPACITY, QUEUE_DELAY_TICKS, MessageId, MessageOption, WarningId, createMessageQueue,
  createMessageRecord, findFreeRecord, formatMessageText, messageCategory, messageTextId, messageTokens,
  processQueue, publish, shouldPopup, sortMessages,
} from "../js/sim/cityMessages.js";
import { deleteListedMessage } from "../js/ui/messages/messageList.js";

/**
 * A city state with a fresh message queue.
 * @returns {Object} state with cityMessages, options and year/month
 */
function newState() {
  return { cityMessages: createMessageQueue(), messageOptions: 0, year: 1200, month: 3 };
}

test("a right click on a list row deletes the message and moves a scroll at the limit up by one", () => {
  const state = newState();
  const records = state.cityMessages.records;
  for (let index = 0; index < 13; index++) Object.assign(records[index], { type: 1, sequence: index });
  sortMessages(state.cityMessages);
  assert.equal(state.cityMessages.scrollLimit, 3);
  state.cityMessages.listScroll = 3;
  deleteListedMessage(state, 0);
  assert.equal(records[0].sequence, 11, "the newest message is gone");
  assert.equal(state.cityMessages.messagesUsed, 12);
  assert.equal(state.cityMessages.listScroll, 2);
  deleteListedMessage(state, 12);
  assert.equal(state.cityMessages.messagesUsed, 12, "an empty row deletes nothing");
});

test("text ids shift message ids into the text file numbering", () => {
  assert.equal(messageTextId(50), 149);
  assert.equal(messageTextId(51), 250);
});

test("message categories group army, request, gift, employment and illness messages", () => {
  assert.equal(messageCategory(MessageId.ForeignArmyMonthsAway), 5);
  assert.equal(messageCategory(MessageId.Request), 4);
  assert.equal(messageCategory(MessageId.Gift), 8);
  assert.equal(messageCategory(MessageId.EmployeesNeeded), 1);
  assert.equal(messageCategory(MessageId.Pestilence), 6);
  assert.equal(messageCategory(MessageId.CommonFestival), 0);
});

test("a gift always pops up, even with every option set", () => {
  const decision = shouldPopup(65535, MessageId.Gift, null);
  assert.deepEqual(decision, { popup: true, warning: null, dispatchCompliance: false });
});

test("an option bit replaces the popup of a message with its warning", () => {
  assert.deepEqual(shouldPopup(0, MessageId.NilometerPredictionPerfect, null),
    { popup: true, warning: null, dispatchCompliance: false });
  assert.deepEqual(shouldPopup(MessageOption.Nilometer, MessageId.NilometerPredictionPerfect, null),
    { popup: false, warning: WarningId.FloodPerfect, dispatchCompliance: false });
  assert.equal(shouldPopup(MessageOption.Disease, MessageId.DiseaseStrikes, null).warning, WarningId.DiseaseStrikes);
});

test("a plain poor flood prediction always posts its warning, as the native policy does", () => {
  const decision = shouldPopup(0, MessageId.NilometerPredictionPoor, null);
  assert.deepEqual(decision, { popup: false, warning: WarningId.FloodPoor, dispatchCompliance: false });
  assert.equal(shouldPopup(0, MessageId.NilometerPredictionPoorOsiris, null).popup, true);
});

test("a text template pops up unless it is a kingdom standing message with its option set", () => {
  const standing = [192];
  assert.equal(shouldPopup(MessageOption.KingdomStanding, MessageId.TextTemplate, [5]).popup, true);
  assert.equal(shouldPopup(0, MessageId.TextTemplate, standing).popup, true);
  assert.deepEqual(shouldPopup(MessageOption.KingdomStanding, MessageId.TextTemplate, standing),
    { popup: false, warning: WarningId.KingdomStandingClimbs, dispatchCompliance: false });
});

test("a compliance message posts a warning and asks for the goods, except storage yards without its option", () => {
  assert.deepEqual(shouldPopup(0, MessageId.CompliancePossibleDebens, null),
    { popup: false, warning: WarningId.ComplianceNowPossible, dispatchCompliance: true });
  assert.equal(shouldPopup(0, MessageId.CompliancePossibleStorageYards, null).popup, true);
  assert.equal(shouldPopup(MessageOption.Compliance, MessageId.CompliancePossibleStorageYards, null).dispatchCompliance, true);
});

test("message categories and the queue table have the native sizes", () => {
  const queue = createMessageQueue();
  assert.equal(queue.records.length, MESSAGE_CAPACITY);
  assert.equal(queue.queue.length, 20);
  assert.equal(findFreeRecord(queue.records), 0);
  queue.records[0] = { ...createMessageRecord(), type: 7 };
  assert.equal(findFreeRecord(queue.records), 1);
});

test("publishing a popup message while the city window is open shows it at once", () => {
  const state = newState();
  const shown = [];
  state.cityMessages.onDialog = (event) => shown.push(event);
  const index = publish(state, 500, { argument0: 9, phrases: [-1, -1, -1] });
  assert.equal(index, 0);
  assert.equal(state.cityMessages.records[0].type, 500);
  assert.equal(state.cityMessages.records[0].isRead, true);
  assert.equal(state.cityMessages.records[0].parameter1, 9);
  assert.deepEqual(shown, [{ message: 500, templated: false, index: 0, popup: true }]);
  assert.equal(state.cityMessages.delay, QUEUE_DELAY_TICKS);
});

test("messages published outside the city window wait in the queue and show after the delay", () => {
  const state = newState();
  const shown = [];
  state.cityMessages.onDialog = (event) => shown.push(event.message);
  publish(state, 500, { cityWindow: false });
  publish(state, 501, { cityWindow: false });
  processQueue(state, { cityWindow: false });
  assert.deepEqual(shown, []);
  // The first record carries sequence 0, which the queue reads as an empty slot (as the native does).
  processQueue(state);
  assert.deepEqual(shown, [501]);
  assert.equal(state.cityMessages.delay, QUEUE_DELAY_TICKS);
  for (let tick = 0; tick < QUEUE_DELAY_TICKS; tick++) processQueue(state);
  assert.equal(state.cityMessages.delay, 0);
});

test("a message that carries a disaster or invasion layout flags the city as special", () => {
  const state = newState();
  assert.equal(state.cityMessages.problemCount, 0);
  state.cityMessages.subtypeOf = () => 1;
  publish(state, 510, { forcePopup: false });
  assert.equal(state.specialMessageFlag, true);
  // The same cell lights the go-to-problem button of the sidebar (native problemCount).
  assert.equal(state.cityMessages.problemCount, 1);
});

test("a message of another layout leaves the trouble spot count alone", () => {
  const state = newState();
  publish(state, 510, { forcePopup: false });
  assert.equal(state.cityMessages.problemCount, 0);
  assert.equal(state.specialMessageFlag, undefined);
});

test("a policy warning is recorded on the state for the city screen", () => {
  const state = newState();
  publish(state, MessageId.Malaria, { options: MessageOption.Malaria });
  assert.deepEqual(state.cityWarnings.filter((slot) => slot.inUse).map((slot) => slot.warningId), [WarningId.MalariaStrikes]);
  assert.equal(state.cityMessages.buttonAlert, true);
});

test("token text replaces [name] tokens and fails on unknown or open tokens", () => {
  const tokens = new Map([["city", "Thebes"], ["amount", "300"]]);
  assert.equal(formatMessageText("[amount] loads for [city].", tokens), "300 loads for Thebes.");
  assert.equal(formatMessageText("[unknown]", tokens), null);
  assert.equal(formatMessageText("open [city", tokens), null);
});

test("message tokens count loads for goods that are not unit based and read the god by reason", () => {
  const lookup = {
    playerRank: 2, enemyType: 0,
    rankName: (rank) => `rank${rank}`, cityName: (index) => `city${index}`,
    pharaohName: () => "Ramses", foreignArmyName: () => "army", godName: (god) => `god${god}`,
    resourceName: (resource) => `res${resource}`, formatPhrase: () => "reason",
  };
  const record = createMessageRecord();
  record.phrases[10] = 3;
  record.phrases[5] = 1;
  record.phrases[14] = (1 << 8) | 2;
  const values = messageTokens(record, lookup);
  assert.equal(values.get("amount_granted")(), "300");
  assert.equal(values.get("god")(), "god2");
  assert.equal(values.get("greeting")(), "rank2");
  assert.equal(messageTokens(record, lookup, true).get("god")(), "god1");
  record.phrases[5] = 10;
  assert.equal(messageTokens(record, lookup).get("amount_granted")(), "3");
});

test("unknown god bytes name Osiris", () => {
  const lookup = {
    playerRank: 0, enemyType: 0, rankName: () => "", cityName: () => "", pharaohName: () => "",
    foreignArmyName: () => "", godName: (god) => `god${god}`, resourceName: () => "", formatPhrase: () => "",
  };
  const record = createMessageRecord();
  record.phrases[14] = 9;
  assert.equal(messageTokens(record, lookup).get("god")(), "god0");
});

test("every filed message leaves an open command window, also when the table is full", () => {
  const state = newState();
  let left = 0;
  state.cityMessages.leaveCommandWindow = () => { left += 1; };
  publish(state, 510, { forcePopup: false });
  assert.equal(left, 1);
  for (const record of state.cityMessages.records) record.type = 510;
  assert.equal(publish(state, 510, { forcePopup: false }), -1);
  assert.equal(left, 2);
});
