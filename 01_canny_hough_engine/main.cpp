#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "matrix.h"
#include "bmp_io.h"
#include "processing.h"
#include "hough.h"
#include "draw.h"

// --- Pipeline Parametreleri ---
#define SIGMA           0.8f
#define HYSTERESIS_HIGH 15.0f
#define HYSTERESIS_LOW  5.0f
#define CIZGI_ESIK      0.45f
#define DAIRE_ESIK      0.50f
#define MIN_R           20
#define MAX_R           80

void adim_basligi(int no, const char* baslik) {
    printf("\n-----------------------------------------\n");
    printf("  [ADIM %d] %s\n", no, baslik);
    printf("-----------------------------------------\n");
}

void adim_tamam(const char* dosya) {
    printf("  [OK] Kaydedildi : %s\n", dosya);
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        printf("Kullanim: %s <resim_adi.bmp> [line|circle|both]\n", argv[0]);
        return 1;
    }

    const char* resim_adi = argv[1];
    const char* mod       = (argc >= 3) ? argv[2] : "both";

    int yapCizgi = (strcmp(mod, "line") == 0 || strcmp(mod, "both") == 0);
    int yapDaire = (strcmp(mod, "circle") == 0 || strcmp(mod, "both") == 0);

    char girdi_yolu[512];
    char cikti[512];
    sprintf(girdi_yolu, "images/%s", resim_adi);

    printf("==========================================\n");
    printf("  GORUNTU ISLEME PIPELINE\n");
    printf("==========================================\n");
    printf("  Goruntu    : %s\n", girdi_yolu);
    printf("  Mod        : %s\n", mod);
    printf("  Sigma      : %.1f\n", SIGMA);
    printf("  Hyst. High : %.1f\n", HYSTERESIS_HIGH);
    printf("  Hyst. Low  : %.1f\n", HYSTERESIS_LOW);
    printf("  Cizgi esik : %.2f | Daire esik : %.2f (R: %d-%d)\n",
           CIZGI_ESIK, DAIRE_ESIK, MIN_R, MAX_R);

    // ADIM 1: BMP Okuma
    adim_basligi(1, "BMP OKUMA");
    Matris rgb = load_bmp(girdi_yolu);
    sprintf(cikti, "output/01_input.bmp");
    save_bmp(cikti, rgb);
    adim_tamam(cikti);

    // ADIM 2: RGB -> Gri
    adim_basligi(2, "RGB -> GRI");
    Matris gray = rgb_to_gray(rgb);
    sprintf(cikti, "output/02_gray.bmp");
    save_bmp(cikti, gray);
    adim_tamam(cikti);

    // ADIM 3: Gaussian Smoothing
    adim_basligi(3, "GAUSSIAN SMOOTHING");
    Matris smooth = smoothing(gray, SIGMA);
    sprintf(cikti, "output/03_smooth.bmp");
    save_bmp(cikti, smooth);
    adim_tamam(cikti);

    // ADIM 4: Gradient (Sobel)
    adim_basligi(4, "GRADIENT (SOBEL)");
    float* angles = NULL;
    Matris mag = gradient(smooth, &angles);
    sprintf(cikti, "output/04_gradient.bmp");
    save_bmp(cikti, mag);
    adim_tamam(cikti);

    // ADIM 5: Non-Maximum Suppression
    adim_basligi(5, "NON-MAXIMUM SUPPRESSION");
    Matris thin = non_max_suppress(mag, angles);
    sprintf(cikti, "output/05_nonmax.bmp");
    save_bmp(cikti, thin);
    adim_tamam(cikti);

    // ADIM 6: Hysteresis Thresholding
    adim_basligi(6, "HYSTERESIS THRESHOLDING");
    Matris binary = hysteresis(thin, HYSTERESIS_HIGH, HYSTERESIS_LOW);
    sprintf(cikti, "output/06_binary.bmp");
    save_bmp(cikti, binary);
    adim_tamam(cikti);

    Matris sonuc = copy_matrix(rgb);
    HoughLine*   lines   = NULL;
    HoughCircle* circles = NULL;
    int bulunan_cizgi = 0;
    int bulunan_daire = 0;

    // ADIM 7: Hough Line Transform
    if (yapCizgi) {
        adim_basligi(7, "HOUGH LINE TRANSFORM");
        lines = hough_line(binary, CIZGI_ESIK, &bulunan_cizgi);

        Matris cizgi_gorsel = copy_matrix(rgb);
        draw_lines(cizgi_gorsel, binary, lines, bulunan_cizgi);
        sprintf(cikti, "output/07_lines.bmp");
        save_bmp(cikti, cizgi_gorsel);
        adim_tamam(cikti);
        free_matrix(&cizgi_gorsel);

        draw_lines(sonuc, binary, lines, bulunan_cizgi);
    } else {
        printf("\n  [ADIM 7] Cizgi tespiti atlandi (mod: %s)\n", mod);
    }

    // ADIM 8: Hough Circle Transform
    if (yapDaire) {
        adim_basligi(8, "HOUGH CIRCLE TRANSFORM");
        circles = hough_circle(binary, angles, MIN_R, MAX_R, DAIRE_ESIK, &bulunan_daire);

        Matris daire_gorsel = copy_matrix(rgb);
        draw_circles(daire_gorsel, circles, bulunan_daire);
        sprintf(cikti, "output/08_circles.bmp");
        save_bmp(cikti, daire_gorsel);
        adim_tamam(cikti);
        free_matrix(&daire_gorsel);

        draw_circles(sonuc, circles, bulunan_daire);
    } else {
        printf("\n  [ADIM 8] Daire tespiti atlandi (mod: %s)\n", mod);
    }

    // ADIM 9: Final Sonuç
    adim_basligi(9, "SONUC GORUNTUSU");
    sprintf(cikti, "output/09_result.bmp");
    save_bmp(cikti, sonuc);
    adim_tamam(cikti);

    printf("\n==========================================\n");
    printf("  PIPELINE TAMAMLANDI\n");
    printf("==========================================\n");
    if (yapCizgi) printf("  Bulunan cizgi : %d\n", bulunan_cizgi);
    if (yapDaire) printf("  Bulunan daire : %d\n", bulunan_daire);

    // Bellek Temizliği
    free_matrix(&rgb);
    free_matrix(&gray);
    free_matrix(&smooth);
    free_matrix(&mag);
    free_matrix(&thin);
    free_matrix(&binary);
    free_matrix(&sonuc);
    if (angles)  free(angles);
    if (lines)   free(lines);
    if (circles) free(circles);

    return 0;
}
