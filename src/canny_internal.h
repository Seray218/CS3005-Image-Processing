#ifndef CANNY_INTERNAL_H
#define CANNY_INTERNAL_H
#include "image.h"

/* Internal stage interfaces for tests. All arrays have width * height entries. */
typedef struct {
    double magnitude;
    double angle; /* radians, positive y down */
} Gradient;

void canny_gradients(const Image *smooth, Gradient *g);
double canny_peak(const Gradient *g, size_t w, size_t h, size_t i);
void canny_track(const double *peaks, Image *out, double low, double high,
                 size_t *queue);
#endif
