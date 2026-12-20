/**
 * Formation layout numbers (game/military/FormationIds.h, FormationLayout): the line, column and mob shapes that
 * a military formation takes. Only the layouts the ported military code names are listed.
 */

/** Layout of a formation's members on the map (FormationLayout in FormationIds.h). */
export const FormationLayout = Object.freeze({
  Column: 0,
  TightLine: 1,
  TightLineTurned: 2,
  LooseLine: 3,
  LooseLineTurned: 4,
  MopUp: 6,
  AtRest: 7,
  Mob: 8,
  EnemyDoubleLine: 10,
  Charge: 15,
});
