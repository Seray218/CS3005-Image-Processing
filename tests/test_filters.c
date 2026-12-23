#include "filters.h"
#include <assert.h>
#include <float.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static void check(const Image *src, Image *out, const uint8_t *expected,
                  const uint8_t *original)
{
    assert(image_is_valid(out) && out != src && out->pixels != src->pixels);
    assert(out->width == src->width && out->height == src->height);
    assert(out->max_gray == src->max_gray);
    size_t n = src->width * src->height;
    assert(memcmp(out->pixels, expected, n) == 0);
    assert(memcmp(src->pixels, original, n) == 0);
    image_free(&out);
}

static void examples(void)
{
    const uint8_t input[] = {100, 0, 0, 0};
    const uint8_t zeros[4] = {0};
    Image *a = image_create(2, 2, 100);
    assert(a);
    memcpy(a->pixels, input, sizeof input);
    /* Replication gives corner multiplicities 4,2,2,1 or 9,6,6,4. */
    check(a, filter_mean(a, 3), (uint8_t[]){44,22,22,11}, input);
    check(a, filter_mean(a, 5), (uint8_t[]){36,24,24,16}, input);
    check(a, filter_median(a, 3), zeros, input);
    check(a, filter_median(a, 5), zeros, input);
    /* Axis weights [1,2,1]/4 and [1,8,16,8,1]/34. */
    double sigma = 1 / sqrt(2 * log(2.0));
    check(a, filter_gaussian(a, 3, sigma), (uint8_t[]){56,19,19,6}, input);
    check(a, filter_gaussian(a, 5, sigma), (uint8_t[]){54,19,19,7}, input);
    check(a, filter_gaussian(a, 5, DBL_MIN), input, input);
    check(a, filter_gaussian(a, 5, DBL_MAX), (uint8_t[]){36,24,24,16}, input);
    image_free(&a);

    const uint8_t line[] = {9,1,5};
    a = image_create(3, 1, 9);
    assert(a);
    memcpy(a->pixels, line, sizeof line);
    for (int k = 3; k <= 5; k += 2)
        check(a, filter_median(a, k), (uint8_t[]){9,5,5}, line);
    image_free(&a);
}

static void constant(size_t width, size_t height)
{
    uint8_t input[30];
    memset(input, 137, sizeof input);
    Image *a = image_create(width, height, 200);
    assert(a);
    memcpy(a->pixels, input, width * height);
    for (int k = 3; k <= 5; k += 2) {
        check(a, filter_mean(a, k), input, input);
        check(a, filter_median(a, k), input, input);
        check(a, filter_gaussian(a, k, 1.3), input, input);
    }
    image_free(&a);
}

static void reject(const Image *a, int k)
{
    assert(!filter_mean(a, k));
    assert(!filter_median(a, k));
    assert(!filter_gaussian(a, k, 1));
}

int main(void)
{
    examples();
    constant(1, 1);
    constant(6, 5);
    reject(NULL, 3);
    uint8_t p = 1;
    Image a = {1, 1, 1, &p};
    reject(&a, 1);
    reject(&a, 4);
    reject(&a, 7);
    assert(!filter_gaussian(&a, 3, 0));
    assert(!filter_gaussian(&a, 3, -1));
    assert(!filter_gaussian(&a, 3, NAN));
    assert(!filter_gaussian(&a, 3, INFINITY));
    p = 2;
    reject(&a, 3);
    a.max_gray = 256;
    reject(&a, 5);
    a.max_gray = 255;
    a.pixels = NULL;
    reject(&a, 3);
    puts("All filter tests passed.");
    return 0;
}
