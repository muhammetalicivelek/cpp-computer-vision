#include "../include/MathCore.hpp"
#include <cmath>
#include <iostream>

namespace {
// Sayısal kararlılık için Hartley İzotropik Nokta Normalizasyonu (ortalama=0, ort. uzaklık=sqrt(2))
cv::Mat computeNormalizationTransform2D(const std::vector<cv::Point2d>& pts,
                                        std::vector<cv::Point2d>& normPts) {
    double cx = 0.0, cy = 0.0;
    for (const auto& p : pts) {
        cx += p.x;
        cy += p.y;
    }
    cx /= static_cast<double>(pts.size());
    cy /= static_cast<double>(pts.size());

    double meanDist = 0.0;
    for (const auto& p : pts) {
        meanDist += std::hypot(p.x - cx, p.y - cy);
    }
    meanDist /= static_cast<double>(pts.size());

    double scale = (meanDist > 1e-12) ? (std::sqrt(2.0) / meanDist) : 1.0;

    normPts.resize(pts.size());
    for (size_t i = 0; i < pts.size(); ++i) {
        normPts[i].x = scale * (pts[i].x - cx);
        normPts[i].y = scale * (pts[i].y - cy);
    }

    cv::Mat T = (cv::Mat_<double>(3, 3) <<
        scale, 0.0,   -scale * cx,
        0.0,   scale, -scale * cy,
        0.0,   0.0,    1.0);
    return T;
}
} // namespace

// 1. Adım: Z=0 düzlemi için 9 bilinmeyenli Homografi A matrisini inşa ediyoruz
cv::Mat MathCore::buildDesignMatrixA(const std::vector<cv::Point3f>& worldPoints,
                                     const std::vector<cv::Point2f>& imagePoints) {
    int n = static_cast<int>(worldPoints.size());
    cv::Mat A = cv::Mat::zeros(2 * n, 9, CV_64F);

    for (int i = 0; i < n; i++) {
        double X = worldPoints[i].x;
        double Y = worldPoints[i].y;
        double u = imagePoints[i].x;
        double v = imagePoints[i].y;

        // i. noktanın X ekseni denklemi
        A.at<double>(2 * i, 0) = X;
        A.at<double>(2 * i, 1) = Y;
        A.at<double>(2 * i, 2) = 1.0;
        A.at<double>(2 * i, 6) = -u * X;
        A.at<double>(2 * i, 7) = -u * Y;
        A.at<double>(2 * i, 8) = -u;

        // i. noktanın Y ekseni denklemi
        A.at<double>(2 * i + 1, 3) = X;
        A.at<double>(2 * i + 1, 4) = Y;
        A.at<double>(2 * i + 1, 5) = 1.0;
        A.at<double>(2 * i + 1, 6) = -v * X;
        A.at<double>(2 * i + 1, 7) = -v * Y;
        A.at<double>(2 * i + 1, 8) = -v;
    }
    return A;
}

// 2. Adım: SVD ile A*h = 0 denklemini çözüyoruz ve 3x4 P matrisine dönüştürüyoruz
cv::Mat MathCore::solveKalibrasyonSVD(const cv::Mat& A) {
    cv::SVD svd(A, cv::SVD::FULL_UV);
    cv::Mat p = svd.vt.row(svd.vt.rows - 1);
    cv::Mat H = p.reshape(1, 3).clone();

    cv::Mat P = cv::Mat::zeros(3, 4, CV_64F);
    H.col(0).copyTo(P.col(0));
    H.col(1).copyTo(P.col(1));
    H.col(2).copyTo(P.col(3));

    return P;
}

