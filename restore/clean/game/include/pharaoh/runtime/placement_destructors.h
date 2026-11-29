#ifndef PHARAOH_RUNTIME_PLACEMENT_DESTRUCTORS_H
#define PHARAOH_RUNTIME_PLACEMENT_DESTRUCTORS_H

/* Native placement objects are polymorphic byte layouts.  The translated
   destructors intentionally expose the receiver as an untyped object. */
void pharaoh_placement_destroy_00401390(void *object);
void pharaoh_placement_destroy_0040d780(void *object);
void pharaoh_placement_destroy_00416f00(void *object);
void pharaoh_placement_base_destroy(void *object);
void pharaoh_placement_destroy_004e6530(void *object);
void pharaoh_placement_destroy_00545630(void *object);
void pharaoh_placement_extended_base_destroy(void *object);
void pharaoh_placement_destroy_0054f360(void *object);
void pharaoh_placement_destroy_00555d70(void *object);
void pharaoh_placement_destroy_00558ad0(void *object);

#endif
