#include "pharaoh/platform/windows_editor.h"

/* Native globals: one set for the process, as 0x00413ED0 initializes them. */
static PharaohWindowsEditorCells editor_cells = {.brush_size = 2};

PharaohWindowsEditorCells *pharaoh_windows_editor_cells(void)
{
    return &editor_cells;
}
