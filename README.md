# CS3005-Image-Processing
Interactive grayscale image processing and analysis application in C

## Run the application

Use a C11 compiler with libm and GNU Make. These commands run from the repository root.
On Windows, substitute the .exe names. The application has no Python dependency.

```sh
make CC=gcc
./cs3005
make test CC=gcc
make check-memory CC=gcc
make clean
```

For Zig 0.13 use `make CC="zig cc" test check-memory`. Clean uses rm.
To compile without Make in a shell with glob expansion, run
`cc -std=c11 -Wall -Wextra -Wpedantic -Iinclude src/*.c -lm -o cs3005`.
Use a writable checkout for tests. Reserve test_*.pgm, test_hist.csv and
test_history.txt in the root for test fixtures.

Enter one command per line. Use unquoted paths, including spaces.
Type help for the complete menu. A sample session follows.

```text
load experiments/clean/building.pgm
stats
median 3
stretch
sobel 35
undo
metrics
compare experiments/clean/tree.pgm
hist histogram.csv
save restored.pgm
history operations.txt
exit
```

The menu reads whole lines (up to 1023 bytes). File commands use the rest of
the line as the path. Output paths can overwrite existing files, so use new
names. A dirty load, reset or exit offers `save PATH`, `discard` or `cancel`.
On EOF the application warns if dirty and releases memory. Use exit for a
save prompt. Sessions retain a pristine original, current result, one undo
step and a snapshot of the last save. Dirty state compares pixels, dimensions
and range. Reset is itself undoable. A successful load starts a new image
and clears undo. The chronological session log keeps successful loads, edits
with parameters, undo, reset and saves across loads. Export it with history.
It is an audit trail, not a batch interpreter.

## Input and transformations

- P2 only. Whitespace and # comments are accepted. Dimensions must be
  positive, max_gray must be 1..255, and exactly width times height decimal
  samples must lie in 0..max_gray. Preserve the declared range on load/save.
- `enlarge N` duplicates each pixel into an N by N square. `reduce N` uses
  disjoint N by N block means rounded to nearest, half up. N is a positive
  integer. Reject partial blocks on either axis. N=1 returns an independent copy.
- `rotate 90`, `rotate 180`, `rotate 270` are clockwise. flipx swaps left
  and right, flipy swaps top and bottom. `crop X Y W H` starts at zero-based
  coordinates from the upper left. The entire positive rectangle must fit.
- For peak M, negative computes M-p. brightness adds a signed integer then
  clips to [0,M]. stretch maps observed extrema linearly onto [0,M].
  threshold T maps p >= T to M and the rest to zero, with T in [0,M].
- stats prints extrema, mean and population standard deviation. hist PATH
  writes value,count and all 256 bins of round(255*p/M). equalize maps the
  cumulative count C to round(M*(C-Cmin)/(N-Cmin)) for occupied bins,
  where N counts pixels and Cmin is the first positive cumulative count.
  Equalization and stretch retain a constant image. Rounding is half up.
- Filter K is 3 or 5. Supply finite positive sigma for Gaussian and Canny.
  Omit the Sobel/Prewitt threshold for grayscale. metrics compares with
  the original. compare PATH uses another P2 image and compare alone uses
  the original. LBP output always uses max_gray 255.

## Deliverables

See the [pre-merge audit and video index](docs/AUDIT.md) for the repeat measurements and checklist.

- [Technical report (Turkish)](docs/report.pdf) and [17-minute silent automated demo](docs/demo.mp4)
- [Tests](docs/TESTS.md), [contributions and AI use](docs/CONTRIBUTIONS.md)
- [Plan](experiments/PLAN.md), [experimental report and reproduction](experiments/README.md)
- [Raw timings](experiments/raw.csv), [36 results](experiments/summary.csv),
  [Canny counts](experiments/canny.csv). Reproduce in a copy to protect measurements.
- [Small sample](data/small.pgm) and [prepared images](experiments/clean)

## Structure and ownership

- main starts the menu. menu handles commands, session owns snapshots and log,
  pgm handles files, geometry and intensity implement preprocessing.
- Each module has its own test under tests. The Makefile links all ten modules.
- To run the six original suites directly, use the following commands.

