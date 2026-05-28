// ============================================================
// kernel.cl — resize_bilinear_normalized
// Exp 10: Precomputed scale factors as kernel args
// ============================================================

__kernel void resize_bilinear_normalized(
    __global const uchar* src,
    __global float* dst,
    const int src_width,
    const int src_height,
    const int src_stride,
    const int dst_width,
    const int dst_height,
    const float mean_r,
    const float mean_g,
    const float mean_b,
    const float inv_std_r,
    const float inv_std_g,
    const float inv_std_b,
    const float scale_x,    // src_width / dst_width
    const float scale_y,    // src_height / dst_height
    const float norm_scale_r, // inv_std_r / 255.0f
    const float norm_scale_g, // inv_std_g / 255.0f
    const float norm_scale_b, // inv_std_b / 255.0f
    const float norm_bias_r,  // -mean_r * inv_std_r
    const float norm_bias_g,  // -mean_g * inv_std_g
    const float norm_bias_b   // -mean_b * inv_std_b
)
{
    int idx = get_global_id(0);
    int total = dst_width * dst_height;
    if (idx >= total) return;

    int dy = idx / dst_width;
    int dx = idx - dy * dst_width;

    float sy = mad((float)dy + 0.5f, scale_y, -0.5f);
    float sx = mad((float)dx + 0.5f, scale_x, -0.5f);

    int x0 = (int)floor(sx);
    int y0 = (int)floor(sy);
    int x1 = min(x0 + 1, src_width - 1);
    int y1 = min(y0 + 1, src_height - 1);
    x0 = max(x0, 0);
    y0 = max(y0, 0);

    float fx = sx - (float)x0;
    float fy = sy - (float)y0;

    float w00 = (1.0f - fx) * (1.0f - fy);
    float w01 = fx * (1.0f - fy);
    float w10 = (1.0f - fx) * fy;
    float w11 = fx * fy;

    int idx00 = y0 * src_stride + x0 * 3;
    int idx01 = y0 * src_stride + x1 * 3;
    int idx10 = y1 * src_stride + x0 * 3;
    int idx11 = y1 * src_stride + x1 * 3;

    float r = (float)src[idx00] * w00 + (float)src[idx01] * w01
            + (float)src[idx10] * w10 + (float)src[idx11] * w11;
    float g = (float)src[idx00+1] * w00 + (float)src[idx01+1] * w01
            + (float)src[idx10+1] * w10 + (float)src[idx11+1] * w11;
    float b = (float)src[idx00+2] * w00 + (float)src[idx01+2] * w01
            + (float)src[idx10+2] * w10 + (float)src[idx11+2] * w11;

    int dst_idx = idx * 3;
    dst[dst_idx]     = r * norm_scale_r + norm_bias_r;
    dst[dst_idx + 1] = g * norm_scale_g + norm_bias_g;
    dst[dst_idx + 2] = b * norm_scale_b + norm_bias_b;
}
