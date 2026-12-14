#pragma once

/* The five gods in the order of their temples (60 to 64), temple complexes
   (65 to 69) and player record columns. */
typedef enum God {
    Osiris = 0,
    Ra = 1,
    Ptah = 2,
    Seth = 3,
    Bast = 4,
    GodCount = 5
} God;

/* The scenario word per god (0x007848E2). The editor cycles it through 0, 1
   and 2; a temple complex needs a god that is not 0 and the mood of a god
   with 2 drops faster. */
typedef enum GodStatus {
    GodStatusUnknown = 0,
    GodStatusLocal = 1,
    GodStatusPatron = 2
} GodStatus;

/* The festival prepared in the player record. Size 4 pleases every god but
   Bast, whose own festival it is. */
typedef enum FestivalSize {
    FestivalNone = 0,
    FestivalCommon = 1,
    FestivalLavish = 2,
    FestivalGrand = 3,
    FestivalOfBast = 4
} FestivalSize;
