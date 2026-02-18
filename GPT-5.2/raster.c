#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <float.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef struct { double x, y, z; } vec3;
typedef struct { double x, y; } vec2;

typedef struct { double m[3][3]; } mat3;

typedef struct {
  int w;
  int h;
  double *v; /* size w*h */
} image_d;

typedef struct {
  int w;
  int h;
  double *v; /* size w*h */
} image_d4;

typedef struct {
  int w;
  int h;
  float *v; /* size w*h */
} image_f;

typedef struct {
  int w;
  int h;
  float *v; /* size w*h*4 */
} image_f4;

static inline vec3 v3(double x, double y, double z) {
  vec3 r; r.x = x; r.y = y; r.z = z; return r;
}

static inline vec2 v2(double x, double y) {
  vec2 r; r.x = x; r.y = y; return r;
}

static inline vec3 v3_add(vec3 a, vec3 b) { return v3(a.x + b.x, a.y + b.y, a.z + b.z); }
static inline vec3 v3_sub(vec3 a, vec3 b) { return v3(a.x - b.x, a.y - b.y, a.z - b.z); }
static inline vec3 v3_mul(vec3 a, double s) { return v3(a.x * s, a.y * s, a.z * s); }
static inline double v3_dot(vec3 a, vec3 b) { return a.x*b.x + a.y*b.y + a.z*b.z; }

static inline vec3 m3_mul_v3(mat3 a, vec3 v) {
  return v3(
    a.m[0][0]*v.x + a.m[0][1]*v.y + a.m[0][2]*v.z,
    a.m[1][0]*v.x + a.m[1][1]*v.y + a.m[1][2]*v.z,
    a.m[2][0]*v.x + a.m[2][1]*v.y + a.m[2][2]*v.z
  );
}

static inline vec3 lerp3(vec3 a, vec3 b, double t) {
  return v3(a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t);
}

static inline double lerp1(double a, double b, double t) {
  return a + (b - a) * t;
}

static int read_file_all(const char *path, char **out_buf, size_t *out_len) {
  FILE *f = fopen(path, "rb");
  if (!f) return -1;
  if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return -1; }
  long n = ftell(f);
  if (n < 0) { fclose(f); return -1; }
  if (fseek(f, 0, SEEK_SET) != 0) { fclose(f); return -1; }
  char *buf = (char*)malloc((size_t)n + 1);
  if (!buf) { fclose(f); return -1; }
  size_t rd = fread(buf, 1, (size_t)n, f);
  fclose(f);
  if (rd != (size_t)n) { free(buf); return -1; }
  buf[n] = '\0';
  *out_buf = buf;
  *out_len = (size_t)n;
  return 0;
}

static int csv_count_cols_first_line(const char *buf) {
  int cols = 0;
  const char *p = buf;
  while (*p && *p != '\n' && *p != '\r') {
    if (*p == ',') cols++;
    p++;
  }
  return cols + 1;
}

static int csv_count_rows(const char *buf) {
  int rows = 0;
  const char *p = buf;
  int any = 0;
  while (*p) {
    if (*p == '\n') rows++;
    else if (*p != '\r') any = 1;
    p++;
  }
  if (any) {
    if (p != buf && (p[-1] != '\n')) rows++;
  }
  if (rows > 0) {
    const char *q = buf;
    int only_ws = 1;
    while (*q) {
      if (*q != '\n' && *q != '\r' && *q != ' ' && *q != '\t') { only_ws = 0; break; }
      q++;
    }
    if (only_ws) rows = 0;
  }
  return rows;
}

