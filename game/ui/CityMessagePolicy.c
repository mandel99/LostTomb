#include "ui/CityMessagePolicy.h"
#include "ui/WarningIds.h"

uint32_t CityMessageShouldPopup(
    const CityMessagePolicyContext *c,int32_t message,
    const int16_t *parameters)
{
  uint32_t result;

  result = 1;
  if (message == 0x84) {
    return result;
  }
  if (message == 0x15d) {
    if (((*c->messageOptions) & 2) != 0) {
      CityWarningPost(c->warnings,WarningFloodPerfect);
      return 0;
    }
  }
  else if (message == 0x15c) {
    if (((*c->messageOptions) & 2) != 0) {
      CityWarningPost(c->warnings,WarningFloodExcellent);
      return 0;
    }
  }
  else if (message == 0x15b) {
    if (((*c->messageOptions) & 2) != 0) {
      CityWarningPost(c->warnings,WarningFloodGood);
      return 0;
    }
  }
  else {
    if (message != 0x156) {
      if (message != 0x15a) {
        if (message != 0x157) {
          if (message != 0x159) {
            if (message == 0x158) {
              if (((*c->messageOptions) & 2) == 0) {
                return 1;
              }
              CityWarningPost(c->warnings,WarningFloodFail);
              return 0;
            }
            if (message == 0x115) {
              if (((*c->messageOptions) & 0x80) == 0) {
                return 1;
              }
              CityWarningPost(c->warnings,WarningPriceIncrease);
              return 0;
            }
            if (message == 0x116) {
              if (((*c->messageOptions) & 0x80) == 0) {
                return 1;
              }
              CityWarningPost(c->warnings,WarningPriceDecrease);
              return 0;
            }
            if (message == 0x10c) {
              if (((*c->messageOptions) & 0x200) == 0) {
                return 1;
              }
              CityWarningPost(c->warnings,WarningWagesLoweredInKingdom);
              return 0;
            }
            if (message == 0x10b) {
              if (((*c->messageOptions) & 0x200) == 0) {
                return 1;
              }
              CityWarningPost(c->warnings,WarningWagesRaisedInKingdom);
              return 0;
            }
            if (message == 0x112) {
              if (((*c->messageOptions) & 0x100) == 0) {
                return 1;
              }
              CityWarningPost(c->warnings,WarningTradeDecreasesWithCity);
              return 0;
            }
            if (message == 0x111) {
              if (((*c->messageOptions) & 0x100) == 0) {
                return 1;
              }
              CityWarningPost(c->warnings,WarningTradeIncreasesWithCity);
              return 0;
            }
            if (message == 0x83) {
              if (*parameters != 0xc0) {
                return 1;
              }
              if (((*c->messageOptions) & 0x10) == 0) {
                return 1;
              }
              CityWarningPost(c->warnings,WarningKingdomStandingClimbs);
              return 0;
            }
            if (((99 < message) && (message < 0x6e)) && (((*c->messageOptions) & 4) != 0)) {
              CityWarningPost(c->warnings,WarningPopulationMilestoneReached);
              return 0;
            }
            if ((((0x140 < message) && (message < 0x146)) || (message == 0x14b)) &&
               (((*c->messageOptions) & 0x40) != 0)) {
              CityWarningPost(c->warnings,WarningMinorGodBlessingReceived);
              return 0;
            }
            if (((0x88 < message) && (message < 0x8c)) && (((*c->messageOptions) & 0x20) != 0)) {
              CityWarningPost(c->warnings,WarningFestivalStarting);
              return 0;
            }
            if (message != 0x135) {
              if (message != 0x13a) {
                if (message == 0x146) {
                  if (((*c->messageOptions) & 0x400) == 0) {
                    return 1;
                  }
                  CityWarningPost(c->warnings,WarningDiseaseStrikes);
                  return 0;
                }
                if (message == 0x148) {
                  if (((*c->messageOptions) & 0x800) == 0) {
                    return 1;
                  }
                  CityWarningPost(c->warnings,WarningMalariaStrikes);
                  return 0;
                }
                if (message != 0x88) {
                  return 1;
                }
                if (((*c->messageOptions) & 0x1000) == 0) {
                  return 1;
                }
                CityWarningPost(c->warnings,WarningEmployeesNeeded);
                return 0;
              }
              if (((*c->messageOptions) & 8) == 0) {
                return result;
              }
            }
            CityWarningPost(c->warnings,WarningComplianceNowPossibleGoodsAutomaticallyDispatched);
            ScenarioRequestDispatch(c->requests,(*c->currentRequest));
            return 0;
          }
          if (((*c->messageOptions) & 2) == 0) {
            return result;
          }
        }
        CityWarningPost(c->warnings,WarningFloodPoor);
        return 0;
      }
      if (((*c->messageOptions) & 2) == 0) {
        return result;
      }
    }
    CityWarningPost(c->warnings,WarningFloodMediocre);
    result = 0;
  }
  return result;
}
