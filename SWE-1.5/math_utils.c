#include "math_utils.h"

// Vector operations
Vec3 vec3_create(double x, double y, double z) {
    Vec3 v = {x, y, z};
    return v;
}

Vec3 vec3_add(Vec3 a, Vec3 b) {
    return vec3_create(a.x + b.x, a.y + b.y, a.z + b.z);
}

Vec3 vec3_sub(Vec3 a, Vec3 b) {
    return vec3_create(a.x - b.x, a.y - b.y, a.z - b.z);
}

Vec3 vec3_mul(Vec3 v, double s) {
    return vec3_create(v.x * s, v.y * s, v.z * s);
}

Vec3 vec3_div(Vec3 v, double s) {
    return vec3_create(v.x / s, v.y / s, v.z / s);
}

double vec3_dot(Vec3 a, Vec3 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

Vec3 vec3_cross(Vec3 a, Vec3 b) {
    return vec3_create(
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x
    );
}

double vec3_length(Vec3 v) {
    return sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
}

Vec3 vec3_normalize(Vec3 v) {
    double len = vec3_length(v);
    if (len == 0.0) return vec3_create(0, 0, 0);
    return vec3_div(v, len);
}

// Matrix operations
Mat3 mat3_identity() {
    Mat3 m = {{{0}}};
    m.m[0][0] = m.m[1][1] = m.m[2][2] = 1.0;
    return m;
}

Mat3 mat3_multiply(Mat3 a, Mat3 b) {
    Mat3 result = {{{0}}};
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            for (int k = 0; k < 3; k++) {
                result.m[i][j] += a.m[i][k] * b.m[k][j];
            }
        }
    }
    return result;
}

Vec3 mat3_vec3_multiply(Mat3 m, Vec3 v) {
    return vec3_create(
        m.m[0][0] * v.x + m.m[0][1] * v.y + m.m[0][2] * v.z,
        m.m[1][0] * v.x + m.m[1][1] * v.y + m.m[1][2] * v.z,
        m.m[2][0] * v.x + m.m[2][1] * v.y + m.m[2][2] * v.z
    );
}

Mat3 mat3_transpose(Mat3 m) {
    Mat3 result;
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            result.m[i][j] = m.m[j][i];
        }
    }
    return result;
}

double mat3_determinant(Mat3 m) {
    return m.m[0][0] * (m.m[1][1] * m.m[2][2] - m.m[1][2] * m.m[2][1]) -
           m.m[0][1] * (m.m[1][0] * m.m[2][2] - m.m[1][2] * m.m[2][0]) +
           m.m[0][2] * (m.m[1][0] * m.m[2][1] - m.m[1][1] * m.m[2][0]);
}

Mat4 mat4_identity() {
    Mat4 m = {{{0}}};
    m.m[0][0] = m.m[1][1] = m.m[2][2] = m.m[3][3] = 1.0;
    return m;
}

Mat4 mat4_multiply(Mat4 a, Mat4 b) {
    Mat4 result = {{{0}}};
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            for (int k = 0; k < 4; k++) {
                result.m[i][j] += a.m[i][k] * b.m[k][j];
            }
        }
    }
    return result;
}

Vec3 mat4_vec3_multiply(Mat4 m, Vec3 v) {
    double w = m.m[3][0] * v.x + m.m[3][1] * v.y + m.m[3][2] * v.z + m.m[3][3];
    return vec3_create(
        (m.m[0][0] * v.x + m.m[0][1] * v.y + m.m[0][2] * v.z + m.m[0][3]) / w,
        (m.m[1][0] * v.x + m.m[1][1] * v.y + m.m[1][2] * v.z + m.m[1][3]) / w,
        (m.m[2][0] * v.x + m.m[2][1] * v.y + m.m[2][2] * v.z + m.m[2][3]) / w
    );
}

