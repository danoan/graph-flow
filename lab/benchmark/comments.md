# Benchmark comments

<img alt="Last benchmark" src="https://github.com/danoan/graph-flow/blob/master/lab/benchmark/last-benchmark.png" width="400" /><img alt="Last benchmark" src="https://github.com/danoan/graph-flow/blob/master/lab/benchmark/last-benchmark-contour-correction.png" width="400" />

## v0.2.9
Faster in both applications, because the weights of the flow graph are evaluated only once and the data term is cheaper to compute. Compared with v0.2.8, contour-correction is 1.6 to 1.7 times faster. Shape-evolution is 1.4 to 1.5 times faster, but only about 1.2 times for the smallest grid step (h=0.125), where the measurements are also the noisiest.

The execution times of the previous benchmarks were read incorrectly (2.9s was read as 2.29s, and 80ms as 0.8s), so all versions were measured again on the same machine for the two plots above. Each bar is the median of 5 runs, with the versions alternating. The comments below were written with the previous measurements. The new ones differ in the following:

* v0.2.8: there is no measurable regression for shape-evolution, and the improvement for contour-correction is small.
* v0.2.5: contour-correction became 1.2 to 1.5 times faster.
* v0.2.3: the reduction is about 10% at most.
* v0.2.1: contour-correction became 1.2 to 1.3 times slower.

## v0.2.8
Slightly regression in running time for shape-evolution. Investigate if changes in the graph construction is the culprit. On the other hand, we had a slightly improve in running time for contour-correction.

## v0.2.7
There is a nitid decrease in the execution time for the shape evolution application. That is due to the use of the faster `extractAll2DSCellContoursFromMask` implementation.

## v0.2.6
No significant change in execution time for this version.

## v0.2.5
There is a nitid increase in the execution time for the shape evolution application. That is due to the use of the more general contour detection function `extractAll2DSCellContours`.

Previously, we used a function that assumed that the genus of the shape was zero.

An issue was opened in order to track the contour points between iterations and avoid the call to `extractAll2DSCellContours` every time.

## v0.2.4
No significant change in execution time for this version.

## v0.2.3
The remove of BTools dependency resulted in an important reduction in execution time.

## v0.2.2
No significant change in execution time for this version.

## v0.2.1
No significant change in execution time for this version.
