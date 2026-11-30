#include "../include/DataHandler.hpp"
#include <iostream>

struct MouseCallbackData {
    std::vector<cv::Point2f> points;
    cv::Mat imgCopy;
    int maxPoints;
};

static void onMouse(int event, int x, int y, int, void* userdata) {
    if (event != cv::EVENT_LBUTTONDOWN) return;

    auto* data = static_cast<MouseCallbackData*>(userdata);
    if (static_cast<int>(data->points.size()) < data->maxPoints) {
        data->points.emplace_back(static_cast<float>(x), static_cast<float>(y));
        std::cout << "-> Nokta secildi: (" << x << ", " << y << ")" << std::endl;

        cv::circle(data->imgCopy, cv::Point(x, y), 5, cv::Scalar(0, 0, 255), -1);
        cv::imshow("Nokta Secimi", data->imgCopy);
    }
}

cv::Mat DataHandler::loadImageRobust(const std::string& filename) {
    const std::vector<std::string> candidates = {
        "../data/" + filename,
        "data/" + filename,
        filename
    };
    for (const auto& path : candidates) {
        cv::Mat img = cv::imread(path);
        if (!img.empty()) return img;
    }
    return cv::Mat();
}

std::vector<cv::Point3f> DataHandler::createWorldPoints(cv::Size boardSize, float squareSize) {
    std::vector<cv::Point3f> worldPoints;
    worldPoints.reserve(static_cast<size_t>(boardSize.width * boardSize.height));
    for (int i = 0; i < boardSize.height; i++) {
        for (int j = 0; j < boardSize.width; j++) {
            worldPoints.emplace_back(j * squareSize, i * squareSize, 0.0f);
        }
    }
    return worldPoints;
}

std::vector<cv::Point2f> DataHandler::getImagePoints(const cv::Mat& img, cv::Size boardSize) {
    std::vector<cv::Point2f> corners;
    cv::Mat gray;
    cv::cvtColor(img, gray, cv::COLOR_BGR2GRAY);

    bool found = cv::findChessboardCorners(
        gray, boardSize, corners,
        cv::CALIB_CB_ADAPTIVE_THRESH | cv::CALIB_CB_NORMALIZE_IMAGE
    );

    if (found) {
        cv::cornerSubPix(
            gray, corners, cv::Size(11, 11), cv::Size(-1, -1),
            cv::TermCriteria(cv::TermCriteria::EPS + cv::TermCriteria::MAX_ITER, 30, 0.001)
        );
        std::cout << "Dama tahtasi koseleri basariyla bulundu! Toplam: " << corners.size() << std::endl;
    } else {
        std::cerr << "HATA: Dama tahtasi koseleri bulunamadi!" << std::endl;
    }

    return corners;
}

std::vector<cv::Point2f> DataHandler::getPointsFromMouseClick(const cv::Mat& img, int numPoints) {
    MouseCallbackData data;
    data.imgCopy = img.clone();
    data.maxPoints = numPoints;

    std::cout << "Lutfen gorsel uzerinde " << numPoints << " adet noktaya sol tiklayin (Cikis: ESC)..." << std::endl;

    cv::namedWindow("Nokta Secimi", cv::WINDOW_NORMAL);
    cv::setMouseCallback("Nokta Secimi", onMouse, &data);
    cv::imshow("Nokta Secimi", data.imgCopy);

    while (static_cast<int>(data.points.size()) < numPoints) {
        if (cv::waitKey(20) == 27) break;
    }

    std::cout << "Nokta secimi tamamlandi. Pencere kapatiliyor." << std::endl;
    cv::destroyWindow("Nokta Secimi");
    return data.points;
}