Mat4 mat4_transpose(Mat4 m) {
    Mat4 result;
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            result.m[i][j] = m.m[j][i];
        }
    }
    return result;
}

double mat4_determinant(Mat4 m) {
    // Simplified 4x4 determinant calculation
    double det = 0.0;
    for (int i = 0; i < 4; i++) {
        double minor[3][3];
        for (int j = 0; j < 3; j++) {
            for (int k = 0; k < 3; k++) {
                int row = (j < i) ? j : j + 1;
                int col = (k < i) ? k : k + 1;
                minor[j][k] = m.m[row][col];
            }
        }
        double minor_det = minor[0][0] * (minor[1][1] * minor[2][2] - minor[1][2] * minor[2][1]) -
                          minor[0][1] * (minor[1][0] * minor[2][2] - minor[1][2] * minor[2][0]) +
                          minor[0][2] * (minor[1][0] * minor[2][1] - minor[1][1] * minor[2][0]);
        det += (i % 2 == 0 ? 1.0 : -1.0) * m.m[0][i] * minor_det;
    }
    return det;
}

// Camera operations
Vec3 world_to_camera(Vec3 world_pos, Mat3 world_to_cam_mat) {
    return mat3_vec3_multiply(world_to_cam_mat, world_pos);
}

Vec3 camera_to_screen(Vec3 cam_pos, double focal_length, double pixel_size_x, double pixel_size_y, int width, int height) {
    // Perspective projection
    if (cam_pos.z <= 0.0) {
        return vec3_create(-1, -1, -1); // Behind camera
    }
    
    double screen_x = (focal_length * cam_pos.x / cam_pos.z) / pixel_size_x + width / 2.0;
    double screen_y = (focal_length * cam_pos.y / cam_pos.z) / pixel_size_y + height / 2.0;
    
    return vec3_create(screen_x, screen_y, cam_pos.z);
}

// Triangle operations
double triangle_area(Triangle tri) {
    Vec3 v0 = tri.vertices[0];
    Vec3 v1 = tri.vertices[1];
    Vec3 v2 = tri.vertices[2];
    
    Vec3 edge1 = vec3_sub(v1, v0);
    Vec3 edge2 = vec3_sub(v2, v0);
    Vec3 cross = vec3_cross(edge1, edge2);
    
    return vec3_length(cross) * 0.5;
}

int triangle_contains_point(Triangle tri, Vec3 p) {
    Vec3 v0 = tri.vertices[0];
    Vec3 v1 = tri.vertices[1];
    Vec3 v2 = tri.vertices[2];
    
    Vec3 bary = triangle_barycentric(tri, p);
    
    return (bary.x >= 0.0 && bary.y >= 0.0 && bary.z >= 0.0 &&
            bary.x <= 1.0 && bary.y <= 1.0 && bary.z <= 1.0);
}

Vec3 triangle_barycentric(Triangle tri, Vec3 p) {
    Vec3 v0 = tri.vertices[0];
    Vec3 v1 = tri.vertices[1];
    Vec3 v2 = tri.vertices[2];
    
    Vec3 v0v1 = vec3_sub(v1, v0);
    Vec3 v0v2 = vec3_sub(v2, v0);
    Vec3 v0p = vec3_sub(p, v0);
    
    double d00 = vec3_dot(v0v1, v0v1);
    double d01 = vec3_dot(v0v1, v0v2);
    double d11 = vec3_dot(v0v2, v0v2);
    double d20 = vec3_dot(v0p, v0v1);
    double d21 = vec3_dot(v0p, v0v2);
    
    double denom = d00 * d11 - d01 * d01;
    if (fabs(denom) < 1e-10) {
        return vec3_create(1.0, 0.0, 0.0); // Degenerate triangle
    }
    
    double v = (d11 * d20 - d01 * d21) / denom;
    double w = (d00 * d21 - d01 * d20) / denom;
    double u = 1.0 - v - w;
    
    return vec3_create(u, v, w);
}
