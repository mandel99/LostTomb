/**
 * Image rules and shape tables of the royal tombs (native game/monuments/RoyalTombImages.c rules, smallShapes, mediumShapes,
 * largeShapes and grandShapes) and the blocking tiles of the finished chambers (game/monuments/ImageUpdates.c tombShapes).
 */

/** Sprite group value that stands for no group (native TombSpriteNone). */
export const TOMB_SPRITE_NONE = -1;

/**
 * Image rules by index: working group, idle group, working phase step, working orientation step, idle phase step and idle
 * orientation step (native struct ImageRule: cold group, hot group, cold phase, cold orientation, hot phase, hot orientation).
 */
export const TOMB_IMAGE_RULES = Object.freeze([
  Object.freeze([791, 792, 1, 1, 0, 1]),
  Object.freeze([793, 794, 1, 1, 0, 1]),
  Object.freeze([795, 796, 1, 1, 0, 1]),
  Object.freeze([797, 798, 1, 1, 0, 1]),
  Object.freeze([-1, -1, 0, 0, 0, 0]),
  Object.freeze([799, 800, 1, 1, 0, 1]),
  Object.freeze([801, 802, 1, 1, 0, 1]),
  Object.freeze([803, 804, 1, 1, 0, 1]),
  Object.freeze([805, -1, 1, 0, 0, 0]),
  Object.freeze([807, -1, 0, 1, 0, 0]),
  Object.freeze([808, -1, 0, 1, 0, 0]),
  Object.freeze([809, -1, 0, 1, 0, 0]),
  Object.freeze([810, 811, 1, 1, 0, 1]),
  Object.freeze([828, 829, 1, 1, 0, 1]),
  Object.freeze([830, 831, 1, 1, 0, 1]),
  Object.freeze([832, 833, 1, 1, 0, 1]),
  Object.freeze([834, 835, 1, 1, 0, 1]),
  Object.freeze([836, 837, 1, 1, 0, 1]),
  Object.freeze([844, -1, 0, 0, 0, 0]),
  Object.freeze([846, -1, 0, 1, 0, 0]),
  Object.freeze([838, 839, 1, 1, 0, 1]),
  Object.freeze([840, 841, 1, 1, 0, 1]),
  Object.freeze([842, 843, 1, 1, 0, 1]),
  Object.freeze([847, -1, 0, 1, 0, 0]),
  Object.freeze([848, -1, 0, 1, 0, 0]),
  Object.freeze([849, 850, 1, 1, 0, 1]),
  Object.freeze([851, 852, 1, 1, 0, 1]),
  Object.freeze([853, 854, 1, 1, 0, 1]),
  Object.freeze([855, 856, 1, 1, 0, 1]),
  Object.freeze([857, 858, 1, 1, 0, 1]),
  Object.freeze([859, 860, 1, 1, 0, 1]),
  Object.freeze([861, 862, 1, 1, 0, 1]),
  Object.freeze([863, 864, 1, 1, 0, 1]),
  Object.freeze([865, 866, 1, 1, 0, 1]),
  Object.freeze([867, 868, 1, 1, 0, 1]),
  Object.freeze([873, -1, 0, 0, 0, 0]),
  Object.freeze([875, -1, 0, 1, 0, 0]),
  Object.freeze([869, 870, 1, 1, 0, 1]),
  Object.freeze([871, 872, 1, 1, 0, 1]),
  Object.freeze([876, -1, 0, 1, 0, 0]),
  Object.freeze([877, -1, 0, 1, 0, 0]),
  Object.freeze([878, 879, 1, 1, 0, 1]),
  Object.freeze([880, 881, 1, 1, 0, 1]),
  Object.freeze([882, 883, 1, 1, 0, 1]),
  Object.freeze([884, 885, 1, 1, 0, 1]),
  Object.freeze([886, 887, 1, 1, 0, 1]),
  Object.freeze([888, 889, 1, 1, 0, 1]),
  Object.freeze([890, 891, 1, 1, 0, 1]),
  Object.freeze([892, 893, 1, 1, 0, 1]),
  Object.freeze([894, 895, 1, 1, 0, 1]),
  Object.freeze([896, 897, 1, 1, 0, 1]),
  Object.freeze([898, 899, 1, 1, 0, 1]),
  Object.freeze([900, 901, 1, 1, 0, 1]),
  Object.freeze([908, -1, 0, 0, 0, 0]),
  Object.freeze([910, -1, 0, 1, 0, 0]),
  Object.freeze([902, 903, 1, 1, 0, 1]),
  Object.freeze([904, 905, 1, 1, 0, 1]),
  Object.freeze([906, 907, 1, 1, 0, 1]),
  Object.freeze([911, -1, 0, 1, 0, 0]),
  Object.freeze([912, -1, 0, 1, 0, 0]),
  Object.freeze([913, 914, 1, 1, 0, 1]),
].map((rule) => ({ cold: rule[0], hot: rule[1], coldPhase: rule[2], coldOrientation: rule[3], hotPhase: rule[4], hotOrientation: rule[5] })));

