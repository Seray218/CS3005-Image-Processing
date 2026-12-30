#include "geometry.h"
#include <stdint.h>
#include <stdlib.h>

static size_t idx(size_t x, size_t y, size_t width)
{
    return y * width + x;
}

Image *geom_enlarge(const Image *src, size_t factor)
{
    if (!factor || !image_is_valid(src) || src->width > SIZE_MAX / factor ||
        src->height > SIZE_MAX / factor)
        return NULL;
    Image *dst = image_create(src->width * factor, src->height * factor, src->max_gray);
    if (!dst)
        return NULL;
    for (size_t y = 0; y < dst->height; ++y)
        for (size_t x = 0; x < dst->width; ++x)
            dst->pixels[y * dst->width + x] =
                src->pixels[(y / factor) * src->width + x / factor];
    return dst;
}

Image *geom_reduce(const Image *src, size_t d)
{
    if (!d || !image_is_valid(src) || src->width % d || src->height % d)
        return NULL;
    /* d*d fits because d divides two positive dimensions whose product fits. */
    size_t area = d * d;
    if (area > UINT64_MAX / (unsigned)src->max_gray)
        return NULL;
    Image *dst = image_create(src->width / d, src->height / d, src->max_gray);
    if (!dst)
        return NULL;
    for (size_t y = 0; y < dst->height; ++y) {
        for (size_t x = 0; x < dst->width; ++x) {
            uint64_t sum = 0;
            for (size_t j = 0; j < d; ++j)
                for (size_t k = 0; k < d; ++k)
                    sum += src->pixels[(y*d + j)*src->width + x*d + k];
            dst->pixels[y*dst->width + x] =
                (uint8_t)(sum / area + (sum % area >= area - area / 2));
        }
    }
    return dst;
}

Image *geom_rotate_cw(const Image *src, int angle)
{
    if (!image_is_valid(src) || (angle != 90 && angle != 180 && angle != 270))
        return NULL;
    size_t dst_w = (angle == 90 || angle == 270) ? src->height : src->width;
    size_t dst_h = (angle == 90 || angle == 270) ? src->width : src->height;

    Image *dst = image_create(dst_w, dst_h, src->max_gray);
    if (!dst)
        return NULL;

    for (size_t y = 0; y < src->height; ++y) {
        for (size_t x = 0; x < src->width; ++x) {
            size_t dx = 0, dy = 0;
            if (angle == 90) {
                dx = src->height - 1 - y;
                dy = x;
            } else if (angle == 180) {
                dx = src->width - 1 - x;
                dy = src->height - 1 - y;
            } else if (angle == 270) {
                dx = y;
                dy = src->width - 1 - x;
            }
            dst->pixels[idx(dx, dy, dst_w)] = src->pixels[idx(x, y, src->width)];
        }
    }

    return dst;
}

Image *geom_flip_horizontal(const Image *src)
{
    if (!image_is_valid(src))
        return NULL;

    Image *dst = image_create(src->width, src->height, src->max_gray);
    if (!dst)
        return NULL;

    for (size_t y = 0; y < src->height; ++y) {
        for (size_t x = 0; x < src->width; ++x) {
            size_t sx = src->width - 1 - x;
            dst->pixels[idx(x, y, src->width)] = src->pixels[idx(sx, y, src->width)];
        }
    }

    return dst;
}

Image *geom_flip_vertical(const Image *src)
{
    if (!image_is_valid(src))
        return NULL;

    Image *dst = image_create(src->width, src->height, src->max_gray);
    if (!dst)
        return NULL;

    for (size_t y = 0; y < src->height; ++y) {
        size_t sy = src->height - 1 - y;
        for (size_t x = 0; x < src->width; ++x) {
            dst->pixels[idx(x, y, src->width)] = src->pixels[idx(x, sy, src->width)];
        }
    }

    return dst;
}

Image *geom_crop(const Image *src, size_t x, size_t y,
                 size_t crop_w, size_t crop_h)
{
    if (!image_is_valid(src) || crop_w == 0 || crop_h == 0)
        return NULL;
    if (x > src->width || y > src->height)
        return NULL;
    if (crop_w > src->width - x || crop_h > src->height - y)
        return NULL;

    Image *dst = image_create(crop_w, crop_h, src->max_gray);
    if (!dst)
        return NULL;

    for (size_t dy = 0; dy < crop_h; ++dy) {
        for (size_t dx = 0; dx < crop_w; ++dx) {
            dst->pixels[idx(dx, dy, crop_w)] =
                src->pixels[idx(x + dx, y + dy, src->width)];
        }
    }

    return dst;
}
