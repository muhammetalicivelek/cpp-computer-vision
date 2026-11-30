#ifndef DATAHANDLER_HPP
#define DATAHANDLER_HPP

#include <opencv2/opencv.hpp>
#include <string>
#include <vector>

class DataHandler {
public:
    static cv::Mat loadImageRobust(const std::string& filename);
    static std::vector<cv::Point3f> createWorldPoints(cv::Size boardSize, float squareSize);
    static std::vector<cv::Point2f> getImagePoints(const cv::Mat& img, cv::Size boardSize);
    static std::vector<cv::Point2f> getPointsFromMouseClick(const cv::Mat& img, int numPoints);
};

#endif // DATAHANDLER_HPP
