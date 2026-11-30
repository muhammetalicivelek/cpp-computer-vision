# Harici Kütüphanesiz C/C++ Görüntü İşleme Motoru ve Tkinter Kontrol Paneli

OpenCV gibi harici görüntü işleme kütüphaneleri kullanılmadan sıfırdan **C/C++** ile geliştirilmiş 9 aşamalı kenar ve şekil (doğru/çember) tespit motoru ve aşamaları görselleştiren **Python Tkinter** arayüzü.

## İşlem Hattı (Pipeline)

1. **24-Bit BMP Okuma/Yazma (`bmp_io.h`):** `#pragma pack(1)` ikili başlık yapıları ve 4-bayt satır hizalama (padding) yönetimi.
2. **RGB -> Gri Seviye Dönüşümü (`processing.h`):** Luminance ağırlıklı dönüşüm.
3. **Gaussian Yumuşatma (`processing.h`):** Dinamik $\sigma$ tabanlı konvolüsyon çekirdeği üretimi.
4. **Sobel Gradyan Hesabı (`processing.h`):** $G_x, G_y$ büyüklük ve yönelim ($\theta$) matrislerinin çıkarımı.
5. **Non-Maximum Suppression (`processing.h`):** Gradyan yönüne göre yerel maksimum olmayan kenarların inceltilmesi.
6. **Histerezis Eşikleme (`processing.h`):** Çift eşikli bağlantılı bileşen takibiyle ikili (binary) Canny kenar haritası üretimi.
7. **Hough Doğru & Çember Dönüşümü (`hough.h`):** Kutupsal $(\rho, \theta)$ oylama uzayı ve gradyan yönü destekli çember merkezi tespiti.
8. **Bresenham Çizim Katmanı (`draw.h`):** $5\times 5$ kenar maskeli Bresenham doğru ve orta-nokta çember çizim algoritmaları.
9. **Görsel Kontrol Paneli (`arayuz.py`):** C++ motorunu alt süreç olarak çalıştırıp ara katman çıktılarını ve sayısal konsol verilerini gösteren arayüz.

## Derleme ve Çalıştırma

```bash
mkdir -p images output
g++ main.cpp -o pipeline -lm
python3 arayuz.py
```
