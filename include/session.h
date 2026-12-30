#ifndef GRAY_SESSION_H
#define GRAY_SESSION_H
#include "pgm.h"
#include <stdio.h>

typedef struct Event Event;
typedef struct {
    Image *original, *current, *saved, *undo;
    Event *first, *last;
} Session;

void session_init(Session *s);
void session_free(Session *s);
bool session_dirty(const Session *s);
PgmStatus session_load(Session *s, const char *path);
PgmStatus session_save(Session *s, const char *path);
/* Consumes a newly allocated result even if logging fails. */
bool session_apply_edit(Session *s, Image *result, const char *description);
bool session_undo(Session *s);
bool session_reset(Session *s);
bool session_export_history(const Session *s, const char *path);
void session_run_menu(Session *s);
#endif
