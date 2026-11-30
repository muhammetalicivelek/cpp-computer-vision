#ifndef MATRIX_H
#define MATRIX_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define AT(m, x, y, k) ((m).data[(y) * (m).w * (m).c + (x) * (m).c + (k)])

struct Matris {
    int w;
    int h;
    int c;
    float* data;
};

Matris create_matrix(int w, int h, int c) {
    Matris m;
    m.w = w;
    m.h = h;
    m.c = c;
    m.data = (float*)calloc((size_t)w * h * c, sizeof(float));
    if (!m.data) {
        printf("[HATA] Matris icin bellek ayirilamadi!\n");
        exit(1);
    }
    return m;
}

Matris copy_matrix(Matris src) {
    Matris dst = create_matrix(src.w, src.h, src.c);
    memcpy(dst.data, src.data, (size_t)src.w * src.h * src.c * sizeof(float));
    return dst;
}

void free_matrix(Matris* m) {
    if (m && m->data) {
        free(m->data);
        m->data = NULL;
    }
}

float get_pixel(Matris m, int x, int y, int k) {
    if (x < 0 || x >= m.w || y < 0 || y >= m.h || k < 0 || k >= m.c) {
        return 0.0f;
    }
    return AT(m, x, y, k);
}

// Konvolüsyon sınırlarında yapay çerçeve kenarı oluşmaması için sınır tekrarlama (clamp-to-edge)
float get_pixel_clamped(Matris m, int x, int y, int k) {
    if (k < 0 || k >= m.c) return 0.0f;
    if (x < 0) x = 0;
    else if (x >= m.w) x = m.w - 1;
    if (y < 0) y = 0;
    else if (y >= m.h) y = m.h - 1;
    return AT(m, x, y, k);
}

#endif // MATRIX_H
