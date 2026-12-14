#pragma once

/* Native placement objects are polymorphic byte layouts.  The translated
   destructors intentionally expose the receiver as an untyped object. */
void PlacementDestroyAbuSimbel(void *object);
void PlacementDestroyLibrary(void *object);
void PlacementDestroyCaesareum(void *object);
void PlacementBaseDestroy(void *object);
void PlacementDestroyLighthouse(void *object);
void PlacementDestroySmallRoyalTomb(void *object);
void PlacementExtendedBaseDestroy(void *object);
void PlacementDestroyGrandRoyalTomb(void *object);
void PlacementDestroyLargeRoyalTomb(void *object);
void PlacementDestroyMediumRoyalTomb(void *object);