static int csv_parse_doubles(const char *path, double **out, int *out_rows, int *out_cols) {
  char *buf = NULL;
  size_t len = 0;
  if (read_file_all(path, &buf, &len) != 0) return -1;
  int rows = csv_count_rows(buf);
  int cols = rows > 0 ? csv_count_cols_first_line(buf) : 0;
  if (rows <= 0 || cols <= 0) { free(buf); return -1; }
  double *a = (double*)malloc((size_t)rows * (size_t)cols * sizeof(double));
  if (!a) { free(buf); return -1; }

  const char *p = buf;
  int r = 0;
  int c = 0;
  while (*p && r < rows) {
    while (*p == '\r') p++;
    if (*p == '\n') { p++; continue; }
    if (*p == '\0') break;

    char *endp = NULL;
    errno = 0;
    double v = strtod(p, &endp);
    if (endp == p || errno != 0) { free(a); free(buf); return -1; }
    if (c >= cols) { free(a); free(buf); return -1; }
    a[(size_t)r * (size_t)cols + (size_t)c] = v;
    c++;
    p = endp;
    if (*p == ',') {
      p++;
    } else {
      while (*p == ' ' || *p == '\t') p++;
      if (*p == '\n' || *p == '\0' || *p == '\r') {
        while (*p == '\r') p++;
        if (*p == '\n') p++;
        if (c != cols) { free(a); free(buf); return -1; }
        r++;
        c = 0;
      } else if (*p == ',') {
        p++;
      } else {
        free(a); free(buf); return -1;
      }
    }
  }
  if (r < rows) {
    if (c == 0) {
    } else {
      if (c != cols) { free(a); free(buf); return -1; }
      r++;
    }
  }
  if (r != rows) { free(a); free(buf); return -1; }

  free(buf);
  *out = a;
  *out_rows = rows;
  *out_cols = cols;
  return 0;
}

static int csv_parse_int_tris(const char *path, int (**out_tris)[3], int *out_n) {
  double *a = NULL;
  int rows = 0, cols = 0;
  if (csv_parse_doubles(path, &a, &rows, &cols) != 0) return -1;
  if (cols != 3) { free(a); return -1; }
  int (*t)[3] = (int(*)[3])malloc((size_t)rows * sizeof(int[3]));
  if (!t) { free(a); return -1; }
  for (int i = 0; i < rows; i++) {
    for (int j = 0; j < 3; j++) {
      int idx = (int)llround(a[(size_t)i * 3u + (size_t)j]);
      t[i][j] = idx;
    }
  }
  free(a);
  *out_tris = t;
  *out_n = rows;
  return 0;
}

static void image_d_init(image_d *im, int w, int h) {
  im->w = w;
  im->h = h;
  im->v = (double*)calloc((size_t)w * (size_t)h, sizeof(double));
}

static void image_d_free(image_d *im) {
  free(im->v);
  im->v = NULL;
  im->w = 0;
  im->h = 0;
}

static void image_d4_init(image_d4 *im, int w, int h, double init) {
  im->w = w;
  im->h = h;
  im->v = (double*)malloc((size_t)w * (size_t)h * 4u * sizeof(double));
  if (!im->v) return;
  for (size_t i = 0; i < (size_t)w * (size_t)h * 4u; i++) im->v[i] = init;
}

static void image_d4_free(image_d4 *im) {
  free(im->v);
  im->v = NULL;
  im->w = 0;
  im->h = 0;
}

static void image_f_init(image_f *im, int w, int h, float init) {
  im->w = w;
  im->h = h;
  im->v = (float*)malloc((size_t)w * (size_t)h * sizeof(float));
  if (!im->v) return;
  for (size_t i = 0; i < (size_t)w * (size_t)h; i++) im->v[i] = init;
}

static void image_f_free(image_f *im) {
  free(im->v);
  im->v = NULL;
  im->w = 0;
  im->h = 0;
}

static void image_f4_init(image_f4 *im, int w, int h, float init) {
  im->w = w;
  im->h = h;
  im->v = (float*)malloc((size_t)w * (size_t)h * 4u * sizeof(float));
  if (!im->v) return;
  for (size_t i = 0; i < (size_t)w * (size_t)h * 4u; i++) im->v[i] = init;
}

static void image_f4_free(image_f4 *im) {
  free(im->v);
  im->v = NULL;
  im->w = 0;
  im->h = 0;
}

static int write_csv_double(const char *path, const image_d *im) {
  FILE *f = fopen(path, "wb");
  if (!f) return -1;
  for (int y = 0; y < im->h; y++) {
    for (int x = 0; x < im->w; x++) {
      double v = im->v[(size_t)y * (size_t)im->w + (size_t)x];
      if (fprintf(f, "%.24f,", v) < 0) { fclose(f); return -1; }
    }
    if (fprintf(f, "\n") < 0) { fclose(f); return -1; }
  }
  fclose(f);
  return 0;
}

