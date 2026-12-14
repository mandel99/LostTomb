#include "ui/PoliticalActions.h"
void PoliticalAnswerRequest(PoliticalContext *c) {
  if (c->state->popupAnswer == 1)
    c->dispatchRequest(c->userData, c->state->currentRequest);
}
void PoliticalRequestButton(PoliticalContext *c) {
  PoliticalState *s = c->state;
  const PoliticalRules *r = c->rules;
  int32_t eventId,
      status = c->requestStatus(c->userData, s->buttonParameter, &eventId),
      text = 0;
  if (status == r->requestNone)
    return;
  s->empireServiceLegions = 0;
  if (status == r->noWaterborneCompanies)
    text = r->popupNoWaterborne;
  else if (status == r->noWaterborneInService)
    text = r->popupNoWaterborneInService;
  else if (status == r->noCompanies)
    text = r->popupNoCompanies;
  else if (status == r->noCompaniesInService)
    text = r->popupNoCompaniesInService;
  else if (status == r->requestShort)
    text = r->popupNotEnough;
  if (text) {
    c->showPopup(c->userData, text, RequestPopupMessage);
    return;
  }
  if (status == r->requestTroops) {
    s->currentRequest = eventId;
    c->showPopup(c->userData, r->popupReliefForce,
                  RequestPopupReliefForce);
    return;
  }
  s->currentRequest = status - 1;
  c->showPopup(c->userData, r->popupDispatchGoods,
                RequestPopupGoods);
  s->redrawRequest = 1;
}
void PoliticalSetSalaryRank(PoliticalContext *c) {
  PoliticalState *s = c->state;
  int32_t old;
  if (s->missionContinueMonthsLeft > 0)
    return;
  s->salaryRank = s->buttonParameter;
  s->salaryAmount = s->salaryByRank[s->salaryRank];
  c->estimateSalary(c->userData);
  c->updateKingdomExplanation(c->userData);
  old = s->windowId;
  s->redrawRequest = 1;
  s->windowId = (uint8_t)(old == c->rules->windowSetSalary
                     ? c->rules->windowAdvisors
                     : c->rules->windowBuildingInfo);
}
void PoliticalSelectGift(PoliticalContext *c) {
  PoliticalState *s = c->state;
  int32_t gift = s->buttonParameter;
  if (gift >= 1 && gift <= c->rules->giftSizes &&
      s->giftCost[gift - 1] > s->personalSavings)
    return;
  s->selectedGiftSize = gift - 1;
  s->redrawRequest = 1;
}
void PoliticalSendGift(PoliticalContext *c) {
  PoliticalState *s = c->state;
  if (s->giftCost[0] > s->personalSavings)
    return;
  c->sendGift(c->userData);
  s->windowId = (uint8_t)c->rules->windowAdvisors;
  s->redrawRequest = 1;
}

/* Complete C translation of Pharaoh.exe 0x004E7DB0. */
void PoliticalUpdateGiftCosts(
    int32_t personalSavings, int32_t giftCosts[3]) {
  giftCosts[0] = personalSavings / 8 + 20;
  giftCosts[1] = personalSavings / 4 + 50;
  giftCosts[2] = personalSavings / 2 + 100;
}
