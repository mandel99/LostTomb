#ifndef PHARAOH_EDITOR_EMPIRE_EDITOR_TOOL_IDS_H
#define PHARAOH_EDITOR_EMPIRE_EDITOR_TOOL_IDS_H
/* The empire editor's tools (0x00775928) as the tool buttons 0x005C3268 set
   them. This cell is not the map editor DWORD 0x00605A3C. */
typedef enum PharaohEmpireEditorTool {
    EmpireEditorToolObjects = 1, EmpireEditorToolObjectSelected = 2,
    EmpireEditorToolNone = 4, EmpireEditorToolNewRoute = 14, EmpireEditorToolRoutes = 15
} PharaohEmpireEditorTool;
#endif