```sh
cc -std=c11 -Wall -Wextra -Wpedantic -Iinclude src/image.c tests/test_image.c -o test_image
cc -std=c11 -Wall -Wextra -Wpedantic -Iinclude src/image.c src/filters.c tests/test_filters.c -lm -o test_filters
cc -std=c11 -Wall -Wextra -Wpedantic -Iinclude src/image.c src/filters.c src/edges.c tests/test_edges.c -lm -o test_edges
cc -std=c11 -Wall -Wextra -Wpedantic -Iinclude src/image.c src/lbp.c tests/test_lbp.c -lm -o test_lbp
cc -std=c11 -Wall -Wextra -Wpedantic -Iinclude src/image.c src/noise.c tests/test_noise.c -lm -o test_noise
cc -std=c11 -Wall -Wextra -Wpedantic -Iinclude src/image.c src/filters.c src/metrics.c tests/test_metrics.c -lm -o test_metrics
./test_image
./test_filters
./test_edges
./test_lbp
./test_noise
./test_metrics
```

### Core image API

- `include/image.h` and `src/image.c` provide storage, validation, cloning and cleanup.
- `include/filters.h` and `src/filters.c` provide the three filters.
- `tests/test_image.c` and `tests/test_filters.c` exercise both modules.
- `data/` and `experiments/` contain the inputs and measured results.

`image_create(width, height, max_gray)` allocates a zero-filled, contiguous
uint8_t array indexed by y * width + x. Both dimensions must be positive and
their product must fit in size_t. The maximum uses int so invalid values can
be rejected before narrowing. The allowed range is 1 through 255.

`image_is_valid` checks dimensions, maximum, buffer presence and every sample
(0 through max_gray). Callers must provide a live buffer of at least width * height
bytes. C cannot infer its capacity from a pointer. Keep the layout fields intact.

Cloning, filtering and edge detection borrow a valid source without modifying it. Each successful
constructor, clone, filter or detector returns a separate owned image with its own pixels.
Invalid input or allocation failure returns NULL. Release each owner with
`image_free(&image)`. This clears the pointer and tolerates repeated calls.
Other aliases become invalid. Copying the struct by value shares the buffer.

## Spatial filters

Pass 3 or 5 as the square kernel side length. Every filter preserves dimensions
and max_gray. Each out-of-bounds coordinate is replaced by the nearest valid
coordinate, including on images smaller than the window.

- `filter_mean(src, size)` averages all 9 or 25 samples.
- `filter_median(src, size)` sorts the samples by insertion and takes the middle value.
- `filter_gaussian(src, size, sigma)` requires positive finite sigma in pixels.
  It divides each exp(-(x^2 + y^2)/(2 sigma^2)) weight by the sum over the window.
  For sigma below 0.01, off-center weights vanish at double precision and
  the center receives weight one.

Outputs are clamped to [0, max_gray] and rounded to the nearest integer with
halfway values rounded upward. Median samples are already integers.

## Sobel and Prewitt edges

The API in `include/edges.h` is implemented in `src/edges.c` and tested in
`tests/test_edges.c`. Both detectors replicate the nearest border pixels,
including for single rows and columns. They preserve width, height and max_gray.

```c
Image *strength = edge_sobel(src, EDGE_GRAYSCALE);
Image *binary = edge_prewitt(src, 1);
/* Check each result for NULL before use. */
image_free(&strength);
image_free(&binary);
```

The horizontal derivative Gx uses these 3x3 kernels. Gy uses their transposes
with positive y downward. Both gradients accumulate in double precision.

```text
Sobel          Prewitt
-1  0  1       -1  0  1
-2  0  2       -1  0  1
-1  0  1       -1  0  1
```

Divide sqrt(Gx^2 + Gy^2) by the sum of positive kernel coefficients
(4 for Sobel, 3 for Prewitt). A vertical or horizontal step from 20 to 80
therefore yields 60 with either detector. This fixed scale is independent
of other edges in the image. Clip at max_gray and round to nearest, ties up.
Strong diagonal responses can saturate.

EDGE_GRAYSCALE (0) returns these strengths. An integer threshold from 1
through max_gray maps rounded strengths at or above the threshold to max_gray
and all others to zero. Invalid thresholds, invalid images and allocation
failures return NULL. The caller owns each result independently of the source.


## Canny

```c
/* Example for an image with max_gray = 255 */
Image *edges = edge_canny(src, 5, 1.2, 20.0, 50.0);
if (edges) {
    /* Use the binary image here. */
    image_free(&edges);
}
```

1. Smooth with the existing Gaussian filter (size 3 or 5, positive finite
   sigma). This stage uses replicated boundaries and returns rounded uint8_t
   samples. Subsequent gradient calculations use double precision.
2. Apply the replicated-border Sobel kernels. Direction is atan2(Gy, Gx).
   Strength is sqrt(Gx^2 + Gy^2) / 4 in sample units. Canny keeps the
   unrounded, unclipped strength so strong diagonal peaks stay distinguishable.
