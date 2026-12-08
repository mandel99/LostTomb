#ifndef PHARAOH_UI_POLITICAL_ACTIONS_H
#define PHARAOH_UI_POLITICAL_ACTIONS_H
#include <stdint.h>
enum PharaohRequestPopupKind {
  PHARAOH_REQUEST_POPUP_MESSAGE,
  PHARAOH_REQUEST_POPUP_RELIEF_FORCE,
  PHARAOH_REQUEST_POPUP_GOODS
};
/* The player fields are the first city record (player 0 at 0x00EAAC28). */
typedef struct PharaohPoliticalState {
  uint8_t popup_answer;                  /* 0x00D3B439 */
  int32_t current_request;               /* 0x006057E4 */
  int32_t button_parameter;              /* 0x00D3B198 */
  uint8_t empire_service_legions;        /* 0x00EA5EDD */
  int32_t mission_continue_months_left;  /* 0x00EA5D44 */
  int32_t salary_rank;                   /* 0x00EA450C */
  int32_t salary_amount;                 /* 0x00EA4508 */
  int32_t selected_gift_size;            /* 0x00EA5DC8 */
  int32_t personal_savings;              /* 0x00EA5CC0 */
  uint8_t window_id;                     /* 0x00E38DDA */
  uint8_t redraw_request;                /* 0x00E38DCA */
  const int32_t *salary_by_rank;         /* 0x005D0320 */
  const int32_t *gift_cost;              /* 0x00EA5DE4 */
} PharaohPoliticalState;
/* Native constants: request statuses 0 and -6..-1, popup texts 0x62, 0x64,
   0x0A, 0x0C, 0x0E, 8 and 6, three gift sizes and windows 0x2C, 7 and 9. */
typedef struct PharaohPoliticalRules {
  int32_t request_none, no_waterborne_companies, no_waterborne_in_service,
      no_companies, no_companies_in_service, request_troops, request_short;
  int32_t popup_no_waterborne, popup_no_waterborne_in_service,
      popup_no_companies, popup_no_companies_in_service, popup_relief_force,
      popup_not_enough, popup_dispatch_goods;
  int32_t gift_sizes, window_set_salary, window_advisors, window_building_info;
} PharaohPoliticalRules;
typedef struct PharaohPoliticalContext {
  PharaohPoliticalState *state;
  const PharaohPoliticalRules *rules;
  int32_t (*request_status)(void *, int32_t, int32_t *); /* 0x0044D520 */
  void (*dispatch_request)(void *, int32_t); /* 0x0044C1A0 */
  /* 0x004264D0 */
  void (*show_popup)(void *, int32_t, enum PharaohRequestPopupKind);
  void (*estimate_salary)(void *); /* 0x0045A970 */
  void (*update_kingdom_explanation)(void *); /* 0x0046EC70 */
  void (*send_gift)(void *); /* 0x0046EDD0 */
  void *user_data;
} PharaohPoliticalContext;
void pharaoh_political_answer_request(PharaohPoliticalContext *);
void pharaoh_political_request_button(PharaohPoliticalContext *);
void pharaoh_political_set_salary_rank(PharaohPoliticalContext *);
void pharaoh_political_select_gift(PharaohPoliticalContext *);
void pharaoh_political_send_gift(PharaohPoliticalContext *);
void pharaoh_political_update_gift_costs(
    int32_t personal_savings, int32_t gift_costs[3]);
#endif
