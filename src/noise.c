#include "noise.h"
#include <math.h>

/* SplitMix64, with per-call state so other random draws cannot affect it. */
static uint64_t next_random(uint64_t *state)
{
    uint64_t z = (*state += UINT64_C(0x9e3779b97f4a7c15));
    z = (z ^ (z >> 30)) * UINT64_C(0xbf58476d1ce4e5b9);
    z = (z ^ (z >> 27)) * UINT64_C(0x94d049bb133111eb);
    return z ^ (z >> 31);
}

/* Reject the incomplete residue group to avoid modulo bias. */
static uint64_t draw_below(uint64_t *state, uint64_t bound)
{
    uint64_t cutoff = (UINT64_MAX - bound + 1) % bound;
    uint64_t x;
    do {
        x = next_random(state);
    } while (x < cutoff);
    return x % bound;
}

Image *noise_salt_pepper(const Image *source, double density, uint64_t seed)
{
    if (!isfinite(density) || density < 0 || density > 1)
        return NULL;
    Image *out = image_clone(source);
    if (!out)
        return NULL;

    size_t n = out->width * out->height;
    double count = round(density * (double)n);
    size_t needed = count >= (double)n ? n : (size_t)count;
    /* Sample without replacement in one pass. If all remaining pixels
       are needed, selection is certain and needs no random draw. */
    for (size_t i = 0; needed && i < n; ++i) {
        size_t remaining = n - i;
        if (needed == remaining || draw_below(&seed, remaining) < needed) {
            out->pixels[i] = (next_random(&seed) & 1) ? (uint8_t)out->max_gray : 0;
            --needed;
        }
    }
    return out;
}
