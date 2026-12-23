#include "edges.h"
#include "filters.h"
#include "canny_internal.h"
#include <stdlib.h>
#include <math.h>

/* Gy is the transpose of Gx, with positive y pointing down. */
static const int sobel_x[3][3] = {
    {-1, 0, 1},
    {-2, 0, 2},
    {-1, 0, 1}
};

static const int prewitt_x[3][3] = {
    {-1, 0, 1},
    {-1, 0, 1},
    {-1, 0, 1}
};

static Image *detect(const Image *src, int threshold, const int kernel[3][3])
{
    if (!image_is_valid(src) || threshold < 0 || threshold > src->max_gray)
        return NULL;
    Image *out = image_create(src->width, src->height, src->max_gray);
    if (!out)
        return NULL;

    /* A unit axis-aligned step produces this sum of positive weights. */
    const double gain = kernel[0][2] + kernel[1][2] + kernel[2][2];
    for (size_t y = 0; y < src->height; ++y) {
        size_t rows[] = {y ? y - 1 : y, y, y < src->height - 1 ? y + 1 : y};
        for (size_t x = 0; x < src->width; ++x) {
            size_t cols[] = {x ? x - 1 : x, x, x < src->width - 1 ? x + 1 : x};
            double gx = 0, gy = 0;
            for (int i = 0; i < 3; ++i) {
                for (int j = 0; j < 3; ++j) {
                    double p = src->pixels[rows[i] * src->width + cols[j]];
                    gx += kernel[i][j] * p;
                    gy += kernel[j][i] * p;
                }
            }
            double magnitude = sqrt(gx * gx + gy * gy);
            int strength = (int)round(fmin(src->max_gray, magnitude / gain));
            if (threshold != EDGE_GRAYSCALE)
                strength = strength >= threshold ? src->max_gray : 0;
            out->pixels[y * src->width + x] = (uint8_t)strength;
        }
    }
    return out;
}

Image *edge_sobel(const Image *source, int threshold)
{
    return detect(source, threshold, sobel_x);
}

Image *edge_prewitt(const Image *source, int threshold)
{
    return detect(source, threshold, prewitt_x);
}


void canny_gradients(const Image *smooth, Gradient *g)
{
    size_t w = smooth->width, h = smooth->height;
    for (size_t y = 0; y < h; ++y) {
        size_t rows[] = {y ? y - 1 : y, y, y < h - 1 ? y + 1 : y};
        for (size_t x = 0; x < w; ++x) {
            size_t cols[] = {x ? x - 1 : x, x, x < w - 1 ? x + 1 : x};
            double gx = 0, gy = 0;
            for (int r = 0; r < 3; ++r) {
                for (int c = 0; c < 3; ++c) {
                    double p = smooth->pixels[rows[r] * w + cols[c]];
                    gx += p * sobel_x[r][c];
                    gy += p * sobel_x[c][r];
                }
            }
            double magnitude = sqrt(gx * gx + gy * gy) / 4.0;
            g[y*w + x] = (Gradient){magnitude, magnitude ? atan2(gy, gx) : 0};
        }
    }
}

double canny_peak(const Gradient *g, size_t w, size_t h, size_t i)
{
    const double pi = 3.14159265358979323846;
    double angle = g[i].angle;
    if (angle < 0)
        angle += pi;
    int axis = (int)(angle * (4.0 / pi) + 0.5) % 4;
    static const int dx[] = {1, 1, 0, -1};
    static const int dy[] = {0, 1, 1, 1};
    size_t x = i % w, y = i / w;
    double m = g[i].magnitude;
    for (int sign = -1; sign <= 1; sign += 2) {
        int u = sign * dx[axis], v = sign * dy[axis];
        /* An absent neighbor cannot defeat a boundary maximum. */
        if ((u < 0 && !x) || (u > 0 && x == w - 1) ||
            (v < 0 && !y) || (v > 0 && y == h - 1))
            continue;
        size_t nx = u < 0 ? x - 1 : x + (size_t)u;
        size_t ny = v < 0 ? y - 1 : y + (size_t)v;
        double other = g[ny*w + nx].magnitude;
        if (other > m || (sign < 0 && other == m))
            return 0;
    }
    return m;
}

void canny_track(const double *peaks, Image *out, double low, double high,
                 size_t *queue)
{
    size_t w = out->width, h = out->height;
    size_t head = 0, tail = 0;
    for (size_t i = 0; i < w*h; ++i) {
        bool strong = peaks[i] >= high;
        out->pixels[i] = strong ? (uint8_t)out->max_gray : 0;
        if (strong)
            queue[tail++] = i;
    }
    /* Unmarked positive peaks at least low are weak. Mark on enqueue
       so even intersecting paths never queue a pixel twice. */
    while (head < tail) {
        size_t i = queue[head++], x = i % w, y = i / w;
        for (size_t r = y ? y - 1 : 0; r <= y + 1 && r < h; ++r) {
            for (size_t c = x ? x - 1 : 0; c <= x + 1 && c < w; ++c) {
                size_t j = r*w + c;
                if (!out->pixels[j] && peaks[j] > 0 && peaks[j] >= low) {
                    out->pixels[j] = (uint8_t)out->max_gray;
                    queue[tail++] = j;
                }
            }
        }
    }
}

Image *edge_canny(const Image *src, int size, double sigma,
                  double low, double high)
{
    if (!src || !isfinite(low) || !isfinite(high) ||
        low < 0 || low >= high || high > src->max_gray)
        return NULL;
    Image *smooth = filter_gaussian(src, size, sigma);
    if (!smooth)
        return NULL;

    size_t w = src->width, h = src->height, n = w*h;
    Image *out = NULL;
    Gradient *g = NULL;
    double *peaks = NULL;
    size_t *queue = NULL;
    if (n > SIZE_MAX / sizeof *g || n > SIZE_MAX / sizeof *queue)
        goto cleanup;
    g = malloc(n * sizeof *g);
    peaks = malloc(n * sizeof *peaks);
    if (!g || !peaks)
        goto cleanup;
    canny_gradients(smooth, g);
    image_free(&smooth);
    for (size_t i = 0; i < n; ++i)
        peaks[i] = canny_peak(g, w, h, i);
    free(g);
    g = NULL;

    queue = malloc(n * sizeof *queue);
    if (!queue)
        goto cleanup;
    out = image_create(w, h, src->max_gray);
    if (out)
        canny_track(peaks, out, low, high, queue);

cleanup:
    image_free(&smooth);
    free(g);
    free(peaks);
    free(queue);
    return out;
}
