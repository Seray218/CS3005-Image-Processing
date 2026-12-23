#include "metrics.h"
#include "filters.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>

static void reject(const Image *a, const Image *b)
{
    double value = -1;
    assert(!metrics_mse(a, b, &value));
    assert(!metrics_psnr(a, b, &value));
    assert(value == -1);
}

static void timing(const Image *a)
{
    struct timespec start = {0}, end = {0};
    start.tv_sec = 10;
    start.tv_nsec = 900000000;
    end.tv_sec = 11;
    end.tv_nsec = 150000000;
    double seconds;
    assert(metrics_elapsed(&start, &end, &seconds) && seconds == 0.25);
    assert(!metrics_elapsed(&end, &start, &seconds));
    assert(!metrics_elapsed(NULL, &end, &seconds));
    assert(!metrics_elapsed(&start, &end, NULL));
    assert(!metrics_now(NULL));
    assert(metrics_now(&start));
    Image *result = filter_mean(a, 3);
    assert(metrics_now(&end));
    assert(result && metrics_elapsed(&start, &end, &seconds) && seconds >= 0);
    image_free(&result);
}

int main(void)
{
    uint8_t p[] = {0, 3, 4, 10}, q[] = {2, 3, 4, 8};
    Image a = {2,2,10,p}, b = {2,2,10,q};
    double mse, db;
    /* Errors -2,0,0,2 give MSE 2 and PSNR 10 log10(50). */
    assert(metrics_mse(&a, &b, &mse) && mse == 2);
    assert(metrics_psnr(&a, &b, &db) && fabs(db - 16.98970004336019) < 1e-12);
    assert(metrics_mse(&b, &a, &mse) && mse == 2);
    assert(metrics_mse(&a, &a, &mse) && mse == 0);
    assert(metrics_psnr(&a, &a, &db) && isinf(db) && db > 0);
    Image black = {1,1,255,(uint8_t[]){0}};
    Image white = {1,1,255,(uint8_t[]){255}};
    assert(metrics_mse(&black, &white, &mse) && mse == 65025);
    assert(metrics_psnr(&black, &white, &db) && db == 0);
    reject(NULL, &a);
    reject(&a, NULL);
    reject(&a, &(Image){1,4,10,q});
    reject(&a, &(Image){2,1,10,q});
    reject(&a, &(Image){2,2,11,q});
    reject(&a, &(Image){2,2,10,NULL});
    reject(&a, &(Image){2,2,10,(uint8_t[]){11,0,0,0}});
    assert(!metrics_mse(&a, &b, NULL));
    assert(!metrics_psnr(&a, &b, NULL));
    timing(&a);
    puts("All metrics tests passed.");
    return 0;
}
