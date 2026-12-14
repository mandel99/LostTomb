#pragma once
/* The empire editor's tools (0x00775928) as the tool buttons 0x005C3268 set
   them. This cell is not the map editor DWORD 0x00605A3C. */
typedef enum EmpireEditorToolContext {
    EmpireEditorToolObjects = 1, EmpireEditorToolObjectSelected = 2,
    EmpireEditorToolNone = 4, EmpireEditorToolNewRoute = 14, EmpireEditorToolRoutes = 15
} EmpireEditorToolContext;