static int write_ppm_p3_grayscale(const char *path, const image_d *im) {
  double mn = DBL_MAX;
  double mx = -DBL_MAX;
  for (int i = 0; i < im->w * im->h; i++) {
    double v = im->v[i];
    if (v < mn) mn = v;
    if (v > mx) mx = v;
  }
  double denom = (mx - mn);
  if (!(denom > 0.0)) denom = 1.0;

  FILE *f = fopen(path, "wb");
  if (!f) return -1;
  if (fprintf(f, "P3\n%d %d\n255\n", im->w, im->h) < 0) { fclose(f); return -1; }
  for (int y = 0; y < im->h; y++) {
    for (int x = 0; x < im->w; x++) {
      double v = im->v[(size_t)y * (size_t)im->w + (size_t)x];
      double t = (v - mn) / denom;
      int c = (int)llround(t * 255.0);
      if (c < 0) c = 0;
      if (c > 255) c = 255;
      if (fprintf(f, "%d %d %d\n", c, c, c) < 0) { fclose(f); return -1; }
    }
  }
  fclose(f);
  return 0;
}

typedef struct {
  int width;
  int height;
  double pixel_size_x;
  double pixel_size_y;
  double focal_length;
  mat3 world_to_cam;
  vec3 cam_pos;
  vec3 roi_center;
  vec2 roi_img_offset;
} camera;

static inline vec3 world_to_cam_point(const camera *cam, vec3 pw) {
  vec3 rcp = m3_mul_v3(cam->world_to_cam, cam->cam_pos);
  return v3_sub(m3_mul_v3(cam->world_to_cam, pw), rcp);
}

static inline void project_cam_point(const camera *cam, vec3 pc, double *out_sx, double *out_sy, double *out_zc) {
  double z = -pc.z;
  *out_zc = z;

  double x_img = cam->focal_length * (pc.x / z);
  double y_img = cam->focal_length * (pc.y / z);

  double fx = 1.0 / cam->pixel_size_x;
  double fy = 1.0 / cam->pixel_size_y;
  double cx = ((double)cam->width) * 0.5;
  double cy = ((double)cam->height) * 0.5;

  *out_sx = cx + x_img * fx - cam->roi_img_offset.x;
  *out_sy = cy - y_img * fy - cam->roi_img_offset.y;
}

static inline void project_point(const camera *cam, vec3 pw, double *out_sx, double *out_sy, double *out_zc) {
  vec3 pc = world_to_cam_point(cam, pw);
  project_cam_point(cam, pc, out_sx, out_sy, out_zc);
}

static inline double edge_fn(double ax, double ay, double bx, double by, double cx, double cy) {
  return (cx - ax) * (by - ay) - (cy - ay) * (bx - ax);
}

static inline int is_top_left(double ax, double ay, double bx, double by) {
  double dx = bx - ax;
  double dy = by - ay;
  return (dy > 0.0) || (dy == 0.0 && dx < 0.0);
}

