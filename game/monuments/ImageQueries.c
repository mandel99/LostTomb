#include "assets/ImageGroups.h"
#include "monuments/ImageQueries.h"
#include "monuments/MonumentObjects.h"

static uint32_t Group(const MonumentQueryContext *c,int32_t id)
{return c->surface->groups[id].firstImage;}
static void Load(MonumentQueryContext *c,const char *name,int32_t slot)
{(void)SpriteLibraryLoadFile(c->libraries,name,slot);}

/* Sprite-library slots the monument queries load into. */
enum {
    LibraryScriptSlotFirst = 20,
    LibraryScriptSlotSecond = 21,
    LibraryScriptSlotThird = 22,
    LibraryScriptSlotFourth = 23,
    AbuSimbelScriptSlot = 26
};

/* 00401800: part kind and orientation precede the load; stage follows it. */
uint32_t AbuSimbelQueryImage(MonumentQueryContext *c,
    int32_t id,uint32_t *flags)
{
    const BuildingRecord *const b=&c->surface->buildings[id];
    const int32_t kind=c->parts[b->subtype].kind;
    const uint32_t view=(uint32_t)(*c->surface->orientation/2);
    const int side=view==0 || view==3;
    *flags=0;
    Load(c,"AbuSimbel",AbuSimbelScriptSlot);
    if (kind>=AbuSimbelCliffFirst && kind<=AbuSimbelCliffLast) {
        static const uint16_t groups[7][4]={
            {ImageGroupAbuSimbelCliffCornerFirst,ImageGroupAbuSimbelCliffCornerThird,ImageGroupAbuSimbelCliffCornerFourth,ImageGroupAbuSimbelCliffCornerSecond},{ImageGroupAbuSimbelCliffCornerThird,ImageGroupAbuSimbelCliffCornerFourth,ImageGroupAbuSimbelCliffCornerSecond,ImageGroupAbuSimbelCliffCornerFirst},{ImageGroupAbuSimbelCliffCornerSecond,ImageGroupAbuSimbelCliffCornerFirst,ImageGroupAbuSimbelCliffCornerThird,ImageGroupAbuSimbelCliffCornerFourth},
            {ImageGroupAbuSimbelCliffEdgeSecond,ImageGroupAbuSimbelCliffEdgeFirst,ImageGroupAbuSimbelCliffEdgeFourth,ImageGroupAbuSimbelCliffEdgeThird},{ImageGroupAbuSimbelCliffEdgeThird,ImageGroupAbuSimbelCliffEdgeSecond,ImageGroupAbuSimbelCliffEdgeFirst,ImageGroupAbuSimbelCliffEdgeFourth},{ImageGroupAbuSimbelCliffEdgeFirst,ImageGroupAbuSimbelCliffEdgeFourth,ImageGroupAbuSimbelCliffEdgeThird,ImageGroupAbuSimbelCliffEdgeSecond},{ImageGroupAbuSimbelCliffEdgeFourth,ImageGroupAbuSimbelCliffEdgeThird,ImageGroupAbuSimbelCliffEdgeSecond,ImageGroupAbuSimbelCliffEdgeFirst}
        };
        return view<4?Group(c,groups[kind][view]):0;
    }
    switch (kind) {
    case AbuSimbelMidcutBack:return side?Group(c,ImageGroupAbuSimbelMidcutBack)+(view&1)+(uint32_t)b->monumentStage*2u:
        Group(c,ImageGroupAbuSimbelMidcutBackRear)+((~view)&1);
    case AbuSimbelMidcutFront:return Group(c,ImageGroupAbuSimbelMidcutFront)+(view&1)+(side?(uint32_t)b->monumentStage*2u:14u);
    case AbuSimbelStairs:return Group(c,ImageGroupAbuSimbelStairs)+(view&1)+(b->monumentStage>0?(uint32_t)b->monumentStage*2u:0u);
    case AbuSimbelStatuesFirst:case AbuSimbelStatuesSecond:return side?Group(c,ImageGroupAbuSimbelStatues)+(view&1)+(uint32_t)b->monumentStage*2u:
        Group(c,ImageGroupAbuSimbelStatuesRear)+((~view)&1);
    default:return 0;
    }
}

