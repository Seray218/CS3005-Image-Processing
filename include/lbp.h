#ifndef GRAY_LBP_H
#define GRAY_LBP_H

#include "image.h"

enum { LBP_BINS = 256 };

/* Borrow a grayscale source. Return an owned code image or NULL.
   Borders are zero, including the entire image if either dimension < 3. */
Image *lbp_image(const Image *source);

/* Both functions take original grayscale images, not precomputed codes.
   Return false without changing the output on invalid input or no interior. */
bool lbp_histogram(const Image *source, double bins[LBP_BINS]);
bool lbp_compare(const Image *a, const Image *b, double *distance);

#endif
