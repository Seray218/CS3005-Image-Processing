#include "session.h"
#include <stdlib.h>
#include <string.h>

struct Event {
    Event *next;
    char text[];
};

static Event *event(const char *prefix, const char *arg)
{
    size_t a = strlen(prefix), b = strlen(arg);
    if (b > SIZE_MAX - sizeof(Event) - a - 1)
        return NULL;
    Event *e = malloc(sizeof *e + a + b + 1);
    if (e) {
        e->next = NULL;
        memcpy(e->text, prefix, a);
        memcpy(e->text + a, arg, b + 1);
    }
    return e;
}

static void append(Session *s, Event *e)
{
    if (s->last)
        s->last->next = e;
    else
        s->first = e;
    s->last = e;
}

void session_init(Session *s)
{
    *s = (Session){0};
}

void session_free(Session *s)
{
    image_free(&s->current);
    image_free(&s->original);
    image_free(&s->saved);
    image_free(&s->undo);
    while (s->first) {
        Event *old = s->first;
        s->first = old->next;
        free(old);
    }
    session_init(s);
}

bool session_dirty(const Session *s)
{
    const Image *a = s->current, *b = s->saved ? s->saved : s->original;
    return a && (a->width != b->width || a->height != b->height ||
        a->max_gray != b->max_gray || memcmp(a->pixels, b->pixels, a->width*a->height));
}

PgmStatus session_load(Session *s, const char *path)
{
    Image *a = NULL;
    PgmStatus status = pgm_load(path, &a);
    if (status != PGM_OK)
        return status;
    Image *copy = image_clone(a);
    Event *e = event("load ", path);
    if (!copy || !e) {
        free(e);
        image_free(&copy);
        image_free(&a);
        return PGM_ERR_MEMORY;
    }
    image_free(&s->original);
    image_free(&s->current);
    image_free(&s->undo);
    image_free(&s->saved);
    s->original = a;
    s->current = copy;
    append(s, e);
    return PGM_OK;
}

PgmStatus session_save(Session *s, const char *path)
{
    if (!path || !s->current)
        return PGM_ERR_ARGUMENT;
    Image *copy = image_clone(s->current);
    Event *e = event("save ", path);
    PgmStatus status = copy && e ? pgm_save(path, s->current) : PGM_ERR_MEMORY;
    if (status != PGM_OK) {
        free(e);
        image_free(&copy);
        return status;
    }
    image_free(&s->saved);
    s->saved = copy;
    append(s, e);
    return PGM_OK;
}

bool session_apply_edit(Session *s, Image *result, const char *description)
{
    Event *e = result && s->current && description ? event("", description) : NULL;
    if (!e) {
        image_free(&result);
        return false;
    }
    image_free(&s->undo);
    s->undo = s->current;
    s->current = result;
    append(s, e);
    return true;
}

bool session_undo(Session *s)
{
    if (!s->undo)
        return false;
    Event *e = event("undo", "");
    if (!e)
        return false;
    image_free(&s->current);
    s->current = s->undo;
    s->undo = NULL;
    append(s, e);
    return true;
}

bool session_reset(Session *s)
{
    return session_apply_edit(s, image_clone(s->original), "reset");
}

bool session_export_history(const Session *s, const char *path)
{
    FILE *f = path ? fopen(path, "w") : NULL;
    if (!f)
        return false;
    bool ok = true;
    for (Event *e = s->first; e && ok; e = e->next)
        ok = fprintf(f, "%s\n", e->text) >= 0;
    return fclose(f) == 0 && ok;
}
