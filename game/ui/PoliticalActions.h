#pragma once
#include <stdint.h>
enum RequestPopupKind {
  RequestPopupMessage,
  RequestPopupReliefForce,
  RequestPopupGoods
};
/* The player fields are the first city record (player 0 at 0x00EAAC28). */
typedef struct PoliticalState {
  uint8_t popupAnswer;                  /* 0x00D3B439 */
  int32_t currentRequest;               /* 0x006057E4 */
  int32_t buttonParameter;              /* 0x00D3B198 */
  uint8_t empireServiceLegions;        /* 0x00EA5EDD */
  int32_t missionContinueMonthsLeft;  /* 0x00EA5D44 */
  int32_t salaryRank;                   /* 0x00EA450C */
  int32_t salaryAmount;                 /* 0x00EA4508 */
  int32_t selectedGiftSize;            /* 0x00EA5DC8 */
  int32_t personalSavings;              /* 0x00EA5CC0 */
  uint8_t windowId;                     /* 0x00E38DDA */
  uint8_t redrawRequest;                /* 0x00E38DCA */
  const int32_t *salaryByRank;         /* 0x005D0320 */
  const int32_t *giftCost;              /* 0x00EA5DE4 */
} PoliticalState;
/* Native constants: request statuses 0 and -6..-1, popup texts 0x62, 0x64,
   0x0A, 0x0C, 0x0E, 8 and 6, three gift sizes and windows 0x2C, 7 and 9. */
typedef struct PoliticalRules {
  int32_t requestNone, noWaterborneCompanies, noWaterborneInService,
      noCompanies, noCompaniesInService, requestTroops, requestShort;
  int32_t popupNoWaterborne, popupNoWaterborneInService,
      popupNoCompanies, popupNoCompaniesInService, popupReliefForce,
      popupNotEnough, popupDispatchGoods;
  int32_t giftSizes, windowSetSalary, windowAdvisors, windowBuildingInfo;
} PoliticalRules;
typedef struct PoliticalContext {
  PoliticalState *state;
  const PoliticalRules *rules;
  int32_t (*requestStatus)(void *, int32_t, int32_t *); /* 0x0044D520 */
  void (*dispatchRequest)(void *, int32_t); /* 0x0044C1A0 */
  /* 0x004264D0 */
  void (*showPopup)(void *, int32_t, enum RequestPopupKind);
  void (*estimateSalary)(void *); /* 0x0045A970 */
  void (*updateKingdomExplanation)(void *); /* 0x0046EC70 */
  void (*sendGift)(void *); /* 0x0046EDD0 */
  void *userData;
} PoliticalContext;
void PoliticalAnswerRequest(PoliticalContext *);
void PoliticalRequestButton(PoliticalContext *);
void PoliticalSetSalaryRank(PoliticalContext *);
void PoliticalSelectGift(PoliticalContext *);
void PoliticalSendGift(PoliticalContext *);
void PoliticalUpdateGiftCosts(
    int32_t personalSavings, int32_t giftCosts[3]);