3. Compare each strength with its two neighbors along the closest gradient
   axis (0, 45, 90 or 135 degrees). Ignore absent neighbors. To thin plateaus,
   require a strict increase from the preceding sample and allow equality
   with the next, scanning downwards or to the right for horizontal gradients.
4. Require finite thresholds with 0 <= low < high <= max_gray. Peaks at least
   high are strong. Positive peaks from low inclusive to high exclusive are
   weak. All other pixels are background. Zero never connects edges, even
   when low is zero. Fractional thresholds are supported.
5. Seed a FIFO queue with every strong pixel. Visit all eight neighbors,
   marking and enqueueing each unvisited weak neighbor until the queue is
   empty. This retains entire connected chains and drops isolated weak regions.

The output has the original dimensions and maximum. Retained edges are
max_gray and background is zero. The source is borrowed and unchanged.
Invalid input or allocation failure returns NULL. Temporary memory is linear
in pixel count and is released before return. The caller owns the result.

The internal stage declarations in `src/canny_internal.h` allow
`tests/test_edges.c` to exercise gradients, suppression and tracking directly.


## Local binary patterns and texture comparison

`include/lbp.h` declares the functions in `src/lbp.c`.
`tests/test_lbp.c` checks the codes, borders, histograms and distances.
Pass original grayscale images to all three functions.

```c
Image *codes = lbp_image(a);
double bins[LBP_BINS], distance;
if (lbp_histogram(a, bins) && lbp_compare(a, b, &distance)) {
    /* bins describes a. distance compares a and b. */
}
image_free(&codes);
```

For each interior pixel, start at the top left and move clockwise.
A neighbor greater than or equal to the center sets its bit.
The bit positions around the center C are

```text
7  6  5
0  C  4
1  2  3
```

The independently owned code image has the source dimensions, maximum 255
and a zero border. If either dimension is below three, every pixel is a
border pixel. Invalid input or allocation failure returns NULL.

The histogram counts only interior codes, including genuine interior zeros.
Each of the 256 counts is divided by (width - 2) times (height - 2), giving
a sum of one within floating-point precision. Histogram and comparison calls
compute codes directly without allocating code images. They return false
and leave the result unchanged for invalid inputs or missing interiors.

L1 distance sums the absolute differences between corresponding normalized
bins. Each image is normalized separately, so dimensions may differ.
Distances range from 0 (equal histograms) to 2 (no shared bins).
Smaller distances indicate more similar texture descriptors. The histogram
discards spatial arrangement, so even zero distance does not establish
that the images or depicted objects are identical.


## Salt-and-pepper noise

`include/noise.h` and `src/noise.c` provide
`noise_salt_pepper(source, density, seed)`. The caller owns the returned
clone and releases it with `image_free`. Invalid images, nonfinite densities,
densities outside [0, 1] and allocation failures return NULL.

The number of selected locations is round(density * width * height), with
half pixels rounded up. At each location the selection probability is the
number still needed divided by the number remaining. This samples without
replacement using constant extra space beyond the output. Each selected
pixel independently receives 0 or max_gray with equal probability. A pixel
may already have its assigned value, so the visible change count can be lower.

A local SplitMix64 generator starts from the supplied uint64_t seed each call.
Bounded draws use rejection sampling. Repeating the same inputs and seed
reproduces the output without changing global random state. See `tests/test_noise.c`.

## Quality metrics and filter timing

`include/metrics.h` and `src/metrics.c` provide double-precision measurements.
Both images must be valid with matching width, height and max_gray.
The metric functions return false on invalid input and leave the result unchanged.

- `metrics_mse` averages squared pixel differences over the entire image.
- `metrics_psnr` returns 10 * log10(max_gray^2 / MSE) in decibels, or positive
  infinity when MSE is zero. The peak is the declared maximum.

With an original image and a noisy copy already prepared, bracket only the
filter call. This example uses the headers metrics.h and filters.h.

```c
struct timespec start, end;
double seconds, mse, db;
bool started = metrics_now(&start);
Image *filtered = filter_mean(noisy, 3);
bool ended = metrics_now(&end);
if (filtered && started && ended && metrics_elapsed(&start, &end, &seconds)
    && metrics_mse(original, filtered, &mse)
    && metrics_psnr(original, filtered, &db)) {
    /* Record seconds, mse and db here. */
}
image_free(&filtered);
```

C11 timespec_get with TIME_UTC measures elapsed wall-clock seconds, including
filter validation and result allocation. Loading, noise generation, quality
calculations and cleanup are outside the interval. Clock resolution varies,
so a short interval may read zero. This clock can be adjusted by the system.
Negative intervals are rejected. See `tests/test_metrics.c`.
