#include "raster.h"
#include <stdlib.h>
#include <float.h>

int raster_image_init(RasterImage *img, int w, int h) {
    img->width = w;
    img->height = h;
    size_t n_pix = (size_t)w * (size_t)h;
    img->color = (double*)malloc(n_pix * sizeof(double));
    img->zbuf = (double*)malloc(n_pix * SS_FACTOR * SS_FACTOR * sizeof(double));
    if (!img->color || !img->zbuf) return 0;
    raster_clear(img);
    return 1;
}

void raster_image_free(RasterImage *img) {
    free(img->color);
    free(img->zbuf);
    img->color = NULL;
    img->zbuf = NULL;
}

void raster_clear(RasterImage *img) {
    size_t n_pix = (size_t)img->width * (size_t)img->height;
    for (size_t i = 0; i < n_pix; ++i) img->color[i] = 0.0;
    size_t n_sub = n_pix * SS_FACTOR * SS_FACTOR;
    for (size_t i = 0; i < n_sub; ++i) img->zbuf[i] = DBL_MAX;
}

static inline void barycentric(double px, double py,
                               double x0, double y0,
                               double x1, double y1,
                               double x2, double y2,
                               double *w0, double *w1, double *w2) {
    double denom = (y1 - y2)*(x0 - x2) + (x2 - x1)*(y0 - y2);
    *w0 = ((y1 - y2)*(px - x2) + (x2 - x1)*(py - y2)) / denom;
    *w1 = ((y2 - y0)*(px - x2) + (x0 - x2)*(py - y2)) / denom;
    *w2 = 1.0 - *w0 - *w1;
}

void raster_mesh_field(const Camera *cam, const Mesh *mesh, const double *field, RasterImage *img) {
    raster_clear(img);

    for (int ei = 0; ei < mesh->n_elems; ++ei) {
        int i0 = mesh->elems[ei][0];
        int i1 = mesh->elems[ei][1];
        int i2 = mesh->elems[ei][2];

        Vec3 p0 = mesh->nodes[i0];
        Vec3 p1 = mesh->nodes[i1];
        Vec3 p2 = mesh->nodes[i2];

        double x0,y0,z0;
        double x1,y1,z1;
        double x2,y2,z2;
        if (!camera_project(cam, p0, &x0,&y0,&z0)) continue;
        if (!camera_project(cam, p1, &x1,&y1,&z1)) continue;
        if (!camera_project(cam, p2, &x2,&y2,&z2)) continue;

        double f0 = field[i0];
        double f1 = field[i1];
        double f2 = field[i2];

        int minx = (int)floor(fmin(fmin(x0,x1),x2));
        int maxx = (int)ceil (fmax(fmax(x0,x1),x2));
        int miny = (int)floor(fmin(fmin(y0,y1),y2));
        int maxy = (int)ceil (fmax(fmax(y0,y1),y2));

        if (minx < 0) minx = 0;
        if (miny < 0) miny = 0;
        if (maxx > cam->width-1) maxx = cam->width-1;
        if (maxy > cam->height-1) maxy = cam->height-1;

        for (int py = miny; py <= maxy; ++py) {
            for (int px = minx; px <= maxx; ++px) {
                for (int sy = 0; sy < SS_FACTOR; ++sy) {
                    for (int sx = 0; sx < SS_FACTOR; ++sx) {
                        double subx = px + (sx + 0.5) / SS_FACTOR;
                        double suby = py + (sy + 0.5) / SS_FACTOR;

                        double w0,w1,w2;
                        barycentric(subx,suby,x0,y0,x1,y1,x2,y2,&w0,&w1,&w2);
                        if (w0 < 0.0 || w1 < 0.0 || w2 < 0.0) continue;

                        double z = w0*z0 + w1*z1 + w2*z2;
                        size_t pix_index = (size_t)py * (size_t)cam->width + (size_t)px;
                        size_t sub_index = pix_index * SS_FACTOR * SS_FACTOR + sy*SS_FACTOR + sx;
                        if (z < img->zbuf[sub_index]) {
                            img->zbuf[sub_index] = z;
                            double val = w0*f0 + w1*f1 + w2*f2;
                            img->color[pix_index] += val;
                        }
                    }
                }
            }
        }
    }

    size_t n_pix = (size_t)img->width * (size_t)img->height;
    double scale = 1.0 / (SS_FACTOR * SS_FACTOR);
    for (size_t i = 0; i < n_pix; ++i) {
        img->color[i] *= scale;
    }
}
