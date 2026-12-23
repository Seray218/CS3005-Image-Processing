#include "noise.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static void check_density(Image *src, double density, size_t expected)
{
    Image *a = noise_salt_pepper(src, density, 0);
    Image *other = noise_salt_pepper(src, density, 39);
    Image *b = noise_salt_pepper(src, density, 0);
    assert(image_is_valid(a) && image_is_valid(b) && image_is_valid(other));
    assert(a != src && a != b && a->pixels != src->pixels && a->pixels != b->pixels);
    assert(a->width == src->width && a->height == src->height && a->max_gray == 99);
    size_t n = src->width * src->height;
    assert(!memcmp(a->pixels, b->pixels, n));
    size_t salt = 0, pepper = 0;
    for (size_t i = 0; i < n; ++i) {
        assert(src->pixels[i] == 42);
        if (a->pixels[i] == 99)
            ++salt;
        else if (a->pixels[i] == 0)
            ++pepper;
        else
            assert(a->pixels[i] == 42);
    }
    assert(salt + pepper == expected);
    if (expected == 100) {
        assert(salt && pepper);
        assert(memcmp(a->pixels, other->pixels, n));
    }
    image_free(&a);
    image_free(&b);
    image_free(&other);
}

int main(void)
{
    Image *src = image_create(10, 10, 99);
    assert(src);
    memset(src->pixels, 42, 100);
    check_density(src, 0, 0);
    check_density(src, 0.05, 5);
    check_density(src, 0.10, 10);
    check_density(src, 0.20, 20);
    check_density(src, 1, 100);
    check_density(src, 0.125, 13);
    check_density(src, 0.124, 12);
    assert(!noise_salt_pepper(NULL, 0.2, 1));
    const double invalid[] = {-0.1, 1.01, NAN, INFINITY, -INFINITY};
    for (size_t i = 0; i < sizeof invalid / sizeof invalid[0]; ++i)
        assert(!noise_salt_pepper(src, invalid[i], 1));
    Image *full = noise_salt_pepper(src, 1, 123);
    assert(full);
    Image *again = noise_salt_pepper(full, 1, 123);
    assert(again && !memcmp(again->pixels, full->pixels, 100));
    src->pixels[0] = 100;
    assert(!noise_salt_pepper(src, 0, 5));
    image_free(&src);
    image_free(&full);
    image_free(&again);
    puts("All noise tests passed.");
    return 0;
}
