/** Month-end extras of the day step: message delays, message sort and the monthly autosave hook (GameDayTick). */
import { test } from "node:test";
import assert from "node:assert/strict";
import { createMessageQueue, sortMessages } from "../js/sim/cityMessages.js";

test("the message sort puts used records first, newest sequence first, and follows the shown message", () => {
  const queue = createMessageQueue();
  queue.records[1].type = 5; queue.records[1].sequence = 3;
  queue.records[4].type = 6; queue.records[4].sequence = 9;
  queue.records[7].type = 7; queue.records[7].sequence = 5;
  queue.shownIndex = 1;
  sortMessages(queue);
  assert.deepEqual(queue.records.slice(0, 4).map((record) => record.sequence), [9, 5, 3, 0]);
  assert.equal(queue.messagesUsed, 3);
  assert.equal(queue.shownIndex, 2);
  assert.equal(queue.scrollLimit, 0);
});

test("the scroll limit is the used count beyond the ten rows of the list", () => {
  const queue = createMessageQueue();
  for (let index = 0; index < 14; index++) { queue.records[index].type = 1; queue.records[index].sequence = index + 1; }
  queue.listScroll = 3;
  sortMessages(queue);
  assert.equal(queue.scrollLimit, 4);
  assert.equal(queue.listScroll, 3);
});
