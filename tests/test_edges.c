#include "edges.h"
#include "../src/canny_internal.h"
#include <math.h>

static void test_canny(void);
#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef Image *(*Detector)(const Image *, int);

static void check(Detector detect, size_t w, size_t h, int max_gray,
                  const uint8_t *input, int threshold, const uint8_t *expected)
{
    Image *src = image_create(w, h, max_gray);
    assert(src);
    uint8_t *pixels = src->pixels;
    memcpy(pixels, input, w * h);
    Image *out = detect(src, threshold);
    assert(image_is_valid(out) && out != src && out->pixels != pixels);
    assert(src->width == w && src->height == h && src->max_gray == max_gray);
    assert(src->pixels == pixels && memcmp(pixels, input, w * h) == 0);
    image_free(&src);
    assert(out->width == w && out->height == h && out->max_gray == max_gray);
    assert(memcmp(expected, out->pixels, w * h) == 0);
    image_free(&out);
}

static void common_cases(Detector detect)
{
    const uint8_t flat[9] = {7,7,7,7,7,7,7,7,7};
    const uint8_t black[9] = {0};
    check(detect, 3, 3, 7, flat, EDGE_GRAYSCALE, black);
    check(detect, 1, 1, 7, flat, 1, black);
    check(detect, 1, 1, 7, flat, EDGE_GRAYSCALE, black);

    const uint8_t vertical[] = {0,0,255,255};
    const uint8_t horizontal[] = {255,255,0,0};
    const uint8_t step[] = {0,255,255,0};
    check(detect, 4, 1, 255, vertical, EDGE_GRAYSCALE, step);
    check(detect, 1, 4, 255, horizontal, EDGE_GRAYSCALE, step);
    check(detect, 1, 4, 255, horizontal, 255, step);

    /* Plane 3x + 4y. Center gradients are (24,32) or (18,24).
       Replication halves the derivative along each boundary normal. */
    const uint8_t plane[] = {0,3,6, 4,7,10, 8,11,14};
    const uint8_t expected[] = {5,7,5, 9,10,9, 5,7,5};
    check(detect, 3, 3, 14, plane, EDGE_GRAYSCALE, expected);
    check(detect, 3, 3, 14, plane, 9, (uint8_t[]){0,0,0,14,14,14,0,0,0});

    uint8_t p = 1;
    Image bad = {1, 1, 10, &p};
    assert(!detect(NULL, 0));
    assert(!detect(&bad, -1));
    assert(!detect(&bad, 11));
    p = 11;
    assert(!detect(&bad, 0));
    bad.pixels = NULL;
    assert(!detect(&bad, 0));
}

int main(void)
{
    common_cases(edge_sobel);
    common_cases(edge_prewitt);
    /* Top left gives (-300,-300) / 4 or (-200,-200) / 3.
       Sobel clips to 100. The other three pixels also test replication. */
    const uint8_t corner[] = {100,0,0,0};
    check(edge_sobel, 2, 2, 100, corner, 0, (uint8_t[]){100,79,79,35});
    check(edge_prewitt, 2, 2, 100, corner, 0, (uint8_t[]){94,75,75,47});
    test_canny();
    puts("All edge tests passed.");
    return 0;
}


static void test_gradients_and_peaks(void)
{
    uint8_t plane[] = {0,3,6, 4,7,10, 8,11,14};
    Image a = {3,3,14,plane};
    Gradient g[9];
    canny_gradients(&a, g);
    /* Center Gx = 24, Gy = 32. At the corner both are halved. */
    assert(g[4].magnitude == 10 && g[0].magnitude == 5);
    assert(fabs(g[4].angle - atan2(4.0, 3.0)) < 1e-12);
    assert(canny_peak(g, 3, 3, 4) == 10);
    assert(canny_peak(g, 3, 3, 0) == 0);

    const int neighbors[] = {5,8,7,2};
    const double directions[] = {0, atan2(1,1), atan2(1,0), atan2(-1,1)};
    for (int k = 0; k < 4; ++k) {
        Gradient ridge[9] = {0};
        ridge[4] = (Gradient){6.25, directions[k]};
        ridge[neighbors[(k+1)%4]].magnitude = 20;
        assert(canny_peak(ridge, 3, 3, 4) == 6.25);
        ridge[neighbors[k]].magnitude = 6.5;
        assert(canny_peak(ridge, 3, 3, 4) == 0);
    }
}

