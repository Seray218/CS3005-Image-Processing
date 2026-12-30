#ifndef GRAY_PGM_H
#define GRAY_PGM_H
#include "image.h"

typedef enum {
    PGM_OK,
    PGM_ERR_ARGUMENT,
    PGM_ERR_OPEN,
    PGM_ERR_FORMAT,
    PGM_ERR_SIZE,
    PGM_ERR_MAX_GRAY,
    PGM_ERR_PIXEL,
    PGM_ERR_RANGE,
    PGM_ERR_EXTRA,
    PGM_ERR_MEMORY,
    PGM_ERR_READ,
    PGM_ERR_WRITE
} PgmStatus;

/* On success *out receives an owned image (release with image_free).
   On failure *out is left unchanged. max_gray is preserved, not rescaled. */
PgmStatus pgm_load(const char *path, Image **out);
PgmStatus pgm_save(const char *path, const Image *image);
const char *pgm_status_message(PgmStatus status);
#endif
