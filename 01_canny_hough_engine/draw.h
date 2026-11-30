#ifndef DRAW_H
#define DRAW_H

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "matrix.h"
#include "hough.h"

#define PI 3.14159265358979323846f

void piksel_ciz(Matris goruntu, int x, int y, float r, float g, float b) {
    if (x < 0 || x >= goruntu.w || y < 0 || y >= goruntu.h) return;
    AT(goruntu, x, y, 0) = r;
    AT(goruntu, x, y, 1) = g;
    AT(goruntu, x, y, 2) = b;
}

// 5x5 komşulukta kenar kontrolü
int kenar_mi(Matris binary, int x, int y) {
    for (int dy = -2; dy <= 2; dy++) {
        for (int dx = -2; dx <= 2; dx++) {
            if (get_pixel(binary, x + dx, y + dy, 0) == 255.0f) {
                return 1;
            }
        }
    }
    return 0;
}

void cizgi_ciz_iki_nokta(Matris goruntu, Matris binary,
                         int x0, int y0, int x1, int y1,
                         float r, float g, float b) {
    int dx =  abs(x1 - x0);
    int dy = -abs(y1 - y0);
    int sx = x0 < x1 ? 1 : -1;
    int sy = y0 < y1 ? 1 : -1;
    int hata = dx + dy;

    while (1) {
        if (kenar_mi(binary, x0, y0)) {
            piksel_ciz(goruntu, x0, y0, r, g, b);
        }

        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * hata;
        if (e2 >= dy) { hata += dy; x0 += sx; }
        if (e2 <= dx) { hata += dx; y0 += sy; }
    }
}

void draw_lines(Matris goruntu, Matris binary, HoughLine* lines, int sayi) {
    int w = goruntu.w;
    int h = goruntu.h;

    float r = 255.0f, g = 0.0f, b = 0.0f;

    for (int i = 0; i < sayi; i++) {
        float rho   = lines[i].rho;
        float theta = lines[i].theta;
        float cos_t = cosf(theta);
        float sin_t = sinf(theta);

        int x0, y0, x1, y1;

        if (fabsf(sin_t) > fabsf(cos_t)) {
            x0 = 0;
            y0 = (int)((rho - x0 * cos_t) / sin_t);
            x1 = w - 1;
            y1 = (int)((rho - x1 * cos_t) / sin_t);
        } else {
            y0 = 0;
            x0 = (int)((rho - y0 * sin_t) / cos_t);
            y1 = h - 1;
            x1 = (int)((rho - y1 * sin_t) / cos_t);
        }

        cizgi_ciz_iki_nokta(goruntu, binary, x0, y0, x1, y1, r, g, b);
        printf("  Cizgi %d cizildi -> (%d,%d) - (%d,%d)\n", i + 1, x0, y0, x1, y1);
    }
}

void daire_noktalari_ciz(Matris goruntu,
                         int cx, int cy, int x, int y,
                         float r, float g, float b) {
    piksel_ciz(goruntu, cx + x, cy + y, r, g, b);
    piksel_ciz(goruntu, cx - x, cy + y, r, g, b);
    piksel_ciz(goruntu, cx + x, cy - y, r, g, b);
    piksel_ciz(goruntu, cx - x, cy - y, r, g, b);
    piksel_ciz(goruntu, cx + y, cy + x, r, g, b);
    piksel_ciz(goruntu, cx - y, cy + x, r, g, b);
    piksel_ciz(goruntu, cx + y, cy - x, r, g, b);
    piksel_ciz(goruntu, cx - y, cy - x, r, g, b);
}

void draw_circles(Matris goruntu, HoughCircle* circles, int sayi) {
    float r = 0.0f, g = 255.0f, b = 0.0f;

    for (int i = 0; i < sayi; i++) {
        int cx     = circles[i].cx;
        int cy     = circles[i].cy;
        int radius = circles[i].r;

        int x = 0;
        int y = radius;
        int d = 3 - 2 * radius;

        daire_noktalari_ciz(goruntu, cx, cy, x, y, r, g, b);

        while (y >= x) {
            x++;
            if (d > 0) { y--; d = d + 4 * (x - y) + 10; }
            else       {      d = d + 4 * x + 6;        }
            daire_noktalari_ciz(goruntu, cx, cy, x, y, r, g, b);
        }

        // Merkez işareti (camgöbeği)
        piksel_ciz(goruntu, cx,     cy,     0.0f, 255.0f, 255.0f);
        piksel_ciz(goruntu, cx + 1, cy,     0.0f, 255.0f, 255.0f);
        piksel_ciz(goruntu, cx - 1, cy,     0.0f, 255.0f, 255.0f);
        piksel_ciz(goruntu, cx,     cy + 1, 0.0f, 255.0f, 255.0f);
        piksel_ciz(goruntu, cx,     cy - 1, 0.0f, 255.0f, 255.0f);

        printf("  Daire %d cizildi -> merkez=(%d,%d)  r=%d\n",
               i + 1, cx, cy, radius);
    }
}

#endif // DRAW_H
