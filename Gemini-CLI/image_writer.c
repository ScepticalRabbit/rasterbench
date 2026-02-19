#include "image_writer.h"
#include <stdio.h>
#include <float.h>
#include <math.h>

void save_csv(const char* filename, const double* buffer, int width, int height) {
    FILE* f = fopen(filename, "w");
    if (!f) return;
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            if (buffer[y * width + x] == 0.0) {
                fprintf(f, "0,");
            } else {
                fprintf(f, "%.18g,", buffer[y * width + x]);
            }
        }
        fprintf(f, "\n");
    }
    fclose(f);
}

void save_ppm(const char* filename, const double* buffer, int width, int height) {
    double min_v = DBL_MAX;
    double max_v = -DBL_MAX;
    for (int i = 0; i < width * height; i++) {
        if (buffer[i] < min_v) min_v = buffer[i];
        if (buffer[i] > max_v) max_v = buffer[i];
    }
    
    FILE* f = fopen(filename, "w");
    if (!f) return;
    fprintf(f, "P3\n%d %d\n255\n", width, height);
    
    double range = max_v - min_v;
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            double val = buffer[y * width + x];
            int ival = 0;
            if (range > 1e-15) {
                ival = (int)round((val - min_v) / range * 255.0);
            }
            fprintf(f, "%d %d %d\n", ival, ival, ival);
        }
    }
    fclose(f);
}