// Geliştirilmiş Kalibrasyon: Hartley Normalizasyonlu DLT + Zhang Düzlemsel K/R Ayrıştırması ile Tam 3x4 P Matrisi
cv::Mat MathCore::calibratePlanarCamera(const std::vector<cv::Point3f>& worldPoints,
                                        const std::vector<cv::Point2f>& imagePoints,
                                        cv::Size imageSize) {
    size_t n = worldPoints.size();
    std::vector<cv::Point2d> w2d(n), i2d(n), wNorm, iNorm;
    for (size_t i = 0; i < n; ++i) {
        w2d[i] = cv::Point2d(worldPoints[i].x, worldPoints[i].y);
        i2d[i] = cv::Point2d(imagePoints[i].x, imagePoints[i].y);
    }

    cv::Mat Tw = computeNormalizationTransform2D(w2d, wNorm);
    cv::Mat Ti = computeNormalizationTransform2D(i2d, iNorm);

    std::vector<cv::Point3f> wNorm3f(n);
    std::vector<cv::Point2f> iNorm2f(n);
    for (size_t i = 0; i < n; ++i) {
        wNorm3f[i] = cv::Point3f(static_cast<float>(wNorm[i].x), static_cast<float>(wNorm[i].y), 0.0f);
        iNorm2f[i] = cv::Point2f(static_cast<float>(iNorm[i].x), static_cast<float>(iNorm[i].y));
    }

    cv::Mat Anorm = buildDesignMatrixA(wNorm3f, iNorm2f);
    cv::SVD svd(Anorm, cv::SVD::FULL_UV);
    cv::Mat Htilde = svd.vt.row(svd.vt.rows - 1).reshape(1, 3).clone();

    // De-normalizasyon: H = Ti^{-1} * Htilde * Tw
    cv::Mat H = Ti.inv() * Htilde * Tw;

    // Görüntü merkezi (cx, cy) ve diklik kısıtından odak uzaklığı (f) kestirimi (Zhang yöntemi)
    double cx = imageSize.width * 0.5;
    double cy = imageSize.height * 0.5;
    cv::Mat Tc = (cv::Mat_<double>(3, 3) << 1.0, 0.0, -cx, 0.0, 1.0, -cy, 0.0, 0.0, 1.0);
    cv::Mat Hc = Tc * H;

    double h1x = Hc.at<double>(0, 0), h1y = Hc.at<double>(1, 0), h1z = Hc.at<double>(2, 0);
    double h2x = Hc.at<double>(0, 1), h2y = Hc.at<double>(1, 1), h2z = Hc.at<double>(2, 1);

    double denom = h1z * h2z;
    double f = 1.1 * std::max(imageSize.width, imageSize.height);
    if (std::abs(denom) > 1e-10) {
        double f2 = -(h1x * h2x + h1y * h2y) / denom;
        if (f2 > 100.0 && f2 < 1e9) {
            f = std::sqrt(f2);
        }
    }

    cv::Mat K = (cv::Mat_<double>(3, 3) << f, 0.0, cx, 0.0, f, cy, 0.0, 0.0, 1.0);
    cv::Mat Kinv = K.inv();

    cv::Mat r1_raw = Kinv * H.col(0);
    cv::Mat r2_raw = Kinv * H.col(1);
    cv::Mat t_raw  = Kinv * H.col(2);

    double scale = 2.0 / (cv::norm(r1_raw) + cv::norm(r2_raw));
    if (t_raw.at<double>(2, 0) * scale < 0.0) {
        scale = -scale; // Kamera önündeki düzlem için tz > 0 olmalı
    }

    cv::Vec3d r1(r1_raw.at<double>(0) * scale, r1_raw.at<double>(1) * scale, r1_raw.at<double>(2) * scale);
    cv::Vec3d r2(r2_raw.at<double>(0) * scale, r2_raw.at<double>(1) * scale, r2_raw.at<double>(2) * scale);
    cv::Vec3d r3 = r1.cross(r2);

    cv::Mat r3_mat = (cv::Mat_<double>(3, 1) << r3[0], r3[1], r3[2]);
    cv::Mat p3 = K * r3_mat;

    // Z=0 üzerinde tam Homografi doğruluğunu korurken 3. sütuna (Z ekseni) gerçek K*r3 yerleştirilir
    cv::Mat P = cv::Mat::zeros(3, 4, CV_64F);
    cv::Mat Hs = H * scale;
    Hs.col(0).copyTo(P.col(0));
    Hs.col(1).copyTo(P.col(1));
    p3.copyTo(P.col(2));
    Hs.col(2).copyTo(P.col(3));

    return P;
}

double MathCore::computeReprojectionError(const std::vector<cv::Point3f>& worldPoints,
                                          const std::vector<cv::Point2f>& imagePoints,
                                          const cv::Mat& P) {
    if (worldPoints.empty() || worldPoints.size() != imagePoints.size()) return -1.0;

    double totalErr = 0.0;
    for (size_t i = 0; i < worldPoints.size(); ++i) {
        cv::Mat X = (cv::Mat_<double>(4, 1) << worldPoints[i].x, worldPoints[i].y, worldPoints[i].z, 1.0);
        cv::Mat uvw = P * X;
        double w = uvw.at<double>(2, 0);
        if (std::abs(w) < 1e-12) continue;
        double u = uvw.at<double>(0, 0) / w;
        double v = uvw.at<double>(1, 0) / w;
        totalErr += std::hypot(u - imagePoints[i].x, v - imagePoints[i].y);
    }
    return totalErr / static_cast<double>(worldPoints.size());
}

