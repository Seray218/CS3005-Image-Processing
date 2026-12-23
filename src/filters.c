#include "filters.h"
#include <math.h>

enum Method { MEAN, MEDIAN, GAUSSIAN };

static size_t replicate(size_t pos, int offset, size_t length)
{
    if (offset < 0) {
        size_t step = (size_t)-offset;
        return step > pos ? 0 : pos - step;
    }
    size_t step = (size_t)offset;
    return step >= length - pos ? length - 1 : pos + step;
}

static void gaussian_weights(double *weights, int radius, double sigma)
{
    double total = 0;
    int n = 0;
    for (int y = -radius; y <= radius; ++y) {
        for (int x = -radius; x <= radius; ++x) {
            int d2 = x*x + y*y;
            /* Below this sigma all off-center weights round to zero
               in binary64. Avoid overflow for subnormal sigma. */
            double w = 1.0;
            if (d2)
                w = sigma < 0.01 ? 0.0 : exp(-0.5 * d2 / sigma / sigma);
            weights[n++] = w;
            total += w;
        }
    }
    for (int i = 0; i < n; ++i)
        weights[i] /= total;
}

static uint8_t median(uint8_t *values, int n)
{
    for (int i = 1; i < n; ++i) {
        uint8_t value = values[i];
        int j = i;
        while (j && values[j - 1] > value) {
            values[j] = values[j - 1];
            --j;
        }
        values[j] = value;
    }
    return values[n / 2];
}

static Image *apply(const Image *src, int size, enum Method method, double sigma)
{
    if ((size != 3 && size != 5) || !image_is_valid(src))
        return NULL;
    Image *dst = image_create(src->width, src->height, src->max_gray);
    if (!dst)
        return NULL;

    int radius = size / 2;
    double weights[25];
    if (method == GAUSSIAN)
        gaussian_weights(weights, radius, sigma);

    for (size_t y = 0; y < src->height; ++y) {
        for (size_t x = 0; x < src->width; ++x) {
            uint8_t samples[25];
            double sum = 0;
            int n = 0;
            for (int dy = -radius; dy <= radius; ++dy) {
                size_t row = replicate(y, dy, src->height) * src->width;
                for (int dx = -radius; dx <= radius; ++dx) {
                    size_t col = replicate(x, dx, src->width);
                    uint8_t p = src->pixels[row + col];
                    if (method == MEDIAN)
                        samples[n] = p;
                    else
                        sum += method == MEAN ? p : weights[n] * p;
                    ++n;
                }
            }
            double value = sum;
            if (method == MEAN)
                value /= n;
            if (method == MEDIAN)
                value = median(samples, n);
            dst->pixels[y * src->width + x] =
                (uint8_t)round(fmin(src->max_gray, fmax(0.0, value)));
        }
    }
    return dst;
}

Image *filter_mean(const Image *source, int size)
{
    return apply(source, size, MEAN, 0);
}

Image *filter_median(const Image *source, int size)
{
    return apply(source, size, MEDIAN, 0);
}

Image *filter_gaussian(const Image *source, int size, double sigma)
{
    if (!isfinite(sigma) || sigma <= 0)
        return NULL;
    return apply(source, size, GAUSSIAN, sigma);
}
