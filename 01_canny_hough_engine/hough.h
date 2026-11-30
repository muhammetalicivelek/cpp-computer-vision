#ifndef HOUGH_H
#define HOUGH_H

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "matrix.h"

#define PI 3.14159265358979323846f

struct HoughLine {
    float rho;    // orijine uzaklık (piksel)
    float theta;
    int   oy;
};

struct HoughCircle {
    int cx;
    int cy;
    int r;
    int oy;
};

HoughLine* hough_line(Matris binary, float esik_oran, int* bulunan) {
    int w = binary.w;
    int h = binary.h;

    // --- Accumulator boyutları ---
    float kosegen     = sqrtf((float)(w * w + h * h));
    int   rho_boyut   = (int)(2 * kosegen) + 1;
    int   theta_boyut = 180;

    // --- Accumulator oluştur ---
    int* acc = (int*)calloc(rho_boyut * theta_boyut, sizeof(int));
    if (!acc) {
        printf("[HATA] Accumulator icin bellek ayirilamadi!\n");
        exit(1);
    }

    // --- Theta tablosunu önceden hesapla ---
    float* cos_tablo = (float*)malloc(theta_boyut * sizeof(float));
    float* sin_tablo = (float*)malloc(theta_boyut * sizeof(float));
    for (int t = 0; t < theta_boyut; t++) {
        float theta  = (float)t * PI / 180.0f;
        cos_tablo[t] = cosf(theta);
        sin_tablo[t] = sinf(theta);
    }

    // --- Her kenar pikseli için oylama ---
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            if (AT(binary, x, y, 0) < 128.0f) continue;

            for (int t = 0; t < theta_boyut; t++) {
                float rho     = (float)x * cos_tablo[t] + (float)y * sin_tablo[t];
                int   rho_idx = (int)(rho + kosegen);
                if (rho_idx < 0 || rho_idx >= rho_boyut) continue;
                acc[rho_idx * theta_boyut + t]++;
            }
        }
    }

    // --- Accumulator'da max oyu bul ---
    int max_oy = 0;
    for (int i = 0; i < rho_boyut * theta_boyut; i++) {
        if (acc[i] > max_oy) max_oy = acc[i];
    }

    // --- Otomatik eşik ---
    int esik = (int)(max_oy * esik_oran);
    printf("  Max oy         : %d\n", max_oy);
    printf("  Esik (%.0f%%)   : %d\n", esik_oran * 100.0f, esik);

    // --- Eşiğin üzerindeki tüm tepe noktalarını bul ---
    int        max_cizgi = 1000;
    HoughLine* sonuclar  = (HoughLine*)calloc(max_cizgi, sizeof(HoughLine));
    int        bulundu   = 0;
    int        pencere   = 15;

    while (bulundu < max_cizgi) {
        int max_val   = 0;
        int max_rho   = 0;
        int max_theta = 0;

        for (int r = 0; r < rho_boyut; r++) {
            for (int t = 0; t < theta_boyut; t++) {
                if (acc[r * theta_boyut + t] > max_val) {
                    max_val   = acc[r * theta_boyut + t];
                    max_rho   = r;
                    max_theta = t;
                }
            }
        }

        if (max_val < esik) break;

        sonuclar[bulundu].rho   = (float)(max_rho - kosegen);
        sonuclar[bulundu].theta = (float)max_theta * PI / 180.0f;
        sonuclar[bulundu].oy    = max_val;
        bulundu++;

        // Çevreyi sıfırla -> aynı çizgi tekrar seçilmesin (0/180 sınırında rho işaret değiştirir)
        int merkez_idx = (int)kosegen;
        for (int dr = -pencere; dr <= pencere; dr++) {
            for (int dt = -pencere; dt <= pencere; dt++) {
                int t_raw = max_theta + dt;
                int r2    = max_rho + dr;
                int t2    = t_raw;
                if (t_raw < 0) {
                    t2 = t_raw + theta_boyut;
                    r2 = 2 * merkez_idx - r2;
                } else if (t_raw >= theta_boyut) {
                    t2 = t_raw - theta_boyut;
                    r2 = 2 * merkez_idx - r2;
                }
                if (r2 < 0 || r2 >= rho_boyut) continue;
                acc[r2 * theta_boyut + t2] = 0;
            }
        }
    }

    *bulunan = bulundu;

    printf("  Bulunan cizgi  : %d\n", bulundu);
    for (int i = 0; i < bulundu; i++) {
        printf("  Cizgi %d -> rho=%.1f  theta=%.1f derece  oy=%d\n",
               i + 1,
               sonuclar[i].rho,
               sonuclar[i].theta * 180.0f / PI,
               sonuclar[i].oy);
    }

    free(acc);
    free(cos_tablo);
    free(sin_tablo);

    return sonuclar;
}

