/* Cheat prompt submission. */
#include "ui/CheatSubmit.h"

void CheatSubmit(const CheatSubmitContext *c)
{
    *c->currentWindow = *c->returnWindow;
    (void)CheatExecute(CheatFind(c->text, c->inputEnabled, c->cheatsDisabled,
        c->records, c->recordCount), c->executionCount, c->records, c->recordCount);
}