static void test_tracking(void)
{
    enum { N = 4096 };
    double chain[N];
    size_t queue[N];
    Image *out = image_create(N, 1, 12);
    assert(out);
    for (size_t i = 0; i < N; ++i)
        chain[i] = 2.5;
    chain[N-1] = 8;
    chain[3] = 2.49;
    canny_track(chain, out, 2.5, 8, queue);
    for (size_t i = 0; i < N; ++i)
        assert(out->pixels[i] == (i > 3 ? 12 : 0));
    image_free(&out);

    const double diagonal[] = {9,0,0,0,4, 0,2,0,0,4, 0,0,1,0,0};
    const uint8_t expected[] = {9,0,0,0,0, 0,9,0,0,0, 0,0,9,0,0};
    out = image_create(5, 3, 9);
    assert(out);
    canny_track(diagonal, out, 0, 9, queue);
    assert(!memcmp(out->pixels, expected, sizeof expected));
    image_free(&out);
}

static void test_canny(void)
{
    test_gradients_and_peaks();
    test_tracking();
    /* Gaussian axis weights 1:2:1 give 0,0,20,60,80,80.
       Scaled Sobel gives 0,20,60,60,20,0. Keep the first tied peak. */
    const uint8_t input[] = {0,0,0,80,80,80};
    Image *a = image_create(6, 1, 80);
    assert(a);
    memcpy(a->pixels, input, sizeof input);
    double sigma = 1 / sqrt(2 * log(2.0));
    Image *b = edge_canny(a, 3, sigma, 0, 60);
    assert(image_is_valid(b) && b != a && b->pixels != a->pixels);
    assert(b->width == 6 && b->height == 1 && b->max_gray == 80);
    assert(!memcmp(b->pixels, (uint8_t[]){0,0,80,0,0,0}, 6));
    image_free(&b);
    b = edge_canny(a, 3, sigma, 1, 60.1);
    assert(b && !memcmp(b->pixels, (uint8_t[6]){0}, 6));
    image_free(&b);
    /* 5x5 axis weights 1:8:16:8:1 give 0,2,21,59,78,80 after rounding. */
    b = edge_canny(a, 5, sigma, 0, 57);
    assert(b && !memcmp(b->pixels, (uint8_t[]){0,0,80,0,0,0}, 6));
    image_free(&b);
    b = edge_canny(a, 5, sigma, 0, 58);
    assert(b && !memcmp(b->pixels, (uint8_t[6]){0}, 6));
    image_free(&b);
    assert(!edge_canny(NULL, 3, 1, 0, 1));
    assert(!edge_canny(a, 4, 1, 0, 1));
    assert(!edge_canny(a, 3, 0, 0, 1));
    assert(!edge_canny(a, 3, INFINITY, 0, 1));
    assert(!edge_canny(a, 3, NAN, 0, 1));
    assert(!edge_canny(a, 3, 1, -1, 1));
    assert(!edge_canny(a, 3, 1, 1, 1));
    assert(!edge_canny(a, 3, 1, 2, 1));
    assert(!edge_canny(a, 3, 1, 1, 81));
    assert(!edge_canny(a, 3, 1, NAN, 1));
    assert(!edge_canny(a, 3, 1, 1, NAN));
    assert(a->width == 6 && a->height == 1 && a->max_gray == 80);
    assert(!memcmp(a->pixels, input, 6));
    image_free(&a);
    for (size_t side = 1; side <= 6; ++side) {
        a = image_create(side, side, 1);
        assert(a);
        memset(a->pixels, 1, side*side);
        b = edge_canny(a, 5, 1.2, 0, 1);
        assert(b && !memcmp(b->pixels, (uint8_t[36]){0}, side*side));
        image_free(&a);
        image_free(&b);
    }
}
