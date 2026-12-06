#include "pharaoh/ui/empire_window_frame.h"
/* 0x0052D4D0 */
void pharaoh_empire_window_draw_frame(const PharaohEmpireWindowState *s,
    const PharaohEmpireWindowOperations *o)
{
    pharaoh_empire_window_draw_border(s, o);
    pharaoh_empire_window_draw_info_panel(s, o);
}
