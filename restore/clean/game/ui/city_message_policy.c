#include "pharaoh/ui/city_message_policy.h"
#include "pharaoh/ui/warning_ids.h"

uint32_t pharaoh_city_message_should_popup(
    const PharaohCityMessagePolicyContext *c,int32_t message,
    const int16_t *parameters)
{
  uint32_t result;

  result = 1;
  if (message == 0x84) {
    return result;
  }
  if (message == 0x15d) {
    if (((*c->message_options) & 2) != 0) {
      pharaoh_city_warning_post(c->warnings,WarningFloodPerfect);
      return 0;
    }
  }
  else if (message == 0x15c) {
    if (((*c->message_options) & 2) != 0) {
      pharaoh_city_warning_post(c->warnings,WarningFloodExcellent);
      return 0;
    }
  }
  else if (message == 0x15b) {
    if (((*c->message_options) & 2) != 0) {
      pharaoh_city_warning_post(c->warnings,WarningFloodGood);
      return 0;
    }
  }
  else {
    if (message != 0x156) {
      if (message != 0x15a) {
        if (message != 0x157) {
          if (message != 0x159) {
            if (message == 0x158) {
              if (((*c->message_options) & 2) == 0) {
                return 1;
              }
              pharaoh_city_warning_post(c->warnings,WarningFloodFail);
              return 0;
            }
            if (message == 0x115) {
              if (((*c->message_options) & 0x80) == 0) {
                return 1;
              }
              pharaoh_city_warning_post(c->warnings,WarningPriceIncrease);
              return 0;
            }
            if (message == 0x116) {
              if (((*c->message_options) & 0x80) == 0) {
                return 1;
              }
              pharaoh_city_warning_post(c->warnings,WarningPriceDecrease);
              return 0;
            }
            if (message == 0x10c) {
              if (((*c->message_options) & 0x200) == 0) {
                return 1;
              }
              pharaoh_city_warning_post(c->warnings,WarningWagesLoweredInKingdom);
              return 0;
            }
            if (message == 0x10b) {
              if (((*c->message_options) & 0x200) == 0) {
                return 1;
              }
              pharaoh_city_warning_post(c->warnings,WarningWagesRaisedInKingdom);
              return 0;
            }
            if (message == 0x112) {
              if (((*c->message_options) & 0x100) == 0) {
                return 1;
              }
              pharaoh_city_warning_post(c->warnings,WarningTradeDecreasesWithCity);
              return 0;
            }
            if (message == 0x111) {
              if (((*c->message_options) & 0x100) == 0) {
                return 1;
              }
              pharaoh_city_warning_post(c->warnings,WarningTradeIncreasesWithCity);
              return 0;
            }
            if (message == 0x83) {
              if (*parameters != 0xc0) {
                return 1;
              }
              if (((*c->message_options) & 0x10) == 0) {
                return 1;
              }
              pharaoh_city_warning_post(c->warnings,WarningKingdomStandingClimbs);
              return 0;
            }
            if (((99 < message) && (message < 0x6e)) && (((*c->message_options) & 4) != 0)) {
              pharaoh_city_warning_post(c->warnings,WarningPopulationMilestoneReached);
              return 0;
            }
            if ((((0x140 < message) && (message < 0x146)) || (message == 0x14b)) &&
               (((*c->message_options) & 0x40) != 0)) {
              pharaoh_city_warning_post(c->warnings,WarningMinorGodBlessingReceived);
              return 0;
            }
            if (((0x88 < message) && (message < 0x8c)) && (((*c->message_options) & 0x20) != 0)) {
              pharaoh_city_warning_post(c->warnings,WarningFestivalStarting);
              return 0;
            }
            if (message != 0x135) {
              if (message != 0x13a) {
                if (message == 0x146) {
                  if (((*c->message_options) & 0x400) == 0) {
                    return 1;
                  }
                  pharaoh_city_warning_post(c->warnings,WarningDiseaseStrikes);
                  return 0;
                }
                if (message == 0x148) {
                  if (((*c->message_options) & 0x800) == 0) {
                    return 1;
                  }
                  pharaoh_city_warning_post(c->warnings,WarningMalariaStrikes);
                  return 0;
                }
                if (message != 0x88) {
                  return 1;
                }
                if (((*c->message_options) & 0x1000) == 0) {
                  return 1;
                }
                pharaoh_city_warning_post(c->warnings,WarningEmployeesNeeded);
                return 0;
              }
              if (((*c->message_options) & 8) == 0) {
                return result;
              }
            }
            pharaoh_city_warning_post(c->warnings,WarningComplianceNowPossibleGoodsAutomaticallyDispatched);
            pharaoh_scenario_request_dispatch(c->requests,(*c->current_request));
            return 0;
          }
          if (((*c->message_options) & 2) == 0) {
            return result;
          }
        }
        pharaoh_city_warning_post(c->warnings,WarningFloodPoor);
        return 0;
      }
      if (((*c->message_options) & 2) == 0) {
        return result;
      }
    }
    pharaoh_city_warning_post(c->warnings,WarningFloodMediocre);
    result = 0;
  }
  return result;
}
