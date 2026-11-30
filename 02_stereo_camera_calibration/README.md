# Düzlemsel Kamera Kalibrasyonu (SVD Homografi) ve Stereo 3B Triangülasyon

**C++17** ve **OpenCV** kullanılarak doğrusal cebir katmanı (`MathCore`) sıfırdan gerçeklenmiş tekil/çift kamera kalibrasyonu, metrik mesafe ölçümü ve üç boyutlu stereo konumlandırma aracı.

## Mimari ve Matematiksel İyileştirmeler

1. **Hartley İzotropik Nokta Normalizasyonu (`MathCore::calibratePlanarCamera`):** Doğrudan Doğrusal Dönüşüm (DLT) matrisinin koşul sayısını iyileştirmek için dünya ve piksel koordinatları sıfır ortalama ve $\sqrt{2}$ ortalama uzaklığa ölçeklenerek SVD çözümü yapılır ($H = T_{\text{img}}^{-1} \tilde{H} T_{\text{world}}$).
2. **Tam $3\times 4$ Projeksiyon Matrisi Üretimi (Zhang Düzlemsel K/R Ayrıştırması):** Yalnızca $Z=0$ sütunlarını kopyalamak yerine diklik kısıtından odak uzaklığı ($f$) kestirilerek üçüncü sütun ($\mathbf{p}_3 = K(\mathbf{r}_1 \times \mathbf{r}_2)$) gerçek 3B uzay için doldurulur; böylece stereo üçgenleme $Z \neq 0$ noktalarında tekilliğe düşmeden çalışır.
3. **SVD Tabanlı Kararlı Çözücüler (`pixelToWorldZ0` & `triangulateStereo`):** Ters alma (`(A^T A)^{-1}`) yerine `cv::DECOMP_SVD` kullanılarak sayısal kararlılık korunur ve geri-yansıtma hatası (*Reprojection Error*) piksel cinsinden raporlanır.

## Derleme ve Çalıştırma

```bash
mkdir -p build && cd build
cmake ..
make -j4

# Etkileşimli fare tıklamalı mod:
./KameraKalibrasyonu

# Otomatik doğrulama testi modu:
./KameraKalibrasyonu --test
```
