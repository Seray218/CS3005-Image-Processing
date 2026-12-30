#include "pgm.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

#define TMP "test_tmp.pgm"

static PgmStatus load_text(const char *text, Image **out)
{
    FILE *f = fopen(TMP, "w");
    assert(f);
    fputs(text, f);
    fclose(f);
    return pgm_load(TMP, out);
}

static void rejects(const char *text, PgmStatus expected)
{
    Image *image = NULL;
    assert(load_text(text, &image) == expected);
    assert(!image);
}

int main(void)
{
    Image *a = NULL, *b = NULL;

    assert(pgm_load("no_such_file.pgm", &a) == PGM_ERR_OPEN && !a);   /* 01 */
    rejects("P5\n1 1\n255\n0\n", PGM_ERR_FORMAT);                    /* 02 */
    rejects("P22 1 255 0", PGM_ERR_FORMAT);
    rejects("", PGM_ERR_FORMAT);

    assert(load_text("P2 # c\n# c\n  3\t2\n#c\n10\n0 1\n\n2 #c\n3 4 10",
                     &a) == PGM_OK);                                 /* 03 */
    const uint8_t expected[] = {0, 1, 2, 3, 4, 10};
    assert(a->width == 3 && a->height == 2 && a->max_gray == 10);
    assert(!memcmp(a->pixels, expected, sizeof expected));

    rejects("P2\n0 2\n255\n", PGM_ERR_SIZE);                         /* 04 */
    rejects("P2\n-1 2\n255\n", PGM_ERR_SIZE);
    rejects("P2\n99999999999999999999999 1\n255\n", PGM_ERR_SIZE);
    rejects("P2\n1 1\n0\n0\n", PGM_ERR_MAX_GRAY);
    rejects("P2\n1 1\n256\n0\n", PGM_ERR_MAX_GRAY);
    rejects("P2\n1 1\n10\n11\n", PGM_ERR_RANGE);                     /* 05 */
    rejects("P2\n2 1\n255\n5\n", PGM_ERR_PIXEL);                     /* 06 */
    rejects("P2\n1 1\n255\nabc\n", PGM_ERR_PIXEL);
    rejects("P2\n1 1\n255\n1.5\n", PGM_ERR_PIXEL);
    rejects("P2\n1 1\n255\n1 2\n", PGM_ERR_EXTRA);

    assert(pgm_save(TMP, a) == PGM_OK);                              /* 10 */
    assert(pgm_load(TMP, &b) == PGM_OK);
    assert(b->width == a->width && b->height == a->height &&
           b->max_gray == a->max_gray);
    assert(!memcmp(a->pixels, b->pixels, a->width * a->height));
    assert(pgm_save(TMP, NULL) == PGM_ERR_ARGUMENT);

    image_free(&a);
    image_free(&b);
    remove(TMP);
    puts("All PGM tests passed.");
    return 0;
}
