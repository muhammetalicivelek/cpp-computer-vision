# C/C++ Bilgisayarlı Görü ve Görüntü İşleme Çekirdek Kütüphaneleri

Temel görüntü işleme ve çoklu bakış geometrisi algoritmalarının C/C++17 ile matematiksel ve ikili (binary) düzeyde gerçeklemelerini içeren iki modüllü mühendislik deposu.

## Modüller

### 1. [`01_canny_hough_engine/`](./01_canny_hough_engine) — Harici Kütüphanesiz C/C++ Görüntü İşleme Motoru ve Tkinter Kontrol Paneli
- `#pragma pack(1)` 24-bit BMP ikili okuyucu/yazıcı ve dinamik kayan noktalı matris bellek yönetimi
- Gaussian konvolüsyon, Sobel gradyan ($G_x, G_y, \theta$), ekran koordinatı Non-Maximum Suppression ve Histerezis eşikleme (Canny)
- Kutupsal $(\rho, \theta)$ Hough Doğru ve gradyan yönü destekli Hough Çember dönüşümleri
- $5\times 5$ kenar maskeli Bresenham çizim katmanı ve tüm ara adımları görselleştiren Python `Tkinter` kontrol paneli

### 2. [`02_stereo_camera_calibration/`](./02_stereo_camera_calibration) — SVD Kamera Kalibrasyonu ve Stereo 3B Triangülasyon
- Hartley izotropik nokta normalizasyonlu Doğrudan Doğrusal Dönüşüm (DLT) ve SVD ile düzlemsel homografi çözümü
- Zhang düzlemsel diklik kısıtıyla tam $3\times 4$ projeksiyon matrisi ($P_1, P_2$) kestirimi ve piksel cinsinden geri-yansıtma hatası (*Reprojection Error*) hesabı
- Tek kamera düzlemsel metrik mesafe ölçümü (mm) ve çift kamera doğrusal SVD üçgenleme (*Stereo 3D Triangulation*)