/** Rule index by chamber kind for the small, medium, large and grand tombs (native smallShapes to grandShapes). */
export const TOMB_SHAPE_RULES = Object.freeze([
  Object.freeze([0, 1, 2, 3, 4, 4, 5, 4, 4, 4, 4, 4, 4, 4, 4, 6, 7, 8, 9, 4, 4, 4, 4, 4, 4, 4, 4, 10, 11, 12]),
  Object.freeze([13, 14, 15, 4, 4, 4, 4, 4, 4, 16, 17, 4, 4, 4, 4, 4, 4, 18, 19, 20, 21, 22, 4, 4, 4, 4, 4, 23, 24, 25]),
  Object.freeze([26, 27, 28, 4, 29, 30, 31, 32, 33, 4, 4, 4, 34, 4, 4, 4, 4, 35, 36, 4, 4, 4, 37, 38, 4, 4, 4, 39, 40, 41]),
  Object.freeze([42, 43, 44, 4, 45, 4, 46, 47, 48, 4, 4, 49, 50, 51, 52, 4, 4, 53, 54, 4, 4, 4, 4, 4, 55, 56, 57, 58, 59, 60]),
]);

/**
 * Tiles of a 6 by 6 chamber that block walkers, by pattern and view (native tombShapes): each list holds the tile indexes
 * (row * 6 + column) of the chamber.
 */
export const TOMB_BLOCKED_TILES = Object.freeze([
  Object.freeze([
    Object.freeze([1, 7]),
    Object.freeze([6, 7]),
    Object.freeze([0, 6]),
    Object.freeze([0, 1]),
  ]),
  Object.freeze([
    Object.freeze([0, 1, 2, 6, 7, 8]),
    Object.freeze([1, 2, 7, 8, 13, 14]),
    Object.freeze([6, 7, 8, 12, 13, 14]),
    Object.freeze([0, 1, 6, 7, 12, 13]),
  ]),
  Object.freeze([
    Object.freeze([0, 1, 2]),
    Object.freeze([2, 8, 14]),
    Object.freeze([12, 13, 14]),
    Object.freeze([0, 6, 12]),
  ]),
  Object.freeze([
    Object.freeze([2, 8, 14]),
    Object.freeze([12, 13, 14]),
    Object.freeze([0, 6, 12]),
    Object.freeze([0, 1, 2]),
  ]),
  Object.freeze([
    Object.freeze([3, 4, 9, 10, 15, 16, 21, 22, 27, 28]),
    Object.freeze([18, 19, 20, 21, 22, 24, 25, 26, 27, 28]),
    Object.freeze([0, 6, 12, 18, 24, 1, 7, 13, 19, 25]),
    Object.freeze([0, 1, 2, 3, 4, 6, 7, 8, 9, 10]),
  ]),
  Object.freeze([
    Object.freeze([0, 1, 2, 3, 4, 6, 7, 8, 9, 10, 12, 13, 14, 15, 16]),
    Object.freeze([2, 8, 14, 20, 26, 3, 9, 15, 21, 27, 4, 10, 16, 22, 28]),
    Object.freeze([12, 13, 14, 15, 16, 18, 19, 20, 21, 22, 24, 25, 26, 27, 28]),
    Object.freeze([0, 6, 12, 18, 24, 1, 7, 13, 19, 25, 2, 8, 14, 20, 26]),
  ]),
  Object.freeze([
    Object.freeze([0, 14]),
    Object.freeze([12, 14]),
    Object.freeze([2, 14]),
    Object.freeze([0, 2]),
  ]),
  Object.freeze([
    Object.freeze([0, 1, 2, 3, 4, 6, 7, 8, 9, 10]),
    Object.freeze([3, 9, 15, 21, 27, 4, 10, 16, 22, 28]),
    Object.freeze([18, 19, 20, 21, 22, 24, 25, 26, 27, 28]),
    Object.freeze([0, 6, 12, 18, 24, 1, 7, 13, 19, 25]),
  ]),
]);
