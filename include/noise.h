#ifndef GRAY_NOISE_H
#define GRAY_NOISE_H
#include "image.h"

/* Borrow source. Return an owned copy or NULL. Density must be in [0,1].
   Selected pixels can already equal their assigned extreme. */
Image *noise_salt_pepper(const Image *source, double density, uint64_t seed);
#endif
