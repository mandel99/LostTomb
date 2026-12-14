#include "ui/CityMessagePolicy.h"
#include "ui/WarningIds.h"
#include "ui/MessageIds.h"

uint32_t CityMessageShouldPopup(
    const CityMessagePolicyContext *c,int32_t message,
    const int16_t *parameters)
{
  uint32_t result;

  result = 1;
  if (message == MessageGift) {
    return result;
  }
  if (message == MessageNilometerPredictionPerfect) {
    if (((*c->messageOptions) & 2) != 0) {
      CityWarningPost(c->warnings,WarningFloodPerfect);
      return 0;
    }
  }
  else if (message == MessageNilometerPredictionExcellent) {
    if (((*c->messageOptions) & 2) != 0) {
      CityWarningPost(c->warnings,WarningFloodExcellent);
      return 0;
    }
  }
  else if (message == MessageNilometerPredictionGood) {
    if (((*c->messageOptions) & 2) != 0) {
      CityWarningPost(c->warnings,WarningFloodGood);
      return 0;
    }
  }
  else {
    if (message != MessageNilometerPredictionMediocre) {
      if (message != MessageNilometerPredictionMediocreOsiris) {
        if (message != MessageNilometerPredictionPoor) {
          if (message != MessageNilometerPredictionPoorOsiris) {
            if (message == MessageNilometerPredictionNoInundation) {
              if (((*c->messageOptions) & 2) == 0) {
                return 1;
              }
              CityWarningPost(c->warnings,WarningFloodFail);
              return 0;
            }
            if (message == MessagePriceIncrease) {
              if (((*c->messageOptions) & 0x80) == 0) {
                return 1;
              }
              CityWarningPost(c->warnings,WarningPriceIncrease);
              return 0;
            }
            if (message == MessagePriceDecrease) {
              if (((*c->messageOptions) & 0x80) == 0) {
                return 1;
              }
              CityWarningPost(c->warnings,WarningPriceDecrease);
              return 0;
            }
            if (message == MessagePharaohLowersWages) {
              if (((*c->messageOptions) & 0x200) == 0) {
                return 1;
              }
              CityWarningPost(c->warnings,WarningWagesLoweredInKingdom);
              return 0;
            }
            if (message == MessagePharaohRaisesWages) {
              if (((*c->messageOptions) & 0x200) == 0) {
                return 1;
              }
              CityWarningPost(c->warnings,WarningWagesRaisedInKingdom);
              return 0;
            }
            if (message == MessageTradeDecreasesWithCity) {
              if (((*c->messageOptions) & 0x100) == 0) {
                return 1;
              }
              CityWarningPost(c->warnings,WarningTradeDecreasesWithCity);
              return 0;
            }
            if (message == MessageTradeIncreasesWithCity) {
              if (((*c->messageOptions) & 0x100) == 0) {
                return 1;
              }
              CityWarningPost(c->warnings,WarningTradeIncreasesWithCity);
              return 0;
            }
            if (message == MessageTextTemplate) {
              if (*parameters != 0xc0) {
                return 1;
              }
              if (((*c->messageOptions) & 0x10) == 0) {
                return 1;
              }
              CityWarningPost(c->warnings,WarningKingdomStandingClimbs);
              return 0;
            }
            if (((message >= MessageFirstPopulationMilestone) && (message <= MessageFirstPopulationMilestone + 9)) && (((*c->messageOptions) & 4) != 0)) {
              CityWarningPost(c->warnings,WarningPopulationMilestoneReached);
              return 0;
            }
            if ((((message >= MessageSmallBlessingFromOsiris) && (message <= MessageSmallBlessingFromBast)) || (message == MessageMinorBlessingFromRaTrade)) &&
               (((*c->messageOptions) & 0x40) != 0)) {
              CityWarningPost(c->warnings,WarningMinorGodBlessingReceived);
              return 0;
            }
            if (((message >= MessageCommonFestival) && (message <= MessageGrandFestival)) && (((*c->messageOptions) & 0x20) != 0)) {
              CityWarningPost(c->warnings,WarningFestivalStarting);
              return 0;
            }
            if (message != MessageCompliancePossibleDebens) {
              if (message != MessageCompliancePossibleStorageYards) {
                if (message == MessageDiseaseStrikes) {
                  if (((*c->messageOptions) & 0x400) == 0) {
                    return 1;
                  }
                  CityWarningPost(c->warnings,WarningDiseaseStrikes);
                  return 0;
                }
                if (message == MessageMalaria) {
                  if (((*c->messageOptions) & 0x800) == 0) {
                    return 1;
                  }
                  CityWarningPost(c->warnings,WarningMalariaStrikes);
                  return 0;
                }
                if (message != MessageEmployeesNeeded) {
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
