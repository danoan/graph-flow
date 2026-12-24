#include "graph-flow/contour-correction/model/image/GMM.h"

namespace GraphFlow::ContourCorrection::Image {
using namespace cv;

GMM::GMM(const Mat& _model) : model(_model) {
  const int modelSize = 3 /*mean*/ + 9 /*covariance*/ + 1 /*component weight*/;
  if ((model.type() != CV_64FC1) || (model.rows != 1) ||
      (model.cols != modelSize * componentsCount))
    CV_Error(cv::Error::StsBadArg,
             "_model must have CV_64FC1 type, rows == 1 and cols == "
             "13*componentsCount");

  coefs = model.ptr<double>(0);
  mean = coefs + componentsCount;
  cov = mean + 3 * componentsCount;

  for (int ci = 0; ci < componentsCount; ci++) calcInverseCovAndDeterm(ci);
}

double GMM::operator()(const Vec3d color) const {
  double res = 0;
  for (int ci = 0; ci < componentsCount; ci++)
    res += coefs[ci] * (*this)(ci, color);
  return res;
}

double GMM::operator()(int ci, const Vec3d color) const {
  double res = 0;
  if (coefs[ci] > 0) {
    CV_Assert(covDeterms[ci] > std::numeric_limits<double>::epsilon());
    Vec3d diff = color;
    const double* m = mean + 3 * ci;
    diff[0] -= m[0];
    diff[1] -= m[1];
    diff[2] -= m[2];
    double mult = diff[0] * (diff[0] * inverseCovs[ci][0][0] +
                             diff[1] * inverseCovs[ci][1][0] +
                             diff[2] * inverseCovs[ci][2][0]) +
                  diff[1] * (diff[0] * inverseCovs[ci][0][1] +
                             diff[1] * inverseCovs[ci][1][1] +
                             diff[2] * inverseCovs[ci][2][1]) +
                  diff[2] * (diff[0] * inverseCovs[ci][0][2] +
                             diff[1] * inverseCovs[ci][1][2] +
                             diff[2] * inverseCovs[ci][2][2]);
    res = 1.0f / sqrt(covDeterms[ci]) * exp(-0.5f * mult);
  }
  return res;
}

void GMM::calcInverseCovAndDeterm(int ci) {
  if (coefs[ci] > 0) {
    const double* c = cov + 9 * ci;
    double dtrm = c[0] * (c[4] * c[8] - c[5] * c[7]) -
                  c[1] * (c[3] * c[8] - c[5] * c[6]) +
                  c[2] * (c[3] * c[7] - c[4] * c[6]);
    covDeterms[ci] = dtrm;

    CV_Assert(dtrm > std::numeric_limits<double>::epsilon());
    double inv_dtrm = 1.0 / dtrm;
    inverseCovs[ci][0][0] = (c[4] * c[8] - c[5] * c[7]) * inv_dtrm;
    inverseCovs[ci][1][0] = -(c[3] * c[8] - c[5] * c[6]) * inv_dtrm;
    inverseCovs[ci][2][0] = (c[3] * c[7] - c[4] * c[6]) * inv_dtrm;
    inverseCovs[ci][0][1] = -(c[1] * c[8] - c[2] * c[7]) * inv_dtrm;
    inverseCovs[ci][1][1] = (c[0] * c[8] - c[2] * c[6]) * inv_dtrm;
    inverseCovs[ci][2][1] = -(c[0] * c[7] - c[1] * c[6]) * inv_dtrm;
    inverseCovs[ci][0][2] = (c[1] * c[5] - c[2] * c[4]) * inv_dtrm;
    inverseCovs[ci][1][2] = -(c[0] * c[5] - c[2] * c[3]) * inv_dtrm;
    inverseCovs[ci][2][2] = (c[0] * c[4] - c[1] * c[3]) * inv_dtrm;
  }
}

}  // namespace GraphFlow::ContourCorrection::Image
