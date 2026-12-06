#include "pharaoh/runtime/placement_destructors.h"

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
    uint8_t *bytes = (uint8_t *) object;

    set_vtable(object, 0x0056F698u);
    destroy_empty_elements(bytes + 12, 1);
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
    uint8_t *bytes = (uint8_t *) object;

    set_vtable(object, 0x0056F438u);
    destroy_empty_elements(bytes + 0x4c, 16);
    pharaoh_placement_base_destroy(object);
}

/* Complete typed C translation of Pharaoh.exe 0x0040D780. */
void pharaoh_placement_destroy_0040d780(void *object)
{
    uint8_t *bytes = (uint8_t *) object;

    set_vtable(object, 0x0056F48Cu);
    destroy_empty_elements(bytes + 0x4c, 25);
    pharaoh_placement_base_destroy(object);
}

/* Complete typed C translation of Pharaoh.exe 0x00416F00. */
void pharaoh_placement_destroy_00416f00(void *object)
{
    uint8_t *bytes = (uint8_t *) object;

    set_vtable(object, 0x0056F4DCu);
    destroy_empty_elements(bytes + 0x4c, 9);
    pharaoh_placement_base_destroy(object);
}

/* Complete typed C translation of Pharaoh.exe 0x004E6530. */
void pharaoh_placement_destroy_004e6530(void *object)
{
    uint8_t *bytes = (uint8_t *) object;

    set_vtable(object, 0x0056F6E8u);
    destroy_empty_elements(bytes + 0x4c, 2);
    pharaoh_placement_base_destroy(object);
}

/* Complete typed C translation of Pharaoh.exe 0x00545630. */
void pharaoh_placement_destroy_00545630(void *object)
{
    uint8_t *bytes = (uint8_t *) object;

    set_vtable(object, 0x00570160u);
    destroy_empty_elements(bytes + 0x1e5c, 167);
    pharaoh_placement_extended_base_destroy(object);
}

/* Complete typed C translation of Pharaoh.exe 0x0054F360. */
void pharaoh_placement_destroy_0054f360(void *object)
{
    uint8_t *bytes = (uint8_t *) object;

    set_vtable(object, 0x005701E8u);
    destroy_empty_elements(bytes + 0x5c88, 513);
    pharaoh_placement_extended_base_destroy(object);
}

/* Complete typed C translation of Pharaoh.exe 0x00555D70. */
void pharaoh_placement_destroy_00555d70(void *object)
{
    uint8_t *bytes = (uint8_t *) object;

    set_vtable(object, 0x00570228u);
    destroy_empty_elements(bytes + 0x4ee0, 437);
    pharaoh_placement_extended_base_destroy(object);
}

/* Complete typed C translation of Pharaoh.exe 0x00558AD0. */
void pharaoh_placement_destroy_00558ad0(void *object)
{
    uint8_t *bytes = (uint8_t *) object;

    set_vtable(object, 0x00570268u);
    destroy_empty_elements(bytes + 0x1cbc, 158);
    pharaoh_placement_extended_base_destroy(object);
}
