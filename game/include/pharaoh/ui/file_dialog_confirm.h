#ifndef PHARAOH_UI_FILE_DIALOG_CONFIRM_H
#define PHARAOH_UI_FILE_DIALOG_CONFIRM_H

#include <stdint.h>

typedef struct PharaohFileDialogConfirmOperations {
    void *user_data;
    void (*remove_extension)(void *, char *name);                         /* 0x004CE3A0 */
    void (*append_extension)(void *, char *name);                         /* 0x004CE3C0 */
    const char *(*player_directory)(void *);                              /* 0x005169C0 */
    int32_t (*file_exists)(void *, const char *path);                     /* 0x004CE3F0 */
    void (*close_sound)(void *, int32_t channel);                         /* 0x0055F561 on 0x00E92BF8 */
    void (*load_game)(void *, const char *path);                          /* 0x004D5100 */
    void (*delete_save)(void *, const char *path);                        /* 0x004D4D80 */
    void *(*open_file)(void *, const char *path, const char *mode);      /* 0x00561A0A */
    int32_t (*close_file)(void *, void *file);                            /* 0x00561994 */
    void (*select_text)(void *, int32_t group, int32_t entry);            /* 0x004CC110 */
    void (*select_text_secondary)(void *, int32_t group, int32_t entry);  /* 0x004CC160 */
    int32_t (*message_box)(void *, const char *title, const char *body, uint32_t type); /* 0x00538CD0 */
    void (*save_game)(void *, const char *path);                          /* 0x004D4E20 */
    const char *(*record_path)(void *);                                   /* 0x00516A20 */
    void (*save_profile)(void *, const char *path);                       /* 0x0041B8A0 on 0x006FDD08 */
} PharaohFileDialogConfirmOperations;

typedef struct PharaohFileDialogConfirmContext {
    const int32_t *button;               /* 0x00D3B198 */
    int32_t *focus_a, *focus_b, *focus_c, *focus_d; /* 0x007056C4/0x007056C8/0x007056B8/0x007056C0 */
    uint8_t *last_window;                /* 0x00E38DDA */
    const uint8_t *previous_window;      /* 0x00D3B1BC */
    uint8_t *redraw;                     /* 0x00E38DCA */
    char *file_name;                     /* 0x00E37100 */
    char *extension;                     /* 0x00E38AEC, 3 bytes copied */
    const uint8_t *mode;                 /* 0x00D3B1C0: 0 save, 1 load, 2 delete */
    uint8_t *error;                      /* 0x00D3B1B3 */
    const char **current_text, **secondary_text; /* 0x00E20768/0x00E20764 */
    const uint8_t *campaign_replay;      /* 0x007027B4 */
    char *replay_path;                   /* 0x00700998 */
    char *last_file;                     /* 0x00E370BC */
    const char *read_mode;               /* 0x005761CC: "r" */
} PharaohFileDialogConfirmContext;

/* Complete typed C translation of Pharaoh.exe 0x00402720: the load/save
   dialog's OK (button 1) builds "<player dir>\\<name>.sav" and loads,
   deletes or saves it (asking before overwriting, 5:0x6E/0x6F; No keeps
   the dialog); a missing file to load or delete sets error 100. Cancel
   (button 0) returns to the previous window. */
void pharaoh_file_dialog_confirm(const PharaohFileDialogConfirmContext *c,
    const PharaohFileDialogConfirmOperations *o);

#endif
