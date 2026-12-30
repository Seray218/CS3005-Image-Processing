#include "pgm.h"
#include <ctype.h>
#include <stdio.h>

/* Returns the next character that is neither whitespace nor part of a
   comment. A comment runs from '#' to the end of its line. */
static int next_significant(FILE *f)
{
    int c;
    while ((c = fgetc(f)) != EOF) {
        if (c == '#') {
            while (c != EOF && c != '\n' && c != '\r')
                c = fgetc(f);
        } else if (!isspace(c)) {
            return c;
        }
    }
    return EOF;
}

/* Reads an unsigned decimal integer. Rejects signs, letters, decimals
   and values that do not fit in size_t. */
static bool read_number(FILE *f, size_t *value)
{
    int c = next_significant(f);
    if (c == EOF || !isdigit(c))
        return false;
    size_t n = 0;
    do {
        size_t digit = (size_t)(c - '0');
        if (n > (SIZE_MAX - digit) / 10)
            return false;
        n = n * 10 + digit;
        c = fgetc(f);
    } while (c != EOF && isdigit(c));

    /* A number must end at whitespace, a comment or end of file. */
    if (c != EOF && c != '#' && !isspace(c))
        return false;
    if (c != EOF)
        ungetc(c, f);
    *value = n;
    return true;
}

static PgmStatus parse(FILE *f, Image **out)
{
    if (next_significant(f) != 'P' || fgetc(f) != '2')
        return PGM_ERR_FORMAT;
    int c = fgetc(f);
    if (c != '#' && (c == EOF || !isspace(c)))
        return PGM_ERR_FORMAT;
    ungetc(c, f);

    size_t width, height, max_gray;
    if (!read_number(f, &width) || !read_number(f, &height) ||
        !width || !height || width > SIZE_MAX / height)
        return PGM_ERR_SIZE;
    if (!read_number(f, &max_gray) || max_gray < 1 || max_gray > 255)
        return PGM_ERR_MAX_GRAY;

    Image *image = image_create(width, height, (int)max_gray);
    if (!image)
        return PGM_ERR_MEMORY;

    PgmStatus status = PGM_OK;
    for (size_t i = 0; i < width * height && status == PGM_OK; ++i) {
        size_t value;
        if (!read_number(f, &value))
            status = PGM_ERR_PIXEL;
        else if (value > max_gray)
            status = PGM_ERR_RANGE;
        else
            image->pixels[i] = (uint8_t)value;
    }
    if (status == PGM_OK && next_significant(f) != EOF)
        status = PGM_ERR_EXTRA;

    if (status == PGM_OK)
        *out = image;
    else
        image_free(&image);
    return status;
}

PgmStatus pgm_load(const char *path, Image **out)
{
    if (!path || !out)
        return PGM_ERR_ARGUMENT;
    FILE *f = fopen(path, "rb");
    if (!f)
        return PGM_ERR_OPEN;
    Image *tmp = NULL;
    PgmStatus status = parse(f, &tmp);
    int failed = ferror(f);
    if (fclose(f) || failed)
        status = PGM_ERR_READ;
    if (status == PGM_OK)
        *out = tmp;
    else
        image_free(&tmp);
    return status;
}

PgmStatus pgm_save(const char *path, const Image *image)
{
    if (!path || !image_is_valid(image))
        return PGM_ERR_ARGUMENT;
    FILE *f = fopen(path, "w");
    if (!f)
        return PGM_ERR_OPEN;

    bool ok = fprintf(f, "P2\n%zu %zu\n%d\n",
                      image->width, image->height, image->max_gray) > 0;
    size_t count = image->width * image->height;
    for (size_t i = 0; i < count && ok; ++i) {
        /* At most 16 values per line, also break at the end of a row. */
        size_t x = i % image->width;
        char end = (x + 1 == image->width || x % 16 == 15) ? '\n' : ' ';
        ok = fprintf(f, "%u%c", (unsigned)image->pixels[i], end) > 0;
    }
    if (fclose(f) != 0)
        ok = false;
    return ok ? PGM_OK : PGM_ERR_WRITE;
}

const char *pgm_status_message(PgmStatus status)
{
    switch (status) {
    case PGM_OK:           return "OK";
    case PGM_ERR_ARGUMENT: return "Invalid argument or image";
    case PGM_ERR_OPEN:     return "Cannot open file";
    case PGM_ERR_FORMAT:   return "Unsupported format (only P2 PGM)";
    case PGM_ERR_SIZE:     return "Invalid image dimensions";
    case PGM_ERR_MAX_GRAY: return "Maximum gray value must be 1-255";
    case PGM_ERR_PIXEL:    return "Missing or malformed pixel data";
    case PGM_ERR_RANGE:    return "Pixel value exceeds maximum gray value";
    case PGM_ERR_EXTRA:    return "Unexpected data after last pixel";
    case PGM_ERR_MEMORY:   return "Not enough memory";
    case PGM_ERR_READ: return "File read failed";
    case PGM_ERR_WRITE:    return "Writing the file failed";
    }
    return "Unknown error";
}
