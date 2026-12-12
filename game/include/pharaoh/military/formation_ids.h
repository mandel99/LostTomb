#ifndef PHARAOH_MILITARY_FORMATION_IDS_H
#define PHARAOH_MILITARY_FORMATION_IDS_H

/* The formation layout word (legion record +0x2A, read by the soldiers as
   their layout). The legion keys set 1 or 2 ('T', the alternate order
   picks 2) and 3 or 4 ('L'); an enemy double line (10) becomes 1 when it
   faces north or south and 2 otherwise (0x004B6FF0). The direction routine
   0x004B8130 turns 1 and 3 north or south, 2 and 4 east or west and 0 by
   the larger move, and keeps 6, 7, 8, 9 and 12. 'M' saves the layout and
   sets 6, which the legion update and the morale recovery undo when no
   enemy is left; a soldier at rest uses 7; the Bedouin invasion forms 8;
   a move order sets 0 and the charge ('N', the charge order and a charging
   soldier) sets 15. 5, 9 and 12 have no proven name. */
typedef enum PharaohFormationLayout {
    FormationLayoutColumn = 0,
    FormationLayoutTightLine = 1,
    FormationLayoutTightLineTurned = 2,
    FormationLayoutLooseLine = 3,
    FormationLayoutLooseLineTurned = 4,
    FormationLayoutMopUp = 6,
    FormationLayoutAtRest = 7,
    FormationLayoutMob = 8,
    FormationLayoutEnemyDoubleLine = 10,
    FormationLayoutCharge = 15
} PharaohFormationLayout;

/* The legion recruit request (legion record +0x46). The fort update
   0x004B76B0 sets it to the fort's soldier walker type minus 10; the
   recruiter 0x004B70C0 needs a chariot for 3 and weapons for 2 and spends
   them on the charioteer and infantry walkers it creates. */
typedef enum PharaohLegionRecruitType {
    LegionRecruitNone = 0,
    LegionRecruitArchers = 1,
    LegionRecruitInfantry = 2,
    LegionRecruitCharioteers = 3
} PharaohLegionRecruitType;

/* The invading nation kind of an invasion launch: 12 lands Egyptian
   infantry, archers and chariots from Egyptian transports, 13 sends
   Bedouin infantry in a mob. */
typedef enum PharaohInvasionNation {
    InvasionNationEgyptian = 12,
    InvasionNationBedouin = 13
} PharaohInvasionNation;

/* The formation record state byte (0x00BCB9C8, 50 records). The legion
   creation routine 0x004B6E10 takes the first record whose state is 0 and
   sets 1. */
typedef enum PharaohFormationState {
    FormationStateUnused = 0,
    FormationStateInUse = 1
} PharaohFormationState;

#endif
