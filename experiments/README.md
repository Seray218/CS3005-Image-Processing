# Restoring three images after impulse noise

Median 3x3 gave the lowest MSE and highest PSNR in eight of nine comparisons.
The exception was the portrait at 20% noise. Median 5x5 gained 0.61 dB there
(27.83 vs 27.22 dB), with a median runtime of 17.033 vs 4.562 ms.
For these inputs, median 3x3 is the best general choice when quality matters.
Mean 3x3 was fastest in all nine groups (0.790 to 0.892 ms per call).

## Best result per input and density

| Image | Noise | Noisy dB | Filter | MSE | PSNR dB | Median ms |
|---|---:|---:|---|---:|---:|---:|
| portre | 5% | 17.63 | median 3x3 | 44.81 | 31.62 | 3.825 |
| portre | 10% | 14.58 | median 3x3 | 54.78 | 30.74 | 4.236 |
| portre | 20% | 11.55 | median 5x5 | 107.15 | 27.83 | 17.033 |
| building | 5% | 18.00 | median 3x3 | 330.20 | 22.94 | 4.352 |
| building | 10% | 14.99 | median 3x3 | 349.00 | 22.70 | 4.793 |
| building | 20% | 11.92 | median 3x3 | 444.15 | 21.66 | 4.681 |
| tree | 5% | 18.36 | median 3x3 | 503.63 | 21.11 | 4.811 |
| tree | 10% | 15.40 | median 3x3 | 540.37 | 20.80 | 5.109 |
| tree | 20% | 12.30 | median 3x3 | 672.46 | 19.85 | 5.220 |

Every configuration improved PSNR over its own noisy baseline. Larger windows
had a visible cost on fine texture. For tree at 5%, median 5x5 lost 2.21 dB
relative to median 3x3. At the same density on building, mean 3x3 even
beat median 5x5 (21.68 vs 21.32 dB). The median advantage held for all
18 comparisons at matched kernel size. PSNR fell with increasing noise in
each of the 12 image and filter combinations. Median 5x5 was always slowest.

![PSNR with noisy baselines](figures/psnr_db.png)
![Mean squared error](figures/mse.png)
![Median elapsed milliseconds](figures/median_ms.png)

## Inspect the reconstructions

Each row shares one noisy buffer. Captions report PSNR against the clean crop.
All panels use the same 0 through 255 intensity range.

![Portrait](figures/portre.png)
![Building](figures/building.png)
![Tree](figures/tree.png)

## Canny on the clean building

| Low | High | Edge pixels of 65,536 | Coverage |
|---:|---:|---:|---:|
| 10 | 30 | 7,156 | 10.92% |
| 20 | 50 | 4,122 | 6.29% |
| 40 | 80 | 1,135 | 1.73% |

![Canny comparison](figures/canny.png)

With Gaussian size 5 and sigma 1.2 fixed, raising both thresholds reduced
coverage. The highest pair retained 15.86% of the edge count at the lowest
pair. Counts alone cannot establish accuracy without annotated edges.
Thresholds apply to the existing Canny implementation's Sobel magnitude
divided by four, after non-maximum suppression and before 8-connected tracking.

## Method and limits

See [the pre-run plan](PLAN.md). The source was branch
seray/image-processing-algorithms at 65a00ae plus this experiment directory.
Only the supplied JPEGs were used. Oriented crop rectangles are half-open
(left, top, right, bottom). Portrait used (0,77,660,737), building
(123,0,616,493), tree (0,1000,4000,5000). Pillow converted each square to
8-bit L and resized it with Lanczos to 256x256. The JPEGs remain unchanged.
The C runner reads only these plain P2 fixtures. All experiment I/O stays
in this directory, separate from application I/O and menu code.

[Noisy baselines](baseline.csv) record the exact seeds, changed pixel counts,
MSE and PSNR. The existing noise generator selects 3,277, 6,554 and 13,107
distinct locations at 5%, 10% and 20%, respectively. Some assignments leave
a pixel unchanged. All four filters read the same noisy image per group,
using replicated borders. MSE averages squared errors over all 65,536 pixels,
including borders. PSNR is 10 log10(255 squared / MSE), in dB.

[Raw measurements](raw.csv) contain 180 rows. The C runner checks repeated
outputs byte for byte and records their shared quality metrics. Each row of
[the summary](summary.csv) reports the third sorted time of five. The
[Canny counts](canny.csv) are separate. Files in clean/, noisy/, filtered/
and canny/ are P2 with max_gray 255. Filename percentages use two digits.

Measured on Windows with an Intel Core i5-12450H and Zig 0.13.0 cc at -O2.
The C11 TIME_UTC wall clock brackets a single filter call including validation
and allocation. Reads, writes, noise, metrics, comparisons and freeing outputs
are outside the interval. Timing varies with scheduling and clock resolution.
The report uses the final warning-free run only. Five calls share one noise
realization. These three images and fixed seeds do not estimate variation
across photographs or random seeds.

## Reproduce

Use a separate copy to preserve the recorded CSVs and images. Run from the
repository root with Pillow 11.3.0, Matplotlib 3.10.6 and a C11 compiler.
The six existing suites passed when built directly. GNU Make is optional.

```sh
make test CC="zig cc"
cd experiments
python prepare.py
zig cc -O2 -std=c11 -Wall -Wextra -Wpedantic -I../include runner.c ../src/image.c ../src/filters.c ../src/edges.c ../src/noise.c ../src/metrics.c -lm -o runner
./runner
python plot.py
```

On Windows use -o runner.exe and ./runner.exe. A C11 compiler such as gcc
can replace zig cc. Without GNU Make, use the six direct test commands in
the root README. The runner overwrites named results on each invocation.
Python performs preparation and plotting only.
