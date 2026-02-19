#ifndef IMAGE_WRITER_H
#define IMAGE_WRITER_H

void save_csv(const char* filename, const double* buffer, int width, int height);
void save_ppm(const char* filename, const double* buffer, int width, int height);

#endif
