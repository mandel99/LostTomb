#include "pharaoh/runtime/placement_destructors.h"

#include "pharaoh/monuments/monument_objects.h"
#include "pharaoh/runtime/platform_measure_speed.h"

#include <stddef.h>
#include <stdint.h>

enum {
    PHARAOH_PLACEMENT_ELEMENT_SIZE = 52
};

static void set_vtable(void *object, uint32_t address)
{
    *(uint32_t *) object = address;
}

static void destroy_empty_elements(void *base, int32_t count)
{
    uintptr_t element = (uintptr_t) base +
        (size_t) PHARAOH_PLACEMENT_ELEMENT_SIZE * (uint32_t) count;

    while (--count >= 0) {
        element -= PHARAOH_PLACEMENT_ELEMENT_SIZE;
        (void) element;
        pharaoh_actor_walking_no_operation();
    }
}

/* Complete typed C translation of Pharaoh.exe 0x004E5290. */
void pharaoh_placement_base_destroy(void *object)
{
    set_vtable(object, 0x0056F698u);
    destroy_empty_elements(&((PharaohMonumentObjectHeader *) object)->base_part, 1);
}

/* Complete typed C translation of Pharaoh.exe 0x00545FA0. */
void pharaoh_placement_extended_base_destroy(void *object)
{
    set_vtable(object, 0x005701A0u);
    pharaoh_placement_base_destroy(object);
}

/* Complete typed C translation of Pharaoh.exe 0x00401390. */
void pharaoh_placement_destroy_00401390(void *object)
{
    set_vtable(object, 0x0056F438u);
    destroy_empty_elements(((PharaohAbuSimbelObject *) object)->parts, 16);
    pharaoh_placement_base_destroy(object);
}

/* Complete typed C translation of Pharaoh.exe 0x0040D780. */
void pharaoh_placement_destroy_0040d780(void *object)
{
    set_vtable(object, 0x0056F48Cu);
    destroy_empty_elements(((PharaohLibraryObject *) object)->parts, 25);
    pharaoh_placement_base_destroy(object);
}

/* Complete typed C translation of Pharaoh.exe 0x00416F00. */
void pharaoh_placement_destroy_00416f00(void *object)
{
    set_vtable(object, 0x0056F4DCu);
    destroy_empty_elements(((PharaohCaesareumObject *) object)->parts, 9);
    pharaoh_placement_base_destroy(object);
}

/* Complete typed C translation of Pharaoh.exe 0x004E6530. */
void pharaoh_placement_destroy_004e6530(void *object)
{
    set_vtable(object, 0x0056F6E8u);
    destroy_empty_elements(((PharaohLighthouseObject *) object)->parts, 2);
    pharaoh_placement_base_destroy(object);
}

/* Complete typed C translation of Pharaoh.exe 0x00545630. */
void pharaoh_placement_destroy_00545630(void *object)
{
    set_vtable(object, 0x00570160u);
    destroy_empty_elements(((PharaohSmallRoyalTombObject *) object)->parts, 167);
    pharaoh_placement_extended_base_destroy(object);
}

/* Complete typed C translation of Pharaoh.exe 0x0054F360. */
void pharaoh_placement_destroy_0054f360(void *object)
{
    set_vtable(object, 0x005701E8u);
    destroy_empty_elements(((PharaohGrandRoyalTombObject *) object)->parts, 513);
    pharaoh_placement_extended_base_destroy(object);
}

/* Complete typed C translation of Pharaoh.exe 0x00555D70. */
void pharaoh_placement_destroy_00555d70(void *object)
{
    set_vtable(object, 0x00570228u);
    destroy_empty_elements(((PharaohLargeRoyalTombObject *) object)->parts, 437);
    pharaoh_placement_extended_base_destroy(object);
}

/* Complete typed C translation of Pharaoh.exe 0x00558AD0. */
void pharaoh_placement_destroy_00558ad0(void *object)
{
    set_vtable(object, 0x00570268u);
    destroy_empty_elements(((PharaohMediumRoyalTombObject *) object)->parts, 158);
    pharaoh_placement_extended_base_destroy(object);
}