static void raster_tri_ssaa2x2_z(image_f4 *ssaa_val, image_f4 *ssaa_z,
                                float x0, float y0, float z0, float f0,
                                float x1, float y1, float z1, float f1,
                                float x2, float y2, float z2, float f2) {
  float minx = fminf(x0, fminf(x1, x2));
  float miny = fminf(y0, fminf(y1, y2));
  float maxx = fmaxf(x0, fmaxf(x1, x2));
  float maxy = fmaxf(y0, fmaxf(y1, y2));

  int ix0 = (int)floor(minx);
  int iy0 = (int)floor(miny);
  int ix1 = (int)ceil(maxx);
  int iy1 = (int)ceil(maxy);

  if (ix0 < 0) ix0 = 0;
  if (iy0 < 0) iy0 = 0;
  if (ix1 > ssaa_val->w - 1) ix1 = ssaa_val->w - 1;
  if (iy1 > ssaa_val->h - 1) iy1 = ssaa_val->h - 1;

  float area = (float)edge_fn((double)x0, (double)y0, (double)x1, (double)y1, (double)x2, (double)y2);
  if (area == 0.0f) return;

  float inv_area = 1.0f / area;

  static const double ox[4] = {0.25, 0.75, 0.25, 0.75};
  static const double oy[4] = {0.25, 0.25, 0.75, 0.75};

  int tl01 = is_top_left((double)x0, (double)y0, (double)x1, (double)y1);
  int tl12 = is_top_left((double)x1, (double)y1, (double)x2, (double)y2);
  int tl20 = is_top_left((double)x2, (double)y2, (double)x0, (double)y0);

  float sign = (area > 0.0f) ? 1.0f : -1.0f;

  for (int y = iy0; y <= iy1; y++) {
    for (int x = ix0; x <= ix1; x++) {
      for (int s = 0; s < 4; s++) {
        float px = (float)x + (float)ox[s];
        float py = (float)y + (float)oy[s];

        float w0 = (float)edge_fn((double)x1, (double)y1, (double)x2, (double)y2, (double)px, (double)py) * sign;
        float w1 = (float)edge_fn((double)x2, (double)y2, (double)x0, (double)y0, (double)px, (double)py) * sign;
        float w2 = (float)edge_fn((double)x0, (double)y0, (double)x1, (double)y1, (double)px, (double)py) * sign;

        int in0 = (w0 > 0.0f) || (w0 == 0.0f && tl12);
        int in1 = (w1 > 0.0f) || (w1 == 0.0f && tl20);
        int in2 = (w2 > 0.0f) || (w2 == 0.0f && tl01);

        if (in0 && in1 && in2) {
          float l0 = (w0 * sign) * inv_area;
          float l1 = (w1 * sign) * inv_area;
          float l2 = (w2 * sign) * inv_area;

          float z = l0*z0 + l1*z1 + l2*z2;
          float fv = l0*f0 + l1*f1 + l2*f2;

          size_t base = ((size_t)y * (size_t)ssaa_val->w + (size_t)x) * 4u + (size_t)s;
          float zprev = ssaa_z->v[base];
          if (z <= zprev) {
            ssaa_z->v[base] = z;
            ssaa_val->v[base] = fv;
          }
        }
      }
    }
  }
}

static void finalize_ssaa2x2(image_d *out, const image_f4 *ssaa_val) {
  for (int y = 0; y < out->h; y++) {
    for (int x = 0; x < out->w; x++) {
      size_t base = ((size_t)y * (size_t)out->w + (size_t)x) * 4u;
      double sum = (double)ssaa_val->v[base + 0] + (double)ssaa_val->v[base + 1] + (double)ssaa_val->v[base + 2] + (double)ssaa_val->v[base + 3];
      out->v[(size_t)y * (size_t)out->w + (size_t)x] = sum * 0.25;
    }
  }
}