/* 0040DE80: branch order retained from the pinned typed export. */
uint32_t LibraryQueryImage(MonumentQueryContext *c,
    int32_t id,uint32_t *flags)
{
  int32_t kind;
  int32_t orientation;
  int32_t stage;
  uint32_t view;
  const char *script;

  orientation = *c->surface->orientation;
  stage = c->surface->buildings[id].monumentStage;
  if (2 < stage) {
    stage = c->surface->buildings[id-c->surface->buildings[id].subtype].monumentStage;
  }
  kind = c->parts[c->surface->buildings[id].subtype].kind;
  *flags = 0;
  view = orientation / 2;
  switch(kind) {
  case 0:
    if (stage < 2) {
      *flags = 1;
      return 0;
    }
    if (4 < stage) {
      if (stage < 8) {
        script = "LibMainb1";
      }
      else if (stage < 0xb) {
        script = "LibMainb2";
      }
      else if (stage < 0xe) {
        script = "LibMainb3";
      }
      else if (stage < 0x12) {
        script = "LibMainb4";
      }
      else {
        script = "LibMainb5";
      }
      Load(c,script,LibraryScriptSlotSecond);
      return (view & 1) + (int32_t)Group(c,ImageGroupLibraryHall);
    }
    break;
  case 1:
    if (stage < 2) {
      *flags = 1;
      return 0;
    }
    if (stage < 4) break;
    if (stage < 6) {
      if (1 < (int)view) goto EmptyLot;
      script = "LibMaina1";
      goto LoadMainA;
    }
    if (stage < 7) {
      if ((int)view < 2) goto LoadMainA1;
    }
    else {
      if (8 < stage) {
        if (stage < 10) {
          if ((int)view < 2) goto LoadMainA2;
        }
        else {
          if (0xb < stage) {
            if (stage < 0xd) {
              if ((int)view < 2) goto LoadMainA3;
            }
            else {
              if (0xe < stage) {
                if (0x10 < stage) {
                  if (stage < 0x13) {
                    if (1 < (int)view) goto LoadMainC4;
                  }
                  else if (1 < (int)view) {
LoadMainC5:
                    script = "LibMainc5";
                    goto LoadMainC;
                  }
LoadMainA5:
                  script = "LibMaina5";
LoadMainA:
                  Load(c,script,LibraryScriptSlotFirst);
                  return (view & 1) + (int32_t)Group(c,ImageGroupLibraryFront);
                }
                if ((int)view < 2) goto LoadMainA4;
LoadMainC4:
                script = "LibMainc4";
                goto LoadMainC;
              }
              if ((int)view < 2) {
                script = "LibMaina4";
                goto LoadMainA;
              }
            }
LoadMainC3:
            script = "LibMainc3";
            goto LoadMainC;
          }
          if ((int)view < 2) {
            script = "LibMaina3";
            goto LoadMainA;
          }
        }
LoadMainC2:
        script = "LibMainc2";
        goto LoadMainC;
      }
      if ((int)view < 2) {
        script = "LibMaina2";
        goto LoadMainA;
      }
    }
LoadMainC1:
    script = "LibMainc1";
LoadMainC:
    Load(c,script,LibraryScriptSlotThird);
    return (view & 1) + (int32_t)Group(c,ImageGroupLibraryFrontPlain);
  case 2:
    if (stage < 2) {
      *flags = 1;
      return 0;
    }
    if (stage < 4) break;
    if (stage < 6) {
      if ((int)view < 2) {
        stage = (int32_t)Group(c,ImageGroupMonumentGround);
        *flags = 1;
        return stage;
      }
    }
    else {
      if (6 < stage) {
        if (stage < 9) {
          if ((int)view < 2) goto LoadMainC1;
        }
        else {
          if (9 < stage) {
            if (stage < 0xc) {
              if ((int)view < 2) goto LoadMainC2;
            }
            else {
              if (0xc < stage) {
                if (stage < 0xf) {
                  if ((int)view < 2) goto LoadMainC3;
                }
                else {
                  if (0x10 < stage) {
                    if (stage < 0x13) {
                      if ((int)view < 2) {
                        script = "LibMainc4";
                        goto LoadMainC;
                      }
                    }
                    else if ((int)view < 2) goto LoadMainC5;
                    goto LoadMainA5;
                  }
                  if ((int)view < 2) {
                    script = "LibMainc4";
                    goto LoadMainC;
                  }
                }
LoadMainA4:
                script = "LibMaina4";
                goto LoadMainA;
              }
              if ((int)view < 2) {
                script = "LibMainc3";
                goto LoadMainC;
              }
            }
LoadMainA3:
            script = "LibMaina3";
            goto LoadMainA;
          }
          if ((int)view < 2) {
            script = "LibMainc2";
            goto LoadMainC;
          }
        }
LoadMainA2:
        script = "LibMaina2";
        goto LoadMainA;
      }
      if ((int)view < 2) {
        script = "LibMainc1";
        goto LoadMainC;
      }
    }
LoadMainA1:
    script = "LibMaina1";
    goto LoadMainA;
  case 3:
    if (stage < 2) {
      stage = (int32_t)Group(c,ImageGroupLibraryGroundDug);
      *flags = 7;
      return stage;
    }
    if (stage < 0x10) break;
    if (stage < 0x14) {
      script = "LibExtra";
    }
    else {
      script = "LibExtra2";
      if (0x14 < stage) {
        Load(c,"LibExtra2",LibraryScriptSlotFourth);
        if ((int)view < 2) {
          return (int32_t)Group(c,ImageGroupLibraryGroundLarge);
        }
        goto ExtraThirdPart;
      }
    }
    Load(c,script,LibraryScriptSlotFourth);
    if ((int)view < 2) {
      stage = (int32_t)Group(c,ImageGroupMonumentGround);
      *flags = 1;
      return stage;
    }
ExtraThirdPart:
    return (view & 1) + (int32_t)Group(c,ImageGroupLibraryCornerSecond);
  case 4:
    if (stage < 2) {
      stage = (int32_t)Group(c,ImageGroupLibraryGroundDug);
      *flags = 7;
      return stage;
    }
    if (stage < 0x10) break;
    if (stage < 0x14) {
      script = "LibExtra";
    }
    else {
      script = "LibExtra2";
      if (0x14 < stage) {
        Load(c,"LibExtra2",LibraryScriptSlotFourth);
        if ((int)view < 2) {
          return (int32_t)Group(c,ImageGroupLibraryGroundLarge);
        }
        goto ExtraFourthPart;
      }
    }
    Load(c,script,LibraryScriptSlotFourth);
    if ((int)view < 2) {
      stage = (int32_t)Group(c,ImageGroupMonumentGround);
      *flags = 1;
      return stage;
    }
ExtraFourthPart:
    return (view & 1) + (int32_t)Group(c,ImageGroupLibraryCornerFirst);
  case 5:
    if (stage < 2) {
      *flags = 1;
      return 0;
    }
    if (stage < 0x10) {
      stage = (int32_t)Group(c,ImageGroupMonumentGround);
      *flags = 1;
      return stage;
    }
    if (stage < 0x14) {
      script = "LibExtra";
    }
    else {
      script = "LibExtra2";
      if (0x14 < stage) {
        Load(c,"LibExtra2",LibraryScriptSlotFourth);
        if ((int)view < 2) {
          return (int32_t)Group(c,ImageGroupLibraryGroundMedium);
        }
        goto ExtraFifthPart;
      }
    }
    Load(c,script,LibraryScriptSlotFourth);
    if (1 < (int)view) {
ExtraFifthPart:
      return (view & 1) + (int32_t)Group(c,ImageGroupLibrarySideFourth);
    }
    break;
  case 6:
    if (stage < 2) {
      *flags = 1;
      return 0;
    }
    if (0xf < stage) {
      if (stage < 0x14) {
        Load(c,"LibExtra",LibraryScriptSlotFourth);
        if ((int)view < 2) {
          stage = (int32_t)Group(c,ImageGroupMonumentGround);
          *flags = 1;
          return stage;
        }
      }
      else if (stage < 0x15) {
        Load(c,"LibExtra2",LibraryScriptSlotFourth);
        if ((int)view < 2) {
          stage = (int32_t)Group(c,ImageGroupMonumentGround);
          *flags = 1;
          return stage;
        }
      }
      else {
        Load(c,"LibExtra2",LibraryScriptSlotFourth);
        if ((int)view < 2) {
          return (int32_t)Group(c,ImageGroupLibraryGroundMedium);
        }
      }
ExtraSixthPart:
      return (view & 1) + (int32_t)Group(c,ImageGroupLibrarySideThird);
    }
    break;
  case 7:
    if (stage < 2) {
      *flags = 1;
      return 0;
    }
    if (stage < 0x10) {
      stage = (int32_t)Group(c,ImageGroupMonumentGround);
      *flags = 1;
      return stage;
    }
    if (0x13 < stage) {
      Load(c,"LibExtra2",LibraryScriptSlotFourth);
      if ((int)view < 2) {
        return (int32_t)Group(c,ImageGroupLibraryGroundSmall);
      }
      return (view & 1) + (int32_t)Group(c,ImageGroupLibraryGateSecond);
    }
    Load(c,"LibExtra",LibraryScriptSlotFourth);
    if ((int)view < 2) {
      stage = (int32_t)Group(c,ImageGroupMonumentGround);
      *flags = 1;
      return stage;
    }
ExtraSeventhPart:
    return (view & 1) + (int32_t)Group(c,ImageGroupLibraryGateSecond);
  case 8:
    if (stage < 2) {
      *flags = 1;
      return 0;
    }
    if (stage < 0x10) {
      stage = (int32_t)Group(c,ImageGroupMonumentGround);
      *flags = 1;
      return stage;
    }
    if (0x13 < stage) {
      Load(c,"LibExtra2",LibraryScriptSlotFourth);
      if ((int)view < 2) {
        return (int32_t)Group(c,ImageGroupLibraryGroundSmall);
      }
      return (view & 1) + (int32_t)Group(c,ImageGroupLibraryGateFirst);
    }
    Load(c,"LibExtra",LibraryScriptSlotFourth);
    if ((int)view < 2) {
      stage = (int32_t)Group(c,ImageGroupMonumentGround);
      *flags = 1;
      return stage;
    }
ExtraEighthPart:
    return (view & 1) + (int32_t)Group(c,ImageGroupLibraryGateFirst);
  case 9:
    if (stage < 2) {
      *flags = 1;
      return 0;
    }
    if (stage < 0x10) {
      stage = (int32_t)Group(c,ImageGroupMonumentGround);
      *flags = 1;
      return stage;
    }
    if (stage < 0x14) {
      script = "LibExtra";
    }
    else {
      script = "LibExtra2";
      if (0x14 < stage) {
        Load(c,"LibExtra2",LibraryScriptSlotFourth);
        if ((int)view < 2) {
          return (int32_t)Group(c,ImageGroupLibraryGroundTiny);
        }
        goto ExtraNinthPart;
      }
    }
    Load(c,script,LibraryScriptSlotFourth);
    if ((int)view < 2) {
      stage = (int32_t)Group(c,ImageGroupMonumentGround);
      *flags = 1;
      return stage;
    }
ExtraNinthPart:
    return (view & 1) + (int32_t)Group(c,ImageGroupLibrarySideSecond);
  case 10:
    if (stage < 2) {
      *flags = 1;
      return 0;
    }
    if (stage < 0x15) {
      stage = (int32_t)Group(c,ImageGroupMonumentGround);
      *flags = 1;
      return stage;
    }
    goto ExtraTenthPart;
  case 0xb:
    if (stage < 2) {
      *flags = 1;
      return 0;
    }
    if (stage < 0x15) {
      stage = (int32_t)Group(c,ImageGroupMonumentGround);
      *flags = 1;
      return stage;
    }
ExtraTenthPart:
    if (1 < (int)view) {
      return (int32_t)Group(c,ImageGroupLibraryGroundSmall);
    }
    return (int32_t)Group(c,ImageGroupLibraryGroundPaved);
  case 0xc:
    if (stage < 2) {
      *flags = 1;
      return 0;
    }
    if (stage < 0x10) {
      stage = (int32_t)Group(c,ImageGroupMonumentGround);
      *flags = 1;
      return stage;
    }
    if (stage < 0x14) {
      script = "LibExtra";
    }
    else {
      script = "LibExtra2";
      if (0x14 < stage) {
        Load(c,"LibExtra2",LibraryScriptSlotFourth);
        if ((int)view < 2) {
          return (int32_t)Group(c,ImageGroupLibraryGroundTiny);
        }
        goto ExtraTwelfthPart;
      }
    }
    Load(c,script,LibraryScriptSlotFourth);
    if ((int)view < 2) {
      stage = (int32_t)Group(c,ImageGroupMonumentGround);
      *flags = 1;
      return stage;
    }
ExtraTwelfthPart:
    return (view & 1) + (int32_t)Group(c,ImageGroupLibrarySideFirst);
  case 0xd:
    if (stage < 2) {
      *flags = 1;
      return 0;
    }
    if (0xf < stage) {
      if (stage < 0x14) {
        script = "LibExtra";
      }
      else {
        script = "LibExtra2";
      }
      Load(c,script,LibraryScriptSlotFourth);
      if (1 < (int)view) {
ExtraThirteenthPartBack:
        return (view & 1) + (int32_t)Group(c,ImageGroupLibrarySideFifthLate);
      }
ExtraThirteenthPartFront:
      return (view & 1) + (int32_t)Group(c,ImageGroupLibrarySideFifth);
    }
    break;
  case 0xe:
    if (stage < 2) {
      *flags = 1;
      return 0;
    }
    if (0xf < stage) {
      if (stage < 0x14) {
        script = "LibExtra";
      }
      else {
        script = "LibExtra2";
      }
      Load(c,script,LibraryScriptSlotFourth);
      if ((int)view < 2) goto ExtraThirteenthPartBack;
      goto ExtraThirteenthPartFront;
    }
    break;
  case 0xf:
    if (stage < 2) {
      *flags = 1;
      return 0;
    }
    if (0xf < stage) {
      if (stage < 0x14) {
        script = "LibExtra";
      }
      else {
        script = "LibExtra2";
        if (0x14 < stage) {
          Load(c,"LibExtra2",LibraryScriptSlotFourth);
          if (1 < (int)view) {
            return (int32_t)Group(c,ImageGroupLibraryGroundTiny);
          }
          goto ExtraTwelfthPart;
        }
      }
      Load(c,script,LibraryScriptSlotFourth);
      if ((int)view < 2) {
        return (view & 1) + (int32_t)Group(c,ImageGroupLibrarySideFirst);
      }
      goto EmptyLot;
    }
    break;
  case 0x10:
    if (stage < 2) {
      *flags = 1;
      return 0;
    }
    if (0xf < stage) {
      if (stage < 0x14) {
        script = "LibExtra";
      }
      else {
        script = "LibExtra2";
        if (0x14 < stage) {
          Load(c,"LibExtra2",LibraryScriptSlotFourth);
          if (1 < (int)view) {
            return (int32_t)Group(c,ImageGroupLibraryGroundTiny);
          }
          return (view & 1) + (int32_t)Group(c,ImageGroupLibrarySideSecond);
        }
      }
      Load(c,script,LibraryScriptSlotFourth);
      if ((int)view < 2) goto ExtraNinthPart;
      goto EmptyLot;
    }
    break;
  case 0x11:
    if (stage < 2) {
      *flags = 1;
      return 0;
    }
    if (stage < 0x15) {
      stage = (int32_t)Group(c,ImageGroupMonumentGround);
      *flags = 1;
      return stage;
    }
    goto ExtraEighteenthPart;
  case 0x12:
    if (stage < 2) {
      *flags = 1;
      return 0;
    }
    if (stage < 0x15) {
      stage = (int32_t)Group(c,ImageGroupMonumentGround);
      *flags = 1;
      return stage;
    }
ExtraEighteenthPart:
    if ((int)view < 2) {
      return (int32_t)Group(c,ImageGroupLibraryGroundSmall);
    }
    return (int32_t)Group(c,ImageGroupLibraryGroundPaved);
  case 0x13:
    if (stage < 2) {
      *flags = 1;
      return 0;
    }
    if (0xf < stage) {
      if (stage < 0x14) {
        script = "LibExtra";
      }
      else {
        script = "LibExtra2";
        if (0x14 < stage) {
          Load(c,"LibExtra2",LibraryScriptSlotFourth);
          if (1 < (int)view) {
            return (int32_t)Group(c,ImageGroupLibraryGroundMedium);
          }
          goto ExtraSixthPart;
        }
      }
      Load(c,script,LibraryScriptSlotFourth);
      if ((int)view < 2) {
        return (view & 1) + (int32_t)Group(c,ImageGroupLibrarySideThird);
      }
      goto EmptyLot;
    }
    break;
  case 0x14:
    if (stage < 2) {
      *flags = 1;
      return 0;
    }
    if (0xf < stage) {
      if (stage < 0x14) {
        script = "LibExtra";
      }
      else {
        script = "LibExtra2";
        if (0x14 < stage) {
          Load(c,"LibExtra2",LibraryScriptSlotFourth);
          if (1 < (int)view) {
            return (int32_t)Group(c,ImageGroupLibraryGroundMedium);
          }
          goto ExtraFifthPart;
        }
      }
      Load(c,script,LibraryScriptSlotFourth);
      if ((int)view < 2) {
        return (view & 1) + (int32_t)Group(c,ImageGroupLibrarySideFourth);
      }
      goto EmptyLot;
    }
    break;
  case 0x15:
    if (stage < 2) {
      stage = (int32_t)Group(c,ImageGroupLibraryGroundDug);
      *flags = 7;
      return stage;
    }
    if (0xf < stage) {
      if (stage < 0x14) {
        script = "LibExtra";
      }
      else {
        script = "LibExtra2";
        if (0x14 < stage) {
          Load(c,"LibExtra2",LibraryScriptSlotFourth);
          if (1 < (int)view) {
            return (int32_t)Group(c,ImageGroupLibraryGroundLarge);
          }
          goto ExtraFourthPart;
        }
      }
      Load(c,script,LibraryScriptSlotFourth);
      if ((int)view < 2) {
        return (view & 1) + (int32_t)Group(c,ImageGroupLibraryCornerFirst);
      }
      goto EmptyLot;
    }
    break;
  case 0x16:
    if (stage < 2) {
      stage = (int32_t)Group(c,ImageGroupLibraryGroundDug);
      *flags = 7;
      return stage;
    }
    if (0xf < stage) {
      if (stage < 0x14) {
        script = "LibExtra";
      }
      else {
        script = "LibExtra2";
        if (0x14 < stage) {
          Load(c,"LibExtra2",LibraryScriptSlotFourth);
          if (1 < (int)view) {
            return (int32_t)Group(c,ImageGroupLibraryGroundLarge);
          }
          goto ExtraThirdPart;
        }
      }
      Load(c,script,LibraryScriptSlotFourth);
      if ((int)view < 2) {
        return (view & 1) + (int32_t)Group(c,ImageGroupLibraryCornerSecond);
      }
      goto EmptyLot;
    }
    break;
  case 0x17:
    if (stage < 2) {
      *flags = 1;
      return 0;
    }
    if (0xf < stage) {
      if (0x13 < stage) {
        Load(c,"LibExtra2",LibraryScriptSlotFourth);
        if (1 < (int)view) {
          return (int32_t)Group(c,ImageGroupLibraryGroundSmall);
        }
        return (view & 1) + (int32_t)Group(c,ImageGroupLibraryGateFirst);
      }
      Load(c,"LibExtra",LibraryScriptSlotFourth);
      if ((int)view < 2) goto ExtraEighthPart;
    }
EmptyLot:
    stage = (int32_t)Group(c,ImageGroupMonumentGround);
    *flags = 1;
    return stage;
  case 0x18:
    if (stage < 2) {
      *flags = 1;
      return 0;
    }
    if (0xf < stage) {
      if (0x13 < stage) {
        Load(c,"LibExtra2",LibraryScriptSlotFourth);
        if (1 < (int)view) {
          return (int32_t)Group(c,ImageGroupLibraryGroundSmall);
        }
        return (view & 1) + (int32_t)Group(c,ImageGroupLibraryGateSecond);
      }
      Load(c,"LibExtra",LibraryScriptSlotFourth);
      if (1 < (int)view) goto EmptyLot;
      goto ExtraSeventhPart;
    }
    break;
  default:
    return 0;
  }
  stage = (int32_t)Group(c,ImageGroupMonumentGround);
  *flags = 1;
  return stage;
}

