#ifndef GRAY_EDGES_H
#define GRAY_EDGES_H
#include "image.h"

/* Zero requests grayscale strength. A threshold in [1, max_gray] selects
   strengths >= threshold. Return an owned image or NULL on failure. */
#define EDGE_GRAYSCALE 0
Image *edge_sobel(const Image *source, int threshold);
Image *edge_prewitt(const Image *source, int threshold);
/* Owned binary result or NULL. Require 0 <= low < high <= source->max_gray.
   Gaussian size is 3 or 5 and sigma must be positive and finite. */
Image *edge_canny(const Image *source, int size, double sigma,
                  double low, double high);
#endif
