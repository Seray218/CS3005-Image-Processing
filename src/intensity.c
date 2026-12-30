#include "intensity.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static uint8_t clamp_to_max(long val, int max_gray)
{
    if (val < 0)
        return 0;
    if (val > max_gray)
        return (uint8_t)max_gray;
    return (uint8_t)val;
}

Image *inten_negative(const Image *src)
{
    if (!image_is_valid(src))
        return NULL;

    Image *dst = image_create(src->width, src->height, src->max_gray);
    if (!dst)
        return NULL;

    size_t count = src->width * src->height;
    for (size_t i = 0; i < count; ++i) {
        long inv = (long)src->max_gray - (long)src->pixels[i];
        dst->pixels[i] = clamp_to_max(inv, src->max_gray);
    }
    return dst;
}

Image *inten_brightness(const Image *src, int delta)
{
    if (!image_is_valid(src))
        return NULL;

    Image *dst = image_create(src->width, src->height, src->max_gray);
    if (!dst)
        return NULL;

    /* Larger offsets saturate every pixel. Bound the addend before addition. */
    int offset = delta > 255 ? 255 : delta < -255 ? -255 : delta;
    size_t count = src->width * src->height;
    for (size_t i = 0; i < count; ++i) {
        long val = src->pixels[i] + offset;
        dst->pixels[i] = clamp_to_max(val, src->max_gray);
    }
    return dst;
}

Image *inten_contrast_stretch(const Image *src)
{
    ImageStats st;
    if (!inten_compute_stats(src, &st))
        return NULL;

    Image *dst = image_create(src->width, src->height, src->max_gray);
    if (!dst)
        return NULL;

    size_t count = src->width * src->height;
    int range = st.max_val - st.min_val;
    if (range <= 0) {
        for (size_t i = 0; i < count; ++i)
            dst->pixels[i] = clamp_to_max(st.min_val, src->max_gray);
        return dst;
    }

    for (size_t i = 0; i < count; ++i) {
        double norm = ((double)src->pixels[i] - (double)st.min_val) / (double)range;
        long scaled = llround(norm * (double)src->max_gray);
        dst->pixels[i] = clamp_to_max(scaled, src->max_gray);
    }
    return dst;
}

Image *inten_threshold(const Image *src, int thresh)
{
    if (!image_is_valid(src) || thresh < 0 || thresh > src->max_gray)
        return NULL;

    Image *dst = image_create(src->width, src->height, src->max_gray);
    if (!dst)
        return NULL;

    size_t count = src->width * src->height;
    for (size_t i = 0; i < count; ++i) {
        dst->pixels[i] = ((int)src->pixels[i] >= thresh)
                             ? (uint8_t)src->max_gray
                             : (uint8_t)0;
    }
    return dst;
}

bool inten_compute_stats(const Image *src, ImageStats *out_stats)
{
    if (!image_is_valid(src) || !out_stats)
        return false;

    size_t count = src->width * src->height;
    int min_v = (int)src->pixels[0];
    int max_v = (int)src->pixels[0];
    double sum = 0.0;

    for (size_t i = 0; i < count; ++i) {
        int v = (int)src->pixels[i];
        if (v < min_v)
            min_v = v;
        if (v > max_v)
            max_v = v;
        sum += (double)v;
    }

    double mean = sum / (double)count;
    double sq_diff_sum = 0.0;
    for (size_t i = 0; i < count; ++i) {
        double diff = (double)src->pixels[i] - mean;
        sq_diff_sum += diff * diff;
    }

    double variance = sq_diff_sum / (double)count;
    *out_stats = (ImageStats){
        .min_val = min_v,
        .max_val = max_v,
        .mean = mean,
        .stddev = sqrt(variance)
    };
    return true;
}

static unsigned normalized(const Image *src, size_t i)
{
    return (255u * src->pixels[i] + (unsigned)src->max_gray / 2u) /
           (unsigned)src->max_gray;
}

size_t *inten_compute_histogram(const Image *src, size_t *out_bins)
{
    if (!image_is_valid(src))
        return NULL;

    size_t bins = 256;
    size_t *hist = calloc(bins, sizeof *hist);
    if (!hist)
        return NULL;

    size_t count = src->width * src->height;
    for (size_t i = 0; i < count; ++i)
        hist[normalized(src, i)]++;

    if (out_bins)
        *out_bins = bins;
    return hist;
}

Image *inten_equalize_histogram(const Image *src)
{
    size_t bins = 0;
    size_t *hist = inten_compute_histogram(src, &bins);
    if (!hist)
        return NULL;

    Image *dst = image_create(src->width, src->height, src->max_gray);
    if (!dst) {
        free(hist);
        return NULL;
    }

    size_t total = src->width * src->height;
    size_t *cdf = calloc(bins, sizeof *cdf);
    if (!cdf) {
        free(hist);
        image_free(&dst);
        return NULL;
    }

    size_t cdf_min = 0;
    bool found_min = false;
    size_t running = 0;
    for (size_t v = 0; v < bins; ++v) {
        running += hist[v];
        cdf[v] = running;
        if (!found_min && hist[v] > 0) {
            cdf_min = cdf[v];
            found_min = true;
        }
    }

    uint8_t *lut = malloc(bins * sizeof *lut);
    if (!lut) {
        free(cdf);
        free(hist);
        image_free(&dst);
        return NULL;
    }

    if (!found_min || total == cdf_min) {
        for (size_t v = 0; v < bins; ++v)
            lut[v] = (uint8_t)((v * src->max_gray + 127) / 255);
    } else {
        double denom = (double)(total - cdf_min);
        for (size_t v = 0; v < bins; ++v) {
            size_t above = cdf[v] > cdf_min ? cdf[v] - cdf_min : 0;
            double scaled = ((double)above / denom) * src->max_gray;
            lut[v] = clamp_to_max(llround(scaled), src->max_gray);
        }
    }

    for (size_t i = 0; i < total; ++i)
        dst->pixels[i] = lut[normalized(src, i)];

    free(lut);
    free(cdf);
    free(hist);
    return dst;
}

bool inten_save_histogram_csv(const Image *src, const char *path)
{
    if (!path)
        return false;

    size_t bins = 0;
    size_t *hist = inten_compute_histogram(src, &bins);
    if (!hist)
        return false;

    FILE *fp = fopen(path, "w");
    if (!fp) {
        free(hist);
        return false;
    }

    if (fprintf(fp, "value,count\n") < 0) {
        fclose(fp);
        free(hist);
        return false;
    }

    for (size_t v = 0; v < bins; ++v) {
        if (fprintf(fp, "%zu,%zu\n", v, hist[v]) < 0) {
            fclose(fp);
            free(hist);
            return false;
        }
    }

    int close_err = fclose(fp);
    free(hist);
    return close_err == 0;
}