/* 00417310: offset is cached before loading; SG3 group is read afterwards. */
uint32_t CaesareumQueryImage(MonumentQueryContext *c,
    int32_t id,uint32_t *flags)
{
    static const uint8_t offsets[36]={0,1,2,3,4,5,6,7,8,2,5,8,1,4,7,0,3,6,
        8,7,6,5,4,3,2,1,0,6,3,0,7,4,1,8,5,2};
    const int32_t part=c->surface->buildings[id].subtype;
    const uint32_t offset=offsets[(*c->surface->orientation/2)*9+part];
    *flags=0;
    Load(c,c->stageScripts[c->surface->buildings[id-part].monumentStage],18);
    return Group(c,ImageGroupCaesareum)+offset;
}

/* 004E6A70: cornerstones and unsupported kinds leave the caller's flags untouched. */
uint32_t LighthouseQueryImage(MonumentQueryContext *c,
    int32_t id,uint32_t *flags)
{
    const BuildingRecord *const b=&c->surface->buildings[id];
    const int32_t kind=c->parts[b->subtype].kind;
    if (kind==1) return Group(c,ImageGroupNone);
    if (kind!=0) return 0;
    *flags=0;
    Load(c,c->stageScripts[b->monumentStage],19);
    return Group(c,ImageGroupLighthouse);
}

