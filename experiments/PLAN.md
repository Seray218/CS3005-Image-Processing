# Before measurement | 65a00ae

Use only the uploaded portre (smooth), building (boundaries) and tree (texture)
JPEGs. Apply EXIF orientation, center the largest square crop, convert to L
and Lanczos resize to 256 x 256. Write plain P2 with maximum 255.

For image index i = 0,1,2 in that order and density percentage p = 5,10,20,
use seed 300500 + 100*i + p. Generate one noisy image per pair. Compare
mean 3, mean 5, median 3 and median 5 on that same buffer in that order.
Record noisy baselines and clean-reference MSE and PSNR over all pixels.
Time five individual calls per configuration with metrics_now and metrics_elapsed,
including output allocation, excluding cleanup, I/O, noise and metrics. Report
the third sorted time in milliseconds. Use one realization per pair, so timing
repeats measure runtime variability only. No statistical generalization.

Hypotheses: median should reject impulses better than mean. Larger windows
should help smooth areas at high density but may erase tree texture. Median
5 should cost most due to sorting. Higher density should usually reduce PSNR.
For clean building, run Canny (5, sigma 1.2) with (10,30), (20,50), (40,80).
Expect fewer retained pixels at higher thresholds and loss of weak detail.
Count nonzero pixels without interpreting them as ground-truth accuracy.
