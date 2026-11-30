#ifndef MATHCORE_HPP
#define MATHCORE_HPP

#include <opencv2/opencv.hpp>
#include <vector>

class MathCore {
public:
    static cv::Mat buildDesignMatrixA(const std::vector<cv::Point3f>& worldPoints,
                                      const std::vector<cv::Point2f>& imagePoints);
    static cv::Mat solveKalibrasyonSVD(const cv::Mat& A);

    // Hartley normalizasyonlu Homografi + Tam 3x4 (Z sütunu dolu) Projeksiyon Matrisi üretimi
    static cv::Mat calibratePlanarCamera(const std::vector<cv::Point3f>& worldPoints,
                                         const std::vector<cv::Point2f>& imagePoints,
                                         cv::Size imageSize);

    static double computeReprojectionError(const std::vector<cv::Point3f>& worldPoints,
                                           const std::vector<cv::Point2f>& imagePoints,
                                           const cv::Mat& P);

    static cv::Point2f pixelToWorldZ0(const cv::Point2f& pixel, const cv::Mat& P);
    static cv::Point3f triangulateStereo(const cv::Point2f& p1, const cv::Point2f& p2,
                                         const cv::Mat& P1, const cv::Mat& P2);
};

#endif // MATHCORE_HPP
