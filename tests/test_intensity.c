#include "intensity.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool approx_eq(double a, double b)
{
    return fabs(a - b) < 1e-6;
}

int main(void)
{
    Image *img = image_create(2, 2, 255);
    assert(img != NULL);
    /*
     *  50  100
     * 150  200
     */
    img->pixels[0] = 50;
    img->pixels[1] = 100;
    img->pixels[2] = 150;
    img->pixels[3] = 200;

    ImageStats st;
    assert(inten_compute_stats(img, &st));
    assert(st.min_val == 50 && st.max_val == 200);
    assert(approx_eq(st.mean, 125.0));
    assert(approx_eq(st.stddev, sqrt(3125.0)));

    Image *neg = inten_negative(img);
    assert(neg != NULL && neg->pixels[0] == 205 && neg->pixels[3] == 55);

    Image *bright = inten_brightness(img, 100);
    assert(bright != NULL && bright->pixels[1] == 200 && bright->pixels[3] == 255);

    Image *dark = inten_brightness(img, -80);
    assert(dark != NULL && dark->pixels[0] == 0 && dark->pixels[3] == 120);

    Image *stretch = inten_contrast_stretch(img);
    assert(stretch != NULL && stretch->pixels[0] == 0 && stretch->pixels[3] == 255);

    Image *th = inten_threshold(img, 125);
    assert(th != NULL && th->pixels[0] == 0 && th->pixels[1] == 0 &&
           th->pixels[2] == 255 && th->pixels[3] == 255);

    size_t bins = 0;
    size_t *hist = inten_compute_histogram(img, &bins);
    assert(hist != NULL && bins == 256);
    assert(hist[50] == 1 && hist[100] == 1 && hist[150] == 1 && hist[200] == 1);
    free(hist);

    assert(inten_save_histogram_csv(img, "test_hist.csv"));

    FILE *csv = fopen("test_hist.csv", "r");
    char header[32];
    assert(csv && fgets(header, sizeof header, csv) && !strcmp(header, "value,count\n"));
    for (size_t i = 0; i < 256; ++i) {
        size_t bin, freq;
        assert(fscanf(csv, "%zu,%zu", &bin, &freq) == 2);
        assert(bin == i && freq == (i > 0 && i <= 200 && i % 50 == 0));
    }
    assert(fclose(csv) == 0);
    assert(remove("test_hist.csv") == 0);

    Image *eq = inten_equalize_histogram(img);
    assert(eq != NULL && image_is_valid(eq));
    assert(eq->pixels[0] == 0 && eq->pixels[3] == 255);

    image_free(&eq);
    image_free(&th);
    image_free(&stretch);
    image_free(&dark);
    image_free(&bright);
    image_free(&neg);
    image_free(&img);

    printf("All intensity tests passed.\n");
    return 0;
}
