#include "image.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    assert(!image_create(0, 1, 255));
    assert(!image_create(1, 0, 255));
    assert(!image_create(1, 1, 0));
    assert(!image_create(SIZE_MAX, 2, 255));
    assert(!image_create(1, 1, -1));
    assert(!image_create(1, 1, 256));
    assert(!image_create(1, 1, 257));
    Image *binary = image_create(1, 1, 1);
    assert(image_is_valid(binary));
    binary->pixels[0] = 2;
    assert(!image_is_valid(binary) && !image_clone(binary));
    image_free(&binary);
    assert(!image_clone(NULL));

    Image *a = image_create(3, 2, 255);
    assert(a && a->pixels);
    assert(a->width == 3 && a->height == 2 && a->max_gray == 255);
    for (size_t i = 0; i < 6; ++i) {
        assert(a->pixels[i] == 0);
        a->pixels[i] = (uint8_t)(51 * i);
    }
    Image *b = image_clone(a);
    assert(b && b != a && b->pixels && b->pixels != a->pixels);
    assert(b->width == 3 && b->height == 2 && b->max_gray == 255);
    for (size_t i = 0; i < 6; ++i)
        assert(b->pixels[i] == a->pixels[i]);
    b->pixels[0] = 42;
    assert(a->pixels[0] == 0);
    image_free(&a);
    assert(!a && b->pixels[5] == 255);
    image_free(&a);
    image_free(NULL);
    image_free(&b);
    assert(!b);
    puts("All image tests passed.");
    return 0;
}
