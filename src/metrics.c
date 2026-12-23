#include "metrics.h"
#include <math.h>

bool metrics_mse(const Image *a, const Image *b, double *mse)
{
    if (!mse || !image_is_valid(a) || !image_is_valid(b) ||
        a->width != b->width || a->height != b->height ||
        a->max_gray != b->max_gray)
        return false;

    size_t n = a->width * a->height;
    double sum = 0;
    for (size_t i = 0; i < n; ++i) {
        double error = (double)a->pixels[i] - b->pixels[i];
        sum += error * error;
    }
    *mse = sum / (double)n;
    return true;
}

bool metrics_psnr(const Image *a, const Image *b, double *db)
{
    double mse;
    if (!db || !metrics_mse(a, b, &mse))
        return false;
    double peak = a->max_gray;
    *db = mse == 0 ? INFINITY : 10.0 * log10(peak * peak / mse);
    return true;
}

bool metrics_now(struct timespec *stamp)
{
    return stamp && timespec_get(stamp, TIME_UTC) == TIME_UTC;
}

bool metrics_elapsed(const struct timespec *start, const struct timespec *end,
                     double *seconds)
{
    if (!start || !end || !seconds ||
        start->tv_nsec < 0 || start->tv_nsec >= 1000000000L ||
        end->tv_nsec < 0 || end->tv_nsec >= 1000000000L)
        return false;
    double delta = difftime(end->tv_sec, start->tv_sec) +
                   (end->tv_nsec - start->tv_nsec) / 1e9;
    if (delta < 0 || !isfinite(delta))
        return false;
    *seconds = delta;
    return true;
}
