#include "pharaoh/monuments/complex_monument_tables.h"

/* Byte-exact copy of Pharaoh.exe 0x0056F348..0x0056F428. */
const uint8_t pharaoh_abu_simbel_stage_table[PHARAOH_ABU_SIMBEL_STAGE_BYTES] = {
    3, 0, 0, 1, 3, 0, 0, 4, 3, 0, 0, 7, 3, 0, 0, 10,
    3, 0, 0, 2, 3, 0, 0, 5, 3, 0, 0, 8, 3, 0, 0, 11,
    3, 0, 0, 3, 3, 0, 0, 6, 3, 0, 0, 9, 3, 0, 0, 12,
    4, 1, 1, 1, 4, 1, 5, 1, 4, 1, 2, 1, 4, 1, 4, 1,
    4, 0, 0, 10, 4, 1, 1, 2, 4, 0, 0, 11, 4, 1, 5, 2,
    4, 0, 0, 8, 4, 1, 2, 2, 4, 0, 0, 12, 4, 1, 4, 2,
    4, 0, 0, 7, 4, 1, 1, 3, 4, 1, 5, 3, 4, 0, 0, 9,
    4, 1, 4, 3, 4, 1, 1, 4, 4, 1, 2, 3, 4, 1, 4, 4,
    4, 0, 0, 4, 4, 1, 1, 5, 4, 0, 0, 5, 4, 1, 5, 4,
    4, 0, 0, 6, 4, 1, 4, 5, 4, 0, 0, 1, 4, 1, 1, 6,
    4, 0, 0, 2, 4, 1, 2, 4, 4, 1, 5, 5, 4, 1, 3, 1,
    4, 1, 2, 5, 4, 0, 0, 3, 4, 1, 4, 6, 4, 1, 1, 7,
    4, 1, 5, 6, 4, 1, 2, 6, 4, 1, 4, 7, 4, 1, 1, 8,
    4, 1, 4, 8, 4, 1, 1, 9, 4, 1, 4, 9, 4, 1, 3, 2,
};

const char *const pharaoh_caesareum_stage_names[PHARAOH_CAESAREUM_STAGE_NAME_COUNT] = {
    "caesareum1", "caesareum2", "caesareum3", "caesareum4", "caesareum5",
    "caesareum6", "caesareum7", "caesareum8", "caesareum9", "caesareum10",
    "caesareum11", "caesareum12", "caesareum13", "caesareum14", "caesareum15",
    "caesareum16", "caesareum17", "caesareum18", "caesareum19", "caesareum20",
};

const char *const pharaoh_lighthouse_stage_names[PHARAOH_LIGHTHOUSE_STAGE_NAME_COUNT] = {
    "LtHouse1", "LtHouse2", "LtHouse3", "LtHouse4", "LtHouse5",
    "LtHouse6", "LtHouse7", "LtHouse8", "LtHouse9", "LtHouse10",
};

/* 0x004E6400 pushes (0, 0, 6, 0) and (2, 6, 1, 1); the remaining words of each
   record are left to the view-geometry update 0x004E5490. */
PharaohMonumentImagePart pharaoh_lighthouse_parts[PHARAOH_LIGHTHOUSE_PART_COUNT] = {
    {0, 0, 6, 0, 0, {0, 0, 0, 0}, {0, 0, 0, 0}},
    {2, 6, 1, 1, 0, {0, 0, 0, 0}, {0, 0, 0, 0}},
};

const char *const pharaoh_sphinx_stage_library_names[PHARAOH_SPHINX_STAGE_LIBRARY_ROWS][3] = {
    {"SPHINX1A", "SPHINX1B", "SPHINX1C"},
    {"SPHINX1A", "SPHINX1B", "SPHINX1C"},
    {"SPHINX2A", "SPHINX1B", "SPHINX1C"},
    {"SPHINX2A", "SPHINX2B", "SPHINX1C"},
    {"SPHINX2A", "SPHINX2B", "SPHINX2C"},
    {"SPHINX3A", "SPHINX2B", "SPHINX2C"},
    {"SPHINX3A", "SPHINX3B", "SPHINX2C"},
    {"SPHINX3A", "SPHINX3B", "SPHINX3C"},
    {"SPHINX4A", "SPHINX3B", "SPHINX3C"},
    {"SPHINX4A", "SPHINX4B", "SPHINX3C"},
    {"SPHINX4A", "SPHINX4B", "SPHINX4C"},
    {"SPHINX5A", "SPHINX4B", "SPHINX4C"},
    {"SPHINX5A", "SPHINX5B", "SPHINX4C"},
    {"SPHINX5A", "SPHINX5B", "SPHINX5C"},
    {"SPHINX6A", "SPHINX5B", "SPHINX5C"},
    {"SPHINX6A", "SPHINX6B", "SPHINX5C"},
    {"SPHINX6A", "SPHINX6B", "SPHINX6C"},
};

const char pharaoh_sphinx_fixed_library_name[] = "SPHINX1D";