/* 005414B0; orientation and groups after SG3 load remain live. */
uint32_t SunTempleQueryImage(MonumentQueryContext *c,
    int32_t id,uint32_t *flags)
{
  int32_t variant;
  int32_t stage;

  *flags = 0;
  switch(c->parts[c->surface->buildings[id].subtype].kind) {
  case 0:
    if (c->surface->buildings[id].monumentStage < 9) {
      stage = 0;
    }
    else {
      stage = (0xc < c->surface->buildings[id].monumentStage) + 1;
    }
    variant = c->surface->buildings[id].sunTempleVariant;
    if (variant != 0) {
      if (variant == 1) {
        Load(c,c->stageScripts[stage],6);
        return (*c->surface->orientation / 2 & 1U) + Group(c,ImageGroupMonumentPartSecond);
      }
      if (variant == 2) {
        Load(c,c->stageScripts[stage],7);
        return (*c->surface->orientation / 2 & 1U) + Group(c,ImageGroupMonumentPartThird);
      }
    }
    Load(c,c->stageScripts[stage],5);
    return (*c->surface->orientation / 2 & 1U) + Group(c,ImageGroupMonumentPartFirst);
  case 1:
    if (c->surface->buildings[id].monumentStage == 2) {
      return (*c->surface->orientation / 2 & 1U) + Group(c,ImageGroupMonumentFoundation);
    }
    break;
  case 2:
    if (c->surface->buildings[id].monumentStage == 2) {
      return ((8 - *c->surface->orientation) / 2 & 3U) + 2 + Group(c,ImageGroupMonumentFoundation);
    }
    break;
  case 3:
    if (c->surface->buildings[id].monumentStage == 2) {
      return ((8 - *c->surface->orientation) / 2 + 1U & 3) + 2 + Group(c,ImageGroupMonumentFoundation);
    }
    break;
  case 4:
    if (c->surface->buildings[id].monumentStage == 2) {
      return ((8 - *c->surface->orientation) / 2 - 2U & 3) + 2 + Group(c,ImageGroupMonumentFoundation);
    }
    break;
  case 5:
    if (c->surface->buildings[id].monumentStage == 2) {
      return ((8 - *c->surface->orientation) / 2 - 1U & 3) + 2 + Group(c,ImageGroupMonumentFoundation);
    }
    break;
  case 6:
    if (c->surface->buildings[id].monumentStage == 2) {
      return (*c->surface->orientation / 2 & 1U) + 6 + Group(c,ImageGroupMonumentFoundation);
    }
    goto StageSite;
  case 7:
    if (c->surface->buildings[id].monumentStage == 2) {
      return (*c->surface->orientation / 2 - 1U & 1) + 6 + Group(c,ImageGroupMonumentFoundation);
    }
    goto StageSite;
  case 8:
    *flags = 5;
    stage = c->surface->buildings[id].monumentStage;
    if (stage == 2) {
      return Group(c,ImageGroupMonumentFoundation) + 8;
    }
    goto StageSiteImage;
  case 9:
    *flags = 5;
    stage = c->surface->buildings[id].monumentStage;
    if (stage == 2) {
      return Group(c,ImageGroupMonumentFoundation) + 9;
    }
    goto StageSiteImage;
  case 10:
    if (c->surface->buildings[id].monumentStage == 2) {
      return Group(c,ImageGroupMonumentFoundation) + 10;
    }
    goto StageSite;
  case 0xb:
    if (c->surface->buildings[id].monumentStage == 2) {
      return Group(c,ImageGroupMonumentFoundation) + 0xb;
    }
StageSite:
    *flags = 5;
    stage = c->surface->buildings[id].monumentStage;
StageSiteImage:
    return (stage==1?Group(c,ImageGroupMonumentGround):0u);
  case 0xc:
    if (c->surface->buildings[id].monumentStage == 4) {
      return Group(c,ImageGroupMonumentFoundation) + 0xc;
    }
    *flags = 5;
    if (c->surface->buildings[id].monumentStage < 1) {
      *flags = 7;
      return Group(c,ImageGroupMonumentFloor);
    }
    return Group(c,ImageGroupMonumentGround);
  default:
    return 0;
  }
  *flags = 5;
  if (c->surface->buildings[id].monumentStage != 1) {
    return Group(c,ImageGroupMonumentFloor);
  }
  return Group(c,ImageGroupMonumentGround);
}

static uint32_t Abu(void *c,int32_t id,uint32_t *f){return AbuSimbelQueryImage(c,id,f);}
static uint32_t LibraryImage(void *c,int32_t id,uint32_t *f){return LibraryQueryImage(c,id,f);}
static uint32_t Caesar(void *c,int32_t id,uint32_t *f){return CaesareumQueryImage(c,id,f);}
static uint32_t LighthouseImage(void *c,int32_t id,uint32_t *f){return LighthouseQueryImage(c,id,f);}
static uint32_t Sun(void *c,int32_t id,uint32_t *f){return SunTempleQueryImage(c,id,f);}
void MonumentBindImageQuery(MonumentImageContext *images,
    enum MonumentQueryMethod method,MonumentQueryContext *query)
{
    static uint32_t (*const methods[5])(void *,int32_t,uint32_t *)={Abu,LibraryImage,Caesar,LighthouseImage,Sun};
    images->queryImage=methods[method];images->queryUserData=query;
}
