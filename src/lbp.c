#include "lbp.h"
#include <math.h>

/* Called only for interior centers, so every index is in bounds. */
static uint8_t code_at(const Image *src, size_t i)
{
    size_t w = src->width;
    const size_t neighbors[] = {
        i-w-1, i-w, i-w+1, i+1, i+w+1, i+w, i+w-1, i-1
    };
    uint8_t center = src->pixels[i];
    unsigned code = 0;
    for (size_t k = 0; k < 8; ++k)
        code = (code << 1) | (src->pixels[neighbors[k]] >= center);
    return (uint8_t)code;
}

Image *lbp_image(const Image *src)
{
    if (!image_is_valid(src))
        return NULL;
    Image *out = image_create(src->width, src->height, 255);
    if (!out || src->width < 3 || src->height < 3)
        return out;

    for (size_t y = 1; y < src->height - 1; ++y) {
        for (size_t x = 1; x < src->width - 1; ++x) {
            size_t i = y * src->width + x;
            out->pixels[i] = code_at(src, i);
        }
    }
    return out;
}

bool lbp_histogram(const Image *src, double bins[LBP_BINS])
{
    if (!bins || !image_is_valid(src) || src->width < 3 || src->height < 3)
        return false;

    size_t counts[LBP_BINS] = {0};
    for (size_t y = 1; y < src->height - 1; ++y)
        for (size_t x = 1; x < src->width - 1; ++x)
            ++counts[code_at(src, y * src->width + x)];

    size_t total = (src->width - 2) * (src->height - 2);
    for (size_t k = 0; k < LBP_BINS; ++k)
        bins[k] = (double)counts[k] / (double)total;
    return true;
}

bool lbp_compare(const Image *a, const Image *b, double *distance)
{
    double left[LBP_BINS], right[LBP_BINS];
    if (!distance || !lbp_histogram(a, left) || !lbp_histogram(b, right))
        return false;

    double sum = 0;
    for (size_t k = 0; k < LBP_BINS; ++k)
        sum += fabs(left[k] - right[k]);
    *distance = sum;
    return true;
}
