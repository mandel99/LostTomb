/* Load / save dialog confirmation. */
#include "pharaoh/ui/file_dialog_confirm.h"
#include "pharaoh/ui/window_ids.h"

#include <stdio.h>
#include <string.h>

#include "pharaoh/core/memory_strings.h"

void pharaoh_file_dialog_confirm(const PharaohFileDialogConfirmContext *c,
    const PharaohFileDialogConfirmOperations *o)
{
    char path[100];

    *c->focus_a = 0;
    *c->focus_b = 0;
    *c->focus_c = 0;
    *c->focus_d = 0;
    if (*c->button == 0) {
        *c->last_window = *c->previous_window;
        *c->redraw = 1;
        return;
    }
    if (*c->button != 1) {
        return;
    }
    o->remove_extension(o->user_data, c->file_name);
    pharaoh_memory_copy_forward((const unsigned char *)"sav", (unsigned char *)c->extension, 3);
    o->append_extension(o->user_data, c->file_name);
    snprintf(path, sizeof path, "%s\\%s", o->player_directory(o->user_data), c->file_name);
    if (*c->mode >= 1) {
        if (o->file_exists(o->user_data, path) == 0) {
            o->remove_extension(o->user_data, c->file_name);
            *c->error = 100;
            return;
        }
    }
    if (*c->mode == 1) {
        o->close_sound(o->user_data, 0);
        o->load_game(o->user_data, path);
    } else if (*c->mode == 2) {
        o->delete_save(o->user_data, path);
    } else {
        void *const existing = o->open_file(o->user_data, path, c->read_mode);
        if (existing != NULL) {
            (void)o->close_file(o->user_data, existing);
            o->select_text(o->user_data, 5, 0x6e);
            o->select_text_secondary(o->user_data, 5, 0x6f);
            if (o->message_box(o->user_data, *c->current_text, *c->secondary_text, 4) == 7) {
                o->remove_extension(o->user_data, c->file_name);
                return;
            }
        }
        o->save_game(o->user_data, path);
        if (*c->campaign_replay == 1) {
            memcpy(c->replay_path, path, strlen(path) + 1);
            o->save_profile(o->user_data, o->record_path(o->user_data));
        }
    }
    o->remove_extension(o->user_data, c->file_name);
    memcpy(c->last_file, c->file_name, strlen(c->file_name) + 1);
    if (*c->mode < 2) {
        *c->last_window = WindowCity;
    }
    *c->redraw = 1;
}