// 3. Adım: Tek kamera ile Z=0 kabul ederek gerçek dünya mesafesi (X, Y) bulma
cv::Point2f MathCore::pixelToWorldZ0(const cv::Point2f& pixel, const cv::Mat& P) {
    double u = pixel.x;
    double v = pixel.y;

    cv::Mat A = cv::Mat::zeros(2, 2, CV_64F);
    cv::Mat B = cv::Mat::zeros(2, 1, CV_64F);

    A.at<double>(0, 0) = u * P.at<double>(2, 0) - P.at<double>(0, 0);
    A.at<double>(0, 1) = u * P.at<double>(2, 1) - P.at<double>(0, 1);
    A.at<double>(1, 0) = v * P.at<double>(2, 0) - P.at<double>(1, 0);
    A.at<double>(1, 1) = v * P.at<double>(2, 1) - P.at<double>(1, 1);

    B.at<double>(0, 0) = P.at<double>(0, 3) - u * P.at<double>(2, 3);
    B.at<double>(1, 0) = P.at<double>(1, 3) - v * P.at<double>(2, 3);

    cv::Mat X;
    cv::solve(A, B, X, cv::DECOMP_SVD);
    return cv::Point2f(static_cast<float>(X.at<double>(0, 0)),
                       static_cast<float>(X.at<double>(1, 0)));
}

// 4. Adım: Stereo (Çift) kamera üçgenleme (Triangulation) ile 3B Konum Bulma
cv::Point3f MathCore::triangulateStereo(const cv::Point2f& p1, const cv::Point2f& p2,
                                        const cv::Mat& P1, const cv::Mat& P2) {
    cv::Mat A = cv::Mat::zeros(4, 3, CV_64F);
    cv::Mat B = cv::Mat::zeros(4, 1, CV_64F);

    double u1 = p1.x, v1 = p1.y;
    double u2 = p2.x, v2 = p2.y;

    // Kamera 1 Denklemleri
    A.at<double>(0, 0) = u1 * P1.at<double>(2, 0) - P1.at<double>(0, 0);
    A.at<double>(0, 1) = u1 * P1.at<double>(2, 1) - P1.at<double>(0, 1);
    A.at<double>(0, 2) = u1 * P1.at<double>(2, 2) - P1.at<double>(0, 2);
    B.at<double>(0, 0) = P1.at<double>(0, 3) - u1 * P1.at<double>(2, 3);

    A.at<double>(1, 0) = v1 * P1.at<double>(2, 0) - P1.at<double>(1, 0);
    A.at<double>(1, 1) = v1 * P1.at<double>(2, 1) - P1.at<double>(1, 1);
    A.at<double>(1, 2) = v1 * P1.at<double>(2, 2) - P1.at<double>(1, 2);
    B.at<double>(1, 0) = P1.at<double>(1, 3) - v1 * P1.at<double>(2, 3);

    // Kamera 2 Denklemleri
    A.at<double>(2, 0) = u2 * P2.at<double>(2, 0) - P2.at<double>(0, 0);
    A.at<double>(2, 1) = u2 * P2.at<double>(2, 1) - P2.at<double>(0, 1);
    A.at<double>(2, 2) = u2 * P2.at<double>(2, 2) - P2.at<double>(0, 2);
    B.at<double>(2, 0) = P2.at<double>(0, 3) - u2 * P2.at<double>(2, 3);

    A.at<double>(3, 0) = v2 * P2.at<double>(2, 0) - P2.at<double>(1, 0);
    A.at<double>(3, 1) = v2 * P2.at<double>(2, 1) - P2.at<double>(1, 1);
    A.at<double>(3, 2) = v2 * P2.at<double>(2, 2) - P2.at<double>(1, 2);
    B.at<double>(3, 0) = P2.at<double>(1, 3) - v2 * P2.at<double>(2, 3);

    cv::Mat X_result;
    cv::solve(A, B, X_result, cv::DECOMP_SVD);

    return cv::Point3f(static_cast<float>(X_result.at<double>(0, 0)),
                       static_cast<float>(X_result.at<double>(1, 0)),
                       static_cast<float>(X_result.at<double>(2, 0)));
}
