#include "session.h"
#include "geometry.h"
#include "intensity.h"
#include <assert.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

static void verify_image(Image *a, const uint8_t *expected, size_t w, size_t h)
{
    assert(image_is_valid(a) && a->width == w && a->height == h);
    assert(!memcmp(a->pixels, expected, w*h));
    image_free(&a);
}

static void transformations(void)
{
    uint8_t p[] = {0,1,2,3,4,5,6,7};
    Image a = {4,2,10,p};
    Image *r = image_clone(&a);
    for (int i = 0; i < 4; ++i) {
        Image *next = geom_rotate_cw(r, 90);
        image_free(&r);
        r = next;
        assert(r && r->width == (i%2 ? 4u : 2u));
    }
    verify_image(r, p, 4, 2);
    verify_image(geom_rotate_cw(&a, 180), (uint8_t[]){7,6,5,4,3,2,1,0}, 4,2);
    verify_image(geom_rotate_cw(&a, 270), (uint8_t[]){3,7,2,6,1,5,0,4}, 2,4);
    verify_image(geom_reduce(&a, 2), (uint8_t[]){3,5}, 2,1);
    Image *large = geom_enlarge(&a, 2);
    assert(large && large->width == 8 && large->height == 4);
    for (size_t i = 0; i < 32; ++i)
        assert(large->pixels[i] == p[i/16*4 + i%8/2]);
    verify_image(geom_reduce(large, 2), p, 4,2);
    image_free(&large);
    Image *neg = inten_negative(&a);
    verify_image(inten_negative(neg), p, 4,2);
    image_free(&neg);
    assert(!inten_threshold(&a, -1) && !inten_threshold(&a, 11));
    verify_image(inten_brightness(&a, INT_MAX), (uint8_t[]){10,10,10,10,10,10,10,10},4,2);
    verify_image(inten_brightness(&a, INT_MIN), (uint8_t[8]){0},4,2);
    uint8_t flat[] = {4,4,4};
    Image b = {3,1,10,flat};
    verify_image(inten_contrast_stretch(&b), flat,3,1);
    verify_image(inten_equalize_histogram(&b), flat,3,1);
    size_t bins;
    size_t *hist = inten_compute_histogram(&b, &bins);
    assert(hist && bins == 256 && hist[102] == 3);
    free(hist);
    flat[1] = 6;
    flat[2] = 8;
    verify_image(inten_equalize_histogram(&b), (uint8_t[]){0,5,10},3,1);
    assert(!memcmp(p, (uint8_t[]){0,1,2,3,4,5,6,7}, 8));
}

int main(void)
{
    transformations();
    Session s;
    session_init(&s);
    assert(!session_undo(&s) && !session_reset(&s));
    assert(session_load(&s, "data/small.pgm") == PGM_OK);
    assert(!session_dirty(&s) && s.original != s.current);
    assert(session_apply_edit(&s, inten_negative(s.current), "negative"));
    assert(session_dirty(&s));
    assert(session_save(&s, "test_saved.pgm") == PGM_OK && !session_dirty(&s));
    Image *before = s.current;
    assert(session_load(&s, "missing/path.pgm") != PGM_OK && s.current == before);
    assert(!session_apply_edit(&s, geom_reduce(s.current, 3), "reduce 3"));
    assert(s.current == before && session_undo(&s) && session_dirty(&s));
    assert(session_save(&s, "missing/path.pgm") != PGM_OK && session_dirty(&s));
    assert(session_apply_edit(&s, inten_negative(s.current), "negative"));
    assert(!session_dirty(&s));
    assert(session_reset(&s) && session_dirty(&s));
    assert(session_undo(&s) && !session_dirty(&s));
    assert(session_export_history(&s, "test_history.txt"));
    FILE *f = fopen("test_history.txt", "r");
    assert(f);
    char buf[512] = {0};
    assert(fread(buf,1,sizeof buf - 1,f) > 0);
    assert(!strcmp(buf, "load data/small.pgm\nnegative\nsave test_saved.pgm\n"
                        "undo\nnegative\nreset\nundo\n"));
    fclose(f);
    remove("test_saved.pgm");
    remove("test_history.txt");
    session_free(&s);
    puts("All session and regression tests passed.");
}
