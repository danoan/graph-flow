#include <opencv2/imgcodecs.hpp>
#include <stdexcept>

// The module Shapes refers to cv::imread to load a shape from a file, which the
// binding does not offer. This definition avoids linking opencv_imgcodecs.
namespace cv {
Mat imread(const String&, int) {
  throw std::runtime_error("The Python binding does not read image files.");
}
}  // namespace cv
