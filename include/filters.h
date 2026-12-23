#ifndef GRAY_FILTERS_H
#define GRAY_FILTERS_H
#include "image.h"

/* Borrow source. Return an owned image or NULL. Size must be 3 or 5.
   Gaussian sigma must be finite and positive. All borders replicate. */
Image *filter_mean(const Image *source, int size);
Image *filter_median(const Image *source, int size);
Image *filter_gaussian(const Image *source, int size, double sigma);
#endif
