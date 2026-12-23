#ifndef GRAY_IMAGE_H
#define GRAY_IMAGE_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    size_t width, height;
    int max_gray;
    uint8_t *pixels;
} Image;

bool image_is_valid(const Image *image);

/* Both constructors return owned images or NULL on failure. */
Image *image_create(size_t width, size_t height, int max_gray);
Image *image_clone(const Image *source);
/* Releases the buffer and image, then clears the owner's pointer. */
void image_free(Image **owner);
#endif
