#include "ui/EmpireWindowFrame.h"
/* 0x0052D4D0 */
void EmpireWindowDrawFrame(const EmpireWindowState *s,
    const EmpireWindowOperations *o)
{
    EmpireWindowDrawBorder(s, o);
    EmpireWindowDrawInfoPanel(s, o);
}
