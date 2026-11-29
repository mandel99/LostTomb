/* Cheat prompt submission. */
#include "pharaoh/ui/cheat_submit.h"

void pharaoh_cheat_submit(const PharaohCheatSubmitContext *c)
{
    *c->current_window = *c->return_window;
    (void)pharaoh_cheat_execute(pharaoh_cheat_find(c->text, c->input_enabled, c->cheats_disabled,
        c->records, c->record_count), c->execution_count, c->records, c->record_count);
}
