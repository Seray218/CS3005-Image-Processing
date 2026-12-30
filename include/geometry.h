#ifndef GRAY_GEOMETRY_H
#define GRAY_GEOMETRY_H
#include "image.h"

/* Borrow src. Return owned image or NULL. Both axes use the same factor.
   Reduction requires exact divisibility and rounds half up. */
Image *geom_enlarge(const Image *src, size_t factor);
Image *geom_reduce(const Image *src, size_t divisor);
Image *geom_rotate_cw(const Image *src, int angle_deg);
Image *geom_flip_horizontal(const Image *src);
Image *geom_flip_vertical(const Image *src);
Image *geom_crop(const Image *src, size_t x, size_t y, size_t w, size_t h);
#endif
