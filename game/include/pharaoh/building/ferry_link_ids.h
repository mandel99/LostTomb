#ifndef PHARAOH_BUILDING_FERRY_LINK_IDS_H
#define PHARAOH_BUILDING_FERRY_LINK_IDS_H
/* The ferry landing link state 0x00BCA310 while a ferry landing tool is
   active. Placing a first landing (0x00486020) sets 1 and posts "place
   the other ferry landing"; the preview 0x0046FEF0 picks an unlinked
   existing landing as the first end with 2 and, from 1, links the second
   end with 3; the allocation 0x0046A400 links the next landing to the
   first end and 0x00486020 then clears the state. Cancelling the tool
   deletes a pending first landing (1) and clears 2. */
typedef enum PharaohFerryLinkState {
    FerryLinkNone = 0,
    FerryLinkFirstPlaced = 1,
    FerryLinkExistingFirst = 2,
    FerryLinkSecondLinked = 3
} PharaohFerryLinkState;
#endif
