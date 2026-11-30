#ifndef BMP_IO_H
#define BMP_IO_H

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include "matrix.h"

#pragma pack(push, 1)
struct BMPDosyaHeader {
    uint16_t tip;
    uint32_t dosya_boyut;
    uint16_t ayrilmis1;
    uint16_t ayrilmis2;
    uint32_t veri_offset;
};

struct BMPBilgiHeader {
    uint32_t baslik_boyut;
    int32_t  genislik;
    int32_t  yukseklik;
    uint16_t duzlem;
    uint16_t bit_derinligi;
    uint32_t sikistirma;
    uint32_t goruntu_boyut;
    int32_t  x_ppm;
    int32_t  y_ppm;
    uint32_t kullanilan_renk;
    uint32_t onemli_renk;
};
#pragma pack(pop)

Matris load_bmp(const char* dosya_yolu) {
    FILE* f = fopen(dosya_yolu, "rb");
    if (!f) {
        printf("[HATA] Dosya acilamadi: %s\n", dosya_yolu);
        exit(1);
    }

    BMPDosyaHeader dosya_h;
    BMPBilgiHeader bilgi_h;

    fread(&dosya_h, sizeof(BMPDosyaHeader), 1, f);
    fread(&bilgi_h, sizeof(BMPBilgiHeader), 1, f);

    if (dosya_h.tip != 0x4D42 || bilgi_h.bit_derinligi != 24) {
        printf("[HATA] Sadece 24-bit sikistirilmamis BMP desteklenir!\n");
        fclose(f);
        exit(1);
    }

    int w = bilgi_h.genislik;
    int h = abs(bilgi_h.yukseklik);
    int yukaridan_asagi = (bilgi_h.yukseklik < 0);

    Matris img = create_matrix(w, h, 3);
    int padding = ((w * 3 + 3) / 4) * 4 - w * 3;

    fseek(f, dosya_h.veri_offset, SEEK_SET);

    for (int y = 0; y < h; y++) {
        int hedef_y = yukaridan_asagi ? y : (h - 1 - y);
        for (int x = 0; x < w; x++) {
            unsigned char bgr[3];
            fread(bgr, 1, 3, f);
            AT(img, x, hedef_y, 0) = (float)bgr[2]; // R
            AT(img, x, hedef_y, 1) = (float)bgr[1]; // G
            AT(img, x, hedef_y, 2) = (float)bgr[0]; // B
        }
        fseek(f, padding, SEEK_CUR);
    }

    fclose(f);
    printf("  [RGB] -> %d x %d x 3 kanal\n", w, h);
    return img;
}

void save_bmp(const char* dosya_yolu, Matris m) {
    FILE* f = fopen(dosya_yolu, "wb");
    if (!f) {
        printf("[HATA] Dosya yazilamadi: %s\n", dosya_yolu);
        return;
    }

    int w = m.w;
    int h = m.h;
    int padding = ((w * 3 + 3) / 4) * 4 - w * 3;
    int satir_boyut = w * 3 + padding;
    uint32_t veri_boyut = (uint32_t)(satir_boyut * h);

    BMPDosyaHeader dosya_h{};
    dosya_h.tip         = 0x4D42;
    dosya_h.dosya_boyut = sizeof(BMPDosyaHeader) + sizeof(BMPBilgiHeader) + veri_boyut;
    dosya_h.veri_offset = sizeof(BMPDosyaHeader) + sizeof(BMPBilgiHeader);

    BMPBilgiHeader bilgi_h{};
    bilgi_h.baslik_boyut  = sizeof(BMPBilgiHeader);
    bilgi_h.genislik      = w;
    bilgi_h.yukseklik     = h;
    bilgi_h.duzlem        = 1;
    bilgi_h.bit_derinligi = 24;
    bilgi_h.goruntu_boyut = veri_boyut;

    fwrite(&dosya_h, sizeof(BMPDosyaHeader), 1, f);
    fwrite(&bilgi_h, sizeof(BMPBilgiHeader), 1, f);

    // 1 kanallı matrislerde 255'i aşan değerler (ör. gradient) için normalize et
    float max_val = 255.0f;
    if (m.c == 1) {
        float gercek_max = 0.0f;
        for (int i = 0; i < w * h; i++) {
            if (m.data[i] > gercek_max) gercek_max = m.data[i];
        }
        if (gercek_max > 255.0f) max_val = gercek_max;
    }

    unsigned char pad_bytes[3] = {0, 0, 0};

    for (int y = h - 1; y >= 0; y--) {
        for (int x = 0; x < w; x++) {
            unsigned char bgr[3];
            if (m.c == 3) {
                float r = AT(m, x, y, 0);
                float g = AT(m, x, y, 1);
                float b = AT(m, x, y, 2);
                bgr[2] = (unsigned char)(r < 0 ? 0 : (r > 255 ? 255 : r));
                bgr[1] = (unsigned char)(g < 0 ? 0 : (g > 255 ? 255 : g));
                bgr[0] = (unsigned char)(b < 0 ? 0 : (b > 255 ? 255 : b));
            } else {
                float val = AT(m, x, y, 0) * (255.0f / max_val);
                unsigned char v = (unsigned char)(val < 0 ? 0 : (val > 255 ? 255 : val));
                bgr[0] = bgr[1] = bgr[2] = v;
            }
            fwrite(bgr, 1, 3, f);
        }
        if (padding > 0) fwrite(pad_bytes, 1, padding, f);
    }

    fclose(f);
}

#endif // BMP_IO_H
