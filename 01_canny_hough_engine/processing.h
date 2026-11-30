#ifndef PROCESSING_H
#define PROCESSING_H

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "matrix.h"

#define PI 3.14159265358979323846f

Matris rgb_to_gray(Matris rgb) {
    Matris gray = create_matrix(rgb.w, rgb.h, 1);

    for (int y = 0; y < rgb.h; y++) {
        for (int x = 0; x < rgb.w; x++) {
            float r = AT(rgb, x, y, 0);
            float g = AT(rgb, x, y, 1);
            float b = AT(rgb, x, y, 2);
            AT(gray, x, y, 0) = 0.299f * r + 0.587f * g + 0.114f * b;
        }
    }

    printf("  Girdi  : %d x %d x 3 (RGB)\n", rgb.w, rgb.h);
    printf("  Cikti  : %d x %d x 1 (Gri)\n", gray.w, gray.h);

    return gray;
}

// --- Gaussian kernel oluştur ---
// kernel_boyut tek sayı olmalı (3, 5, 7, ...)
float* gaussian_kernel_olustur(int boyut, float sigma) {
    float* kernel = (float*)calloc(boyut * boyut, sizeof(float));
    int    merkez = boyut / 2;
    float  toplam = 0.0f;

    for (int y = 0; y < boyut; y++) {
        for (int x = 0; x < boyut; x++) {
            int   dx    = x - merkez;
            int   dy    = y - merkez;
            float deger = expf(-(dx * dx + dy * dy) / (2.0f * sigma * sigma));
            kernel[y * boyut + x] = deger;
            toplam += deger;
        }
    }

    // Normalize et -> toplamı 1 olsun
    for (int i = 0; i < boyut * boyut; i++) {
        kernel[i] /= toplam;
    }

    return kernel;
}

Matris smoothing(Matris gray, float sigma) {
    // Kernel boyutunu sigma'dan hesapla
    int boyut = (int)(6.0f * sigma + 1.0f);
    if (boyut % 2 == 0) boyut++; // tek sayı olmalı
    if (boyut < 3)      boyut = 3;

    float* kernel = gaussian_kernel_olustur(boyut, sigma);
    int    merkez = boyut / 2;

    Matris smooth = create_matrix(gray.w, gray.h, 1);

    // --- Konvolüsyon ---
    for (int y = 0; y < gray.h; y++) {
        for (int x = 0; x < gray.w; x++) {
            float toplam = 0.0f;

            for (int ky = 0; ky < boyut; ky++) {
                for (int kx = 0; kx < boyut; kx++) {
                    int px = x + kx - merkez;
                    int py = y + ky - merkez;

                    // Sınır dışı pikseller için kenar uzatma (clamp-to-edge) kullan
                    float piksel = get_pixel_clamped(gray, px, py, 0);
                    toplam += piksel * kernel[ky * boyut + kx];
                }
            }

            AT(smooth, x, y, 0) = toplam;
        }
    }

    free(kernel);

    printf("  Sigma  : %.1f  |  Kernel : %dx%d\n", sigma, boyut, boyut);
    printf("  Girdi  : %d x %d (Gri)\n", gray.w, gray.h);
    printf("  Cikti  : %d x %d (Smooth)\n", smooth.w, smooth.h);

    return smooth;
}

Matris gradient(Matris smooth, float** angles) {
    int w = smooth.w;
    int h = smooth.h;

    Matris magnitude = create_matrix(w, h, 1);
    *angles = (float*)calloc(w * h, sizeof(float));

    // Sobel maskeleri
    float Gx_mask[3][3] = {
        {-1, 0, +1},
        {-2, 0, +2},
        {-1, 0, +1}
    };
    float Gy_mask[3][3] = {
        {-1, -2, -1},
        { 0,  0,  0},
        {+1, +2, +1}
    };

    float max_mag = 0.0f;

    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            float Gx = 0.0f;
            float Gy = 0.0f;

            // 3x3 komşuluk üzerinde konvolüsyon
            for (int ky = 0; ky < 3; ky++) {
                for (int kx = 0; kx < 3; kx++) {
                    int px = x + kx - 1;
                    int py = y + ky - 1;
                    float piksel = get_pixel_clamped(smooth, px, py, 0);
                    Gx += piksel * Gx_mask[ky][kx];
                    Gy += piksel * Gy_mask[ky][kx];
                }
            }

            float mag = sqrtf(Gx * Gx + Gy * Gy);
            AT(magnitude, x, y, 0) = mag;
            (*angles)[y * w + x]   = atan2f(Gy, Gx); // radyan cinsinden

            if (mag > max_mag) max_mag = mag;
        }
    }

    printf("  Girdi      : %d x %d (Smooth)\n", w, h);
    printf("  Max Mag.   : %.2f\n", max_mag);
    printf("  Cikti      : %d x %d (Magnitude + Acilar)\n", w, h);
    return magnitude;
}

