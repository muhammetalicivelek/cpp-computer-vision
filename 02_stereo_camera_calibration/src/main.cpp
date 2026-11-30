#include <cmath>
#include <cstring>
#include <iostream>
#include "../include/DataHandler.hpp"
#include "../include/MathCore.hpp"

int main(int argc, char* argv[]) {
    bool autoTestMode = (argc >= 2 && std::strcmp(argv[1], "--test") == 0);

    std::cout << "=== BIL3012 - Odev 2.1: Kamera Kalibrasyonu ve Stereo Olcum ===" << std::endl;
    std::cout << "Sistem single-threaded modda baslatiliyor...\n" << std::endl;

    // --- 1. KAMERA KALİBRASYONU ---
    cv::Mat img1 = DataHandler::loadImageRobust("dama_tahtasi_1.jpeg");
    if (img1.empty()) {
        std::cerr << "HATA: data/dama_tahtasi_1.jpeg bulunamadi!" << std::endl;
        return -1;
    }

    cv::Size boardSize(7, 7);
    float squareSize = 31.0f;

    auto worldPoints = DataHandler::createWorldPoints(boardSize, squareSize);
    auto imagePoints1 = DataHandler::getImagePoints(img1, boardSize);

    if (imagePoints1.empty()) return -1;

    cv::Mat P1 = MathCore::calibratePlanarCamera(worldPoints, imagePoints1, img1.size());
    double reproj1 = MathCore::computeReprojectionError(worldPoints, imagePoints1, P1);

    std::cout << "\n[BASARILI] Kamera 1 Projeksiyon Matrisi (P1):\n" << P1 << std::endl;
    std::cout << "-> Kamera 1 Ortalama Geri-Yansitma Hatasi (Reprojection Error): " << reproj1 << " px\n" << std::endl;

    // --- 2. GERÇEK DÜNYA MESAFE ÖLÇÜMÜ ---
    std::vector<cv::Point2f> selectedPoints;
    if (autoTestMode) {
        // Otomatik doğrulama modunda tahtanın ilk satırındaki 1. ve 7. iç köşeyi (beklenen mesafe = 6 * 31 = 186 mm) seçer
        selectedPoints = {imagePoints1[0], imagePoints1[6]};
        std::cout << "[OTOMATIK TEST] Kose[0] ve Kose[6] secildi (Beklenen gercek mesafe: "
                  << 6.0f * squareSize << " mm)" << std::endl;
    } else {
        selectedPoints = DataHandler::getPointsFromMouseClick(img1, 2);
    }

    if (selectedPoints.size() == 2) {
        cv::Point2f w1 = MathCore::pixelToWorldZ0(selectedPoints[0], P1);
        cv::Point2f w2 = MathCore::pixelToWorldZ0(selectedPoints[1], P1);

        double dist = std::hypot(w2.x - w1.x, w2.y - w1.y);

        std::cout << "-> 1. Nokta Gercek Konum: X=" << w1.x << ", Y=" << w1.y << std::endl;
        std::cout << "-> 2. Nokta Gercek Konum: X=" << w2.x << ", Y=" << w2.y << std::endl;
        std::cout << "\n>>> Iki nokta arasi GERCEK MESAFE: " << dist << " mm <<<\n" << std::endl;
    }

    // --- 3. STEREO KAMERA 3B KONUM BULMA ---
    cv::Mat img2 = DataHandler::loadImageRobust("dama_tahtasi_2.jpeg");
    if (!img2.empty()) {
        std::cout << "--- Stereo Kamera (3B Triangulation) Testi Basliyor ---" << std::endl;
        auto imagePoints2 = DataHandler::getImagePoints(img2, boardSize);

        if (!imagePoints2.empty()) {
            cv::Mat P2 = MathCore::calibratePlanarCamera(worldPoints, imagePoints2, img2.size());
            double reproj2 = MathCore::computeReprojectionError(worldPoints, imagePoints2, P2);
            std::cout << "-> Kamera 2 Ortalama Geri-Yansitma Hatasi: " << reproj2 << " px" << std::endl;

            // Örnek test noktası: iç köşe #24 (merkez köşe -> X=93 mm, Y=93 mm, Z=0 mm)
            size_t testIdx = 24;
            cv::Point3f obj3D = MathCore::triangulateStereo(imagePoints1[testIdx], imagePoints2[testIdx], P1, P2);

            std::cout << "Stereo Hedefin Uzaydaki Konumu (Kose #24, Beklenen [93, 93, 0] mm): "
                      << "[X: " << obj3D.x << ", Y: " << obj3D.y << ", Z: " << obj3D.z << "]" << std::endl;
        }
    } else {
        std::cout << "Not: 2. kamera resmi (dama_tahtasi_2.jpeg) bulunamadigi icin stereo testi atlandi." << std::endl;
    }

    std::cout << "\nSistem basariyla sonlandi." << std::endl;
    return 0;
}