HoughCircle* hough_circle(Matris binary, float* angles,
                          int min_r, int max_r,
                          float esik_oran, int* bulunan) {
    int w = binary.w;
    int h = binary.h;

    int  max_aday    = 5000;
    int* aday_cx     = (int*)calloc(max_aday, sizeof(int));
    int* aday_cy     = (int*)calloc(max_aday, sizeof(int));
    int* aday_r      = (int*)calloc(max_aday, sizeof(int));
    int* aday_oy     = (int*)calloc(max_aday, sizeof(int));
    int  aday_sayisi = 0;

    int* acc = (int*)calloc(w * h, sizeof(int));
    if (!acc) {
        printf("[HATA] Accumulator icin bellek ayirilamadi!\n");
        exit(1);
    }

    int global_max_oy = 0;

    for (int r = min_r; r <= max_r; r++) {
        memset(acc, 0, w * h * sizeof(int));

        for (int y = 0; y < h; y++) {
            for (int x = 0; x < w; x++) {
                if (AT(binary, x, y, 0) < 128.0f) continue;

                float angle = angles[y * w + x];

                for (int yon = -1; yon <= 1; yon += 2) {
                    int cx = (int)(x + yon * r * cosf(angle));
                    int cy = (int)(y + yon * r * sinf(angle));
                    if (cx < 0 || cx >= w || cy < 0 || cy >= h) continue;
                    acc[cy * w + cx]++;
                }
            }
        }

        int r_max_oy = 0;
        for (int i = 0; i < w * h; i++) {
            if (acc[i] > r_max_oy) r_max_oy = acc[i];
        }
        if (r_max_oy > global_max_oy) global_max_oy = r_max_oy;

        int pencere = r / 2 + 1;
        int r_esik  = (int)(r_max_oy * 0.7f);

        while (aday_sayisi < max_aday) {
            int max_val = 0;
            int max_cx  = 0;
            int max_cy  = 0;

            for (int cy = 0; cy < h; cy++) {
                for (int cx = 0; cx < w; cx++) {
                    if (acc[cy * w + cx] > max_val) {
                        max_val = acc[cy * w + cx];
                        max_cx  = cx;
                        max_cy  = cy;
                    }
                }
            }

            if (max_val < r_esik || max_val < 5) break;

            aday_cx[aday_sayisi] = max_cx;
            aday_cy[aday_sayisi] = max_cy;
            aday_r [aday_sayisi] = r;
            aday_oy[aday_sayisi] = max_val;
            aday_sayisi++;

            for (int dy = -pencere; dy <= pencere; dy++) {
                for (int dx = -pencere; dx <= pencere; dx++) {
                    int nx = max_cx + dx;
                    int ny = max_cy + dy;
                    if (nx < 0 || nx >= w || ny < 0 || ny >= h) continue;
                    acc[ny * w + nx] = 0;
                }
            }
        }
    }

    int global_esik = (int)(global_max_oy * esik_oran);
    printf("  Global max oy  : %d\n", global_max_oy);
    printf("  Esik (%.0f%%)   : %d\n", esik_oran * 100.0f, global_esik);

    int          max_daire = 1000;
    HoughCircle* sonuclar  = (HoughCircle*)calloc(max_daire, sizeof(HoughCircle));
    int          bulundu   = 0;

    while (bulundu < max_daire) {
        int max_idx = -1;
        int max_val = 0;
        for (int j = 0; j < aday_sayisi; j++) {
            if (aday_oy[j] > max_val) {
                max_val = aday_oy[j];
                max_idx = j;
            }
        }

        if (max_idx == -1 || max_val < global_esik) break;

        sonuclar[bulundu].cx = aday_cx[max_idx];
        sonuclar[bulundu].cy = aday_cy[max_idx];
        sonuclar[bulundu].r  = aday_r [max_idx];
        sonuclar[bulundu].oy = aday_oy[max_idx];
        bulundu++;

        int secilen_cx  = aday_cx[max_idx];
        int secilen_cy  = aday_cy[max_idx];
        int secilen_r   = aday_r [max_idx];
        int esik_mesafe = secilen_r / 2 + 10;

        for (int j = 0; j < aday_sayisi; j++) {
            int   dx     = aday_cx[j] - secilen_cx;
            int   dy     = aday_cy[j] - secilen_cy;
            int   dr     = abs(aday_r[j] - secilen_r);
            float mesafe = sqrtf((float)(dx * dx + dy * dy));
            if (mesafe < esik_mesafe && dr < esik_mesafe) {
                aday_oy[j] = 0;
            }
        }
    }

    *bulunan = bulundu;

    printf("  Radius araligi : %d - %d\n", min_r, max_r);
    printf("  Bulunan daire  : %d\n", bulundu);
    for (int i = 0; i < bulundu; i++) {
        printf("  Daire %d -> cx=%d  cy=%d  r=%d  oy=%d\n",
               i + 1,
               sonuclar[i].cx,
               sonuclar[i].cy,
               sonuclar[i].r,
               sonuclar[i].oy);
    }

    free(acc);
    free(aday_cx);
    free(aday_cy);
    free(aday_r);
    free(aday_oy);

    return sonuclar;
}

#endif // HOUGH_H