static int render_field(const char *out_csv, const char *out_ppm,
                        const camera *cam, const vec3 *nodes, int n_nodes,
                        const int (*tris)[3], int n_tris,
                        const double *field_node, int field_stride) {
  image_f4 ssaa_val, ssaa_z;
  image_d out;
  image_f4_init(&ssaa_val, cam->width, cam->height, 0.0f);
  image_f4_init(&ssaa_z, cam->width, cam->height, 1.0e30f);
  image_d_init(&out, cam->width, cam->height);

  if (!ssaa_val.v || !ssaa_z.v || !out.v) {
    image_f4_free(&ssaa_val);
    image_f4_free(&ssaa_z);
    image_d_free(&out);
    return -1;
  }

  for (int t = 0; t < n_tris; t++) {
    int i0 = tris[t][0];
    int i1 = tris[t][1];
    int i2 = tris[t][2];
    if ((unsigned)i0 >= (unsigned)n_nodes || (unsigned)i1 >= (unsigned)n_nodes || (unsigned)i2 >= (unsigned)n_nodes) continue;

    vec3 pc0 = world_to_cam_point(cam, nodes[i0]);
    vec3 pc1 = world_to_cam_point(cam, nodes[i1]);
    vec3 pc2 = world_to_cam_point(cam, nodes[i2]);

    float f0 = (float)field_node[(size_t)i0 * (size_t)field_stride];
    float f1 = (float)field_node[(size_t)i1 * (size_t)field_stride];
    float f2 = (float)field_node[(size_t)i2 * (size_t)field_stride];

    float zc0 = (float)(-pc0.z);
    float zc1 = (float)(-pc1.z);
    float zc2 = (float)(-pc2.z);
    const float z_eps = 1e-6f;

    int in0 = (zc0 > z_eps);
    int in1 = (zc1 > z_eps);
    int in2 = (zc2 > z_eps);
    if (!in0 && !in1 && !in2) continue;

    vec3 vpc[3] = {pc0, pc1, pc2};
    float vf[3] = {f0, f1, f2};
    int vin[3] = {in0, in1, in2};

    vec3 out_pc[4];
    float out_f[4];
    int out_n = 0;

    for (int e = 0; e < 3; e++) {
      int a = e;
      int b = (e + 1) % 3;
      vec3 pA = vpc[a];
      vec3 pB = vpc[b];
      float fA = vf[a];
      float fB = vf[b];
      float zA = (float)(-pA.z);
      float zB = (float)(-pB.z);
      int inA = vin[a];
      int inB = vin[b];

      if (inA) {
        out_pc[out_n] = pA;
        out_f[out_n] = fA;
        out_n++;
      }

      if (inA ^ inB) {
        float t = (zA - z_eps) / (zA - zB);
        vec3 pI = lerp3(pA, pB, t);
        float fI = (float)lerp1((double)fA, (double)fB, (double)t);
        out_pc[out_n] = pI;
        out_f[out_n] = fI;
        out_n++;
      }
    }

    if (out_n < 3) continue;

    for (int k = 1; k + 1 < out_n; k++) {
      double sxA, syA, zA;
      double sxB, syB, zB;
      double sxC, syC, zC;
      project_cam_point(cam, out_pc[0], &sxA, &syA, &zA);
      project_cam_point(cam, out_pc[k], &sxB, &syB, &zB);
      project_cam_point(cam, out_pc[k+1], &sxC, &syC, &zC);
      raster_tri_ssaa2x2_z(&ssaa_val, &ssaa_z,
                           (float)sxA, (float)syA, (float)zA, out_f[0],
                           (float)sxB, (float)syB, (float)zB, out_f[k],
                           (float)sxC, (float)syC, (float)zC, out_f[k+1]);
    }
  }

  finalize_ssaa2x2(&out, &ssaa_val);

  if (write_csv_double(out_csv, &out) != 0) {
    image_f4_free(&ssaa_val); image_f4_free(&ssaa_z); image_d_free(&out);
    return -1;
  }
  if (write_ppm_p3_grayscale(out_ppm, &out) != 0) {
    image_f4_free(&ssaa_val); image_f4_free(&ssaa_z); image_d_free(&out);
    return -1;
  }

  image_f4_free(&ssaa_val);
  image_f4_free(&ssaa_z);
  image_d_free(&out);
  return 0;
}

