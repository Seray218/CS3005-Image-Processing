#ifndef GRAY_INTENSITY_H
#define GRAY_INTENSITY_H

#include "image.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    int min_val;
    int max_val;
    double mean;
    double stddev;
} ImageStats;

Image *inten_negative(const Image *src);
Image *inten_brightness(const Image *src, int delta);
Image *inten_contrast_stretch(const Image *src);
Image *inten_threshold(const Image *src, int thresh);
Image *inten_equalize_histogram(const Image *src);

bool inten_compute_stats(const Image *src, ImageStats *out_stats);
/* Always 256 normalized bins. Caller frees the returned array with free(). */
size_t *inten_compute_histogram(const Image *src, size_t *out_bins);
bool inten_save_histogram_csv(const Image *src, const char *path);

#endif