Matris non_max_suppress(Matris magnitude, float* angles) {
    int w = magnitude.w;
    int h = magnitude.h;

    Matris thin = create_matrix(w, h, 1);

    for (int y = 1; y < h - 1; y++) {
        for (int x = 1; x < w - 1; x++) {
            float mag   = AT(magnitude, x, y, 0);
            float angle = angles[y * w + x];

            // Açıyı 0-180 arasına getir
            if (angle < 0) angle += PI;

            float komsu1 = 0.0f;
            float komsu2 = 0.0f;

            if (angle < PI / 8 || angle >= 7 * PI / 8) {
                // Yatay gradyan -> sol ve sağ komşu
                komsu1 = AT(magnitude, x - 1, y, 0);
                komsu2 = AT(magnitude, x + 1, y, 0);
            } else if (angle < 3 * PI / 8) {
                // +45 derece ekran koordinatı (+x, +y) -> sağ-alt ve sol-üst
                komsu1 = AT(magnitude, x + 1, y + 1, 0);
                komsu2 = AT(magnitude, x - 1, y - 1, 0);
            } else if (angle < 5 * PI / 8) {
                // Dikey gradyan -> üst ve alt
                komsu1 = AT(magnitude, x, y - 1, 0);
                komsu2 = AT(magnitude, x, y + 1, 0);
            } else {
                // +135 derece ekran koordinatı (-x, +y) -> sol-alt ve sağ-üst
                komsu1 = AT(magnitude, x - 1, y + 1, 0);
                komsu2 = AT(magnitude, x + 1, y - 1, 0);
            }

            // Yerel maksimum mu?
            if (mag >= komsu1 && mag >= komsu2) {
                AT(thin, x, y, 0) = mag; // tut
            } else {
                AT(thin, x, y, 0) = 0.0f; // sıfırla
            }
        }
    }

    printf("  Girdi  : %d x %d (Magnitude + Acilar)\n", w, h);
    printf("  Cikti  : %d x %d (Ince Kenarlar)\n", w, h);
    return thin;
}

// Bir zayıf kenar pikselinin 8 komşusunda güçlü kenar var mı?
int guclu_komsu_var_mi(Matris binary, int x, int y) {
    for (int dy = -1; dy <= 1; dy++) {
        for (int dx = -1; dx <= 1; dx++) {
            if (dx == 0 && dy == 0) continue;
            if (get_pixel(binary, x + dx, y + dy, 0) == 255.0f) {
                return 1; // güçlü komşu bulundu
            }
        }
    }
    return 0;
}

Matris hysteresis(Matris thin, float high, float low) {
    int w = thin.w;
    int h = thin.h;

    Matris binary = create_matrix(w, h, 1);

    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            float deger = AT(thin, x, y, 0);
            if      (deger >= high) AT(binary, x, y, 0) = 255.0f;
            else if (deger >= low)  AT(binary, x, y, 0) = 128.0f;
            else                    AT(binary, x, y, 0) = 0.0f;
        }
    }

    // --- 2. Geçiş: Zayıf kenarların bağlantısını kontrol et ---
    int degisim = 1;
    while (degisim) {
        degisim = 0;
        for (int y = 1; y < h - 1; y++) {
            for (int x = 1; x < w - 1; x++) {
                if (AT(binary, x, y, 0) == 128.0f) {
                    if (guclu_komsu_var_mi(binary, x, y)) {
                        AT(binary, x, y, 0) = 255.0f; // güçlü kenara bağlı -> kenar
                        degisim = 1;
                    }
                }
            }
        }
    }

    int kenar_sayisi = 0;
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            if (AT(binary, x, y, 0) == 128.0f) {
                AT(binary, x, y, 0) = 0.0f; // bağlantısız zayıf kenar -> sil
            }
            if (AT(binary, x, y, 0) == 255.0f) kenar_sayisi++;
        }
    }

    printf("  High Esik      : %.1f\n", high);
    printf("  Low Esik       : %.1f\n", low);
    printf("  Kenar Pikseli  : %d\n", kenar_sayisi);
    printf("  Girdi  : %d x %d (Ince Kenarlar)\n", w, h);
    printf("  Cikti  : %d x %d (Binary Edge Image)\n", w, h);
    return binary;
}

#endif // PROCESSING_H
