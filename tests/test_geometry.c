#include "geometry.h"
#include <assert.h>
#include <stdio.h>

static Image *make_2x2(void)
{
    Image *img = image_create(2, 2, 255);
    assert(img != NULL);
    /*
     * 10  20
     * 30  40
     */
    img->pixels[0] = 10;
    img->pixels[1] = 20;
    img->pixels[2] = 30;
    img->pixels[3] = 40;
    return img;
}

int main(void)
{
    Image *img = make_2x2();

    /* Scale up 2x -> 4x4 */
    Image *up = geom_enlarge(img, 2);
    assert(up != NULL);
    assert(up->width == 4 && up->height == 4);
    assert(up->pixels[0] == 10);
    assert(up->pixels[3 * 4 + 3] == 40);

    /* Scale down 0.5x -> 1x1 */
    Image *down = geom_reduce(img, 2);
    assert(down != NULL);
    assert(down->width == 1 && down->height == 1);

    assert(down->pixels[0] == 25);
    assert(!geom_enlarge(img, SIZE_MAX) && !geom_reduce(img, 3));
    assert(!geom_rotate_cw(img, 450));
    /* Invalid scale */
    assert(geom_reduce(img, 0) == NULL);
    assert(geom_enlarge(img, 0) == NULL);

    /* Rotate CW 90 -> 30, 10 / 40, 20 */
    Image *r90 = geom_rotate_cw(img, 90);
    assert(r90 != NULL);
    assert(r90->width == 2 && r90->height == 2);
    assert(r90->pixels[0] == 30 && r90->pixels[1] == 10);
    assert(r90->pixels[2] == 40 && r90->pixels[3] == 20);

    /* Invalid angle */
    assert(geom_rotate_cw(img, 45) == NULL);

    /* Flip horizontal -> 20, 10 / 40, 30 */
    Image *fh = geom_flip_horizontal(img);
    assert(fh != NULL);
    assert(fh->pixels[0] == 20 && fh->pixels[1] == 10);
    assert(fh->pixels[2] == 40 && fh->pixels[3] == 30);

    /* Flip vertical -> 30, 40 / 10, 20 */
    Image *fv = geom_flip_vertical(img);
    assert(fv != NULL);
    assert(fv->pixels[0] == 30 && fv->pixels[1] == 40);
    assert(fv->pixels[2] == 10 && fv->pixels[3] == 20);

    /* Crop 1x1 at (1, 1) -> 40 */
    Image *cr = geom_crop(img, 1, 1, 1, 1);
    assert(cr != NULL);
    assert(cr->width == 1 && cr->height == 1 && cr->pixels[0] == 40);

    /* Out-of-bounds crop */
    assert(geom_crop(img, 1, 1, 2, 1) == NULL);
    assert(geom_crop(img, 0, 0, 0, 1) == NULL);

    image_free(&cr);
    image_free(&fv);
    image_free(&fh);
    image_free(&r90);
    image_free(&down);
    image_free(&up);
    image_free(&img);

    printf("All geometry tests passed.\n");
    return 0;
}
