#ifndef GRAY_METRICS_H
#define GRAY_METRICS_H
#include "image.h"
#include <time.h>

/* Equal dimensions and max_gray required. Outputs unchanged on failure. */
bool metrics_mse(const Image *a, const Image *b, double *mse);
bool metrics_psnr(const Image *a, const Image *b, double *db);

/* Capture wall-clock time and calculate elapsed seconds. */
bool metrics_now(struct timespec *stamp);
bool metrics_elapsed(const struct timespec *start, const struct timespec *end,
                     double *seconds);
#endif