int main(void) {
  const char *coords_path = "../input-data/coords.csv";
  const char *conn_path = "../input-data/connectivity.csv";
  const char *fx_path = "../input-data/field_disp_x.csv";
  const char *fy_path = "../input-data/field_disp_y.csv";
  const char *fz_path = "../input-data/field_disp_z.csv";

  double *coords = NULL;
  int coords_r = 0, coords_c = 0;
  if (csv_parse_doubles(coords_path, &coords, &coords_r, &coords_c) != 0) {
    fprintf(stderr, "failed to read %s\n", coords_path);
    return 1;
  }
  if (coords_c < 3) {
    fprintf(stderr, "coords cols unexpected: %d\n", coords_c);
    free(coords);
    return 1;
  }

  vec3 *nodes = (vec3*)malloc((size_t)coords_r * sizeof(vec3));
  if (!nodes) { free(coords); return 1; }
  for (int i = 0; i < coords_r; i++) {
    nodes[i] = v3(coords[(size_t)i*(size_t)coords_c + 0],
                  coords[(size_t)i*(size_t)coords_c + 1],
                  coords[(size_t)i*(size_t)coords_c + 2]);
  }
  free(coords);

  int (*tris)[3] = NULL;
  int n_tris = 0;
  if (csv_parse_int_tris(conn_path, &tris, &n_tris) != 0) {
    fprintf(stderr, "failed to read %s\n", conn_path);
    free(nodes);
    return 1;
  }

  double *fx = NULL, *fy = NULL, *fz = NULL;
  int fr = 0, fc = 0;
  if (csv_parse_doubles(fx_path, &fx, &fr, &fc) != 0) { fprintf(stderr, "failed to read %s\n", fx_path); return 1; }
  int fr2=0, fc2=0;
  if (csv_parse_doubles(fy_path, &fy, &fr2, &fc2) != 0) { fprintf(stderr, "failed to read %s\n", fy_path); return 1; }
  int fr3=0, fc3=0;
  if (csv_parse_doubles(fz_path, &fz, &fr3, &fc3) != 0) { fprintf(stderr, "failed to read %s\n", fz_path); return 1; }
  if (fr != coords_r || fr2 != coords_r || fr3 != coords_r || fc < 9 || fc2 < 9 || fc3 < 9) {
    fprintf(stderr, "field dims unexpected\n");
    return 1;
  }

  int timestep = 8;
  double *fx8 = (double*)malloc((size_t)coords_r * sizeof(double));
  double *fy8 = (double*)malloc((size_t)coords_r * sizeof(double));
  double *fz8 = (double*)malloc((size_t)coords_r * sizeof(double));
  if (!fx8 || !fy8 || !fz8) return 1;
  for (int i = 0; i < coords_r; i++) {
    fx8[i] = fx[(size_t)i*(size_t)fc + (size_t)timestep];
    fy8[i] = fy[(size_t)i*(size_t)fc2 + (size_t)timestep];
    fz8[i] = fz[(size_t)i*(size_t)fc3 + (size_t)timestep];
  }
  free(fx); free(fy); free(fz);

  camera cam;
  cam.width = 250;
  cam.height = 400;
  cam.pixel_size_x = 5.3e-6;
  cam.pixel_size_y = 5.3e-6;
  cam.focal_length = 50.0e-3;
  cam.world_to_cam.m[0][0] = 8.660e-1; cam.world_to_cam.m[0][1] = -0.000e0; cam.world_to_cam.m[0][2] = 5.000e-1;
  cam.world_to_cam.m[1][0] = 8.682e-2; cam.world_to_cam.m[1][1] = 9.848e-1; cam.world_to_cam.m[1][2] = -1.504e-1;
  cam.world_to_cam.m[2][0] = -4.924e-1; cam.world_to_cam.m[2][1] = 1.736e-1; cam.world_to_cam.m[2][2] = 8.529e-1;
  cam.cam_pos = v3(-2.231e-1, 8.794e-2, 3.976e-1);
  cam.roi_center = v3(5.000e-3, 7.500e-3, 2.500e-3);
  cam.roi_img_offset = v2(0.0, 0.0);

  {
    double sx, sy, zc;
    project_point(&cam, cam.roi_center, &sx, &sy, &zc);
    double cx = ((double)cam.width) * 0.5;
    double cy = ((double)cam.height) * 0.5;
    cam.roi_img_offset = v2(sx - cx, sy - cy);
  }

  struct timespec t0, t1;
  if (clock_gettime(CLOCK_MONOTONIC, &t0) != 0) {
    fprintf(stderr, "clock_gettime failed\n");
    return 1;
  }

  if (render_field("raster-output/raster_one_field0_frame8.csv", "raster-output/raster_one_field0_frame8.ppm",
                   &cam, nodes, coords_r, tris, n_tris, fx8, 1) != 0) {
    fprintf(stderr, "render field0 failed\n");
    return 1;
  }
  if (render_field("raster-output/raster_one_field1_frame8.csv", "raster-output/raster_one_field1_frame8.ppm",
                   &cam, nodes, coords_r, tris, n_tris, fy8, 1) != 0) {
    fprintf(stderr, "render field1 failed\n");
    return 1;
  }
  if (render_field("raster-output/raster_one_field2_frame8.csv", "raster-output/raster_one_field2_frame8.ppm",
                   &cam, nodes, coords_r, tris, n_tris, fz8, 1) != 0) {
    fprintf(stderr, "render field2 failed\n");
    return 1;
  }

  if (clock_gettime(CLOCK_MONOTONIC, &t1) != 0) {
    fprintf(stderr, "clock_gettime failed\n");
    return 1;
  }
  long sec = (long)(t1.tv_sec - t0.tv_sec);
  long nsec = (long)(t1.tv_nsec - t0.tv_nsec);
  if (nsec < 0) { sec -= 1; nsec += 1000000000L; }
  double elapsed = (double)sec + (double)nsec * 1e-9;
  fprintf(stderr, "total render_field time: %.6f s (%.3f ms)\n", elapsed, elapsed * 1e3);

  free(fx8); free(fy8); free(fz8);
  free(tris);
  free(nodes);
  return 0;
}
