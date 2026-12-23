#include "lbp.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static void test_codes(void)
{
    /* Clockwise from top left: 5,3,7,2,6,5,1,9 -> 10101101. */
    const uint8_t original[] = {5,3,7, 9,5,2, 1,5,6};
    Image *a = image_create(3, 3, 9);
    assert(a);
    memcpy(a->pixels, original, 9);
    Image *out = lbp_image(a);
    assert(image_is_valid(out) && out != a && out->pixels != a->pixels);
    assert(out->width == 3 && out->height == 3 && out->max_gray == 255);
    assert(!memcmp(out->pixels, (uint8_t[]){0,0,0,0,173,0,0,0,0}, 9));
    assert(!memcmp(a->pixels, original, 9) && a->max_gray == 9);
    image_free(&a);
    assert(out->pixels[4] == 173);
    image_free(&out);

    const int order[] = {0,1,2,5,8,7,6,3};
    for (int k = 0; k < 8; ++k) {
        uint8_t p[9] = {0};
        p[4] = p[order[k]] = 1;
        Image bit = {3,3,1,p};
        out = lbp_image(&bit);
        assert(out && out->pixels[4] == (128u >> k));
        image_free(&out);
    }
}

static void test_histograms(void)
{
    uint8_t p[15] = {0};
    p[7] = 9; /* Interior centers 0,9,0 yield codes 255,0,255. */
    uint8_t before[15];
    memcpy(before, p, sizeof p);
    Image mixed = {5,3,9,p};
    double bins[LBP_BINS];
    assert(lbp_histogram(&mixed, bins));
    assert(bins[0] == 1.0/3 && bins[255] == 2.0/3);
    double sum = 0;
    for (int i = 0; i < LBP_BINS; ++i) {
        assert(bins[i] >= 0 && bins[i] <= 1);
        sum += bins[i];
    }
    assert(fabs(sum - 1) < 1e-12);

    uint8_t flat[16], dark[9] = {0};
    memset(flat, 70, sizeof flat);
    Image a = {4,4,100,flat}, b = {3,3,1,dark};
    Image *out = lbp_image(&a);
    assert(out && out->width == 4 && out->height == 4);
    for (size_t i = 0; i < 16; ++i)
        assert(out->pixels[i] == ((i == 5 || i == 6 || i == 9 || i == 10) ? 255 : 0));
    image_free(&out);
    assert(lbp_histogram(&a, bins) && bins[0] == 0 && bins[255] == 1);
    double d;
    assert(lbp_compare(&mixed, &mixed, &d) && d == 0);
    assert(lbp_compare(&a, &b, &d) && d == 0);
    assert(lbp_compare(&mixed, &a, &d) && fabs(d - 2.0/3) < 1e-12);
    assert(lbp_compare(&a, &mixed, &d) && fabs(d - 2.0/3) < 1e-12);
    dark[4] = 1;
    assert(lbp_compare(&a, &b, &d) && d == 2);
    assert(!memcmp(p, before, sizeof p));
    for (size_t i = 0; i < sizeof flat; ++i)
        assert(flat[i] == 70);
    assert(!memcmp(dark, (uint8_t[9]){[4] = 1}, 9));
}

static void test_invalid_and_small(void)
{
    uint8_t p[9] = {0};
    Image good = {3,3,1,p};
    double bins[LBP_BINS] = {-1}, d = -1;
    assert(!lbp_histogram(&good, NULL));
    assert(!lbp_compare(&good, &good, NULL));
    Image missing = {3,3,1,NULL}, bad = {3,3,256,p};
    uint8_t high[9] = {2};
    Image invalid = {3,3,1,high};
    const Image *cases[] = {NULL, &missing, &bad, &invalid};
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        assert(!lbp_image(cases[i]));
        assert(!lbp_histogram(cases[i], bins));
        assert(!lbp_compare(cases[i], &good, &d));
        assert(!lbp_compare(&good, cases[i], &d));
    }
    Image small[] = {{1,1,1,p}, {2,4,1,p}, {4,2,1,p}};
    for (size_t i = 0; i < 3; ++i) {
        Image *out = lbp_image(&small[i]);
        assert(out && out->max_gray == 255);
        assert(out->width == small[i].width && out->height == small[i].height);
        assert(!memcmp(out->pixels, p, out->width * out->height));
        image_free(&out);
        assert(!lbp_histogram(&small[i], bins));
        assert(!lbp_compare(&small[i], &good, &d));
        assert(!lbp_compare(&good, &small[i], &d));
    }
    assert(d == -1 && bins[0] == -1);
}

int main(void)
{
    test_codes();
    test_histograms();
    test_invalid_and_small();
    puts("All LBP tests passed.");
    return 0;
}
