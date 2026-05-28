// cpu_baseline.cpp — CPU reference for resize_bilinear_normalized

#include <vector>
#include <cmath>
#include <algorithm>

void cpu_baseline(const unsigned char* src, std::vector<float>& dst,
                  int src_w, int src_h, int src_stride,
                  int dst_w, int dst_h,
                  float mean_r, float mean_g, float mean_b,
                  float inv_std_r, float inv_std_g, float inv_std_b) {
    dst.resize(dst_w * dst_h * 3);

    for (int dy = 0; dy < dst_h; dy++) {
        for (int dx = 0; dx < dst_w; dx++) {
            float sy = ((float)dy + 0.5f) * (float)src_h / (float)dst_h - 0.5f;
            float sx = ((float)dx + 0.5f) * (float)src_w / (float)dst_w - 0.5f;

            int x0 = (int)std::floor(sx);
            int y0 = (int)std::floor(sy);
            int x1 = std::min(x0 + 1, src_w - 1);
            int y1 = std::min(y0 + 1, src_h - 1);
            x0 = std::max(x0, 0);
            y0 = std::max(y0, 0);

            float fx = sx - (float)x0;
            float fy = sy - (float)y0;

            int idx00 = y0 * src_stride + x0 * 3;
            int idx01 = y0 * src_stride + x1 * 3;
            int idx10 = y1 * src_stride + x0 * 3;
            int idx11 = y1 * src_stride + x1 * 3;

            float w00 = (1.0f - fx) * (1.0f - fy);
            float w01 = fx * (1.0f - fy);
            float w10 = (1.0f - fx) * fy;
            float w11 = fx * fy;

            int dst_idx = (dy * dst_w + dx) * 3;

            float r = (float)src[idx00] * w00 + (float)src[idx01] * w01
                    + (float)src[idx10] * w10 + (float)src[idx11] * w11;
            float g = (float)src[idx00+1] * w00 + (float)src[idx01+1] * w01
                    + (float)src[idx10+1] * w10 + (float)src[idx11+1] * w11;
            float b = (float)src[idx00+2] * w00 + (float)src[idx01+2] * w01
                    + (float)src[idx10+2] * w10 + (float)src[idx11+2] * w11;

            dst[dst_idx]     = (r / 255.0f - mean_r) * inv_std_r;
            dst[dst_idx + 1] = (g / 255.0f - mean_g) * inv_std_g;
            dst[dst_idx + 2] = (b / 255.0f - mean_b) * inv_std_b;
        }
    }
}
