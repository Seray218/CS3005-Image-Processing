#include "image.h"
#include <stdlib.h>
#include <string.h>

static bool valid_shape(size_t width, size_t height, int max_gray)
{
    return width && height && width <= SIZE_MAX / height &&
           max_gray >= 1 && max_gray <= UINT8_MAX;
}

bool image_is_valid(const Image *image)
{
    if (!image || !image->pixels ||
        !valid_shape(image->width, image->height, image->max_gray))
        return false;
    for (size_t i = 0; i < image->width * image->height; ++i)
        if (image->pixels[i] > image->max_gray)
            return false;
    return true;
}

Image *image_create(size_t width, size_t height, int max_gray)
{
    if (!valid_shape(width, height, max_gray))
        return NULL;
    size_t count = width * height;


    Image *image = malloc(sizeof *image);
    if (!image)
        return NULL;
    uint8_t *pixels = calloc(count, sizeof *pixels);
    if (!pixels) {
        free(image);
        return NULL;
    }
    *image = (Image){width, height, max_gray, pixels};
    return image;
}

Image *image_clone(const Image *source)
{
    if (!image_is_valid(source))
        return NULL;
    Image *copy = image_create(source->width, source->height, source->max_gray);
    if (copy)
        memcpy(copy->pixels, source->pixels,
               copy->width * copy->height * sizeof *copy->pixels);
    return copy;
}

void image_free(Image **owner)
{
    if (owner && *owner) {
        free((*owner)->pixels);
        free(*owner);
        *owner = NULL;
    }
}
