/* Compile all core translation units with -include tests/track.h. */
#include "session.h"
#include "edges.h"
#include "geometry.h"
#include "intensity.h"
#include "noise.h"
#include "lbp.h"
#include <assert.h>
#undef malloc
#undef calloc
#undef free

static size_t calls, fail_at, live;
static void *blocks[128];

void *tracked_alloc(size_t n, size_t size)
{
    if (++calls == fail_at)
        return NULL;
    void *p = calloc(n, size);
    if (p) {
        assert(live < 128);
        blocks[live++] = p;
    }
    return p;
}

void tracked_free(void *p)
{
    if (!p)
        return;
    size_t i = 0;
    while (i < live && blocks[i] != p)
        ++i;
    assert(i < live);
    blocks[i] = blocks[--live];
    free(p);
}

static void exercise(void)
{
    Session s = {0};
    if (session_load(&s, "data/small.pgm") == PGM_OK) {
        Image *before = s.current;
        if (!session_apply_edit(&s, geom_enlarge(s.current,2), "enlarge 2"))
            assert(s.current == before);
        session_apply_edit(&s, inten_equalize_histogram(s.current), "equalize");
        session_apply_edit(&s, edge_canny(s.current,3,1,1,2), "canny 3 1 1 2");
        session_apply_edit(&s, noise_salt_pepper(s.current,.2,2), "noise 0.2 2");
        session_apply_edit(&s, lbp_image(s.current), "lbp");
        session_save(&s, "test_memory.pgm");
        session_undo(&s);
        session_reset(&s);
        session_load(&s, "data/small.pgm");
    }
    session_free(&s);
    assert(!live);
}

int main(void)
{
    exercise();
    size_t total = calls;
    assert(total > 20);
    for (fail_at = 1; fail_at <= total; ++fail_at) {
        calls = 0;
        exercise();
        assert(calls >= fail_at);
    }
    remove("test_memory.pgm");
    printf("%zu injected allocation failures, zero live blocks.\n", total);
}
