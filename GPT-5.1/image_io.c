#include "image_io.h"
#include <stdio.h>
#include <float.h>

int save_csv(const char *path, const RasterImage *img) {
    FILE *f = fopen(path, "w");
    if (!f) return 0;
    for (int y = 0; y < img->height; ++y) {
        for (int x = 0; x < img->width; ++x) {
            int idx = y*img->width + x;
            fprintf(f, "%.17g", img->color[idx]);
            if (x + 1 < img->width) fputc(',', f);
        }
        fputc('\n', f);
    }
    fclose(f);
    return 1;
}

int save_ppm(const char *path, const RasterImage *img) {
    double minv = DBL_MAX, maxv = -DBL_MAX;
    int n = img->width * img->height;
    for (int i = 0; i < n; ++i) {
        double v = img->color[i];
        if (v < minv) minv = v;
        if (v > maxv) maxv = v;
    }
    double scale = (maxv > minv) ? (255.0 / (maxv - minv)) : 0.0;

    FILE *f = fopen(path, "wb");
    if (!f) return 0;
    fprintf(f, "P6\n%d %d\n255\n", img->width, img->height);
    for (int i = 0; i < n; ++i) {
        double v = img->color[i];
        int c = (scale > 0.0) ? (int)((v - minv) * scale + 0.5) : 0;
        if (c < 0) c = 0; if (c > 255) c = 255;
        unsigned char b = (unsigned char)c;
        unsigned char rgb[3] = { b, b, b };
        fwrite(rgb, 1, 3, f);
    }
    fclose(f);
    return 1;
}
