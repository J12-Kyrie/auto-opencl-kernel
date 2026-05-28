// ============================================================
// kernel.cl — resize_bilinear_normalized
// Exp 11: __restrict + #pragma unroll + explicit hints
// ============================================================

__kernel void resize_bilinear_normalized(
    __global const uchar* __restrict src,
    __global float* __restrict dst,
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
    const float scale_x,
    const float scale_y,
    const float norm_scale_r,
    const float norm_scale_g,
    const float norm_scale_b,
    const float norm_bias_r,
    const float norm_bias_g,
    const float norm_bias_b
)
{
    int idx = get_global_id(0);
    if (idx >= dst_width * dst_height) return;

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

    float omp_fx = 1.0f - fx;
    float omp_fy = 1.0f - fy;

    float w00 = omp_fx * omp_fy;
    float w01 = fx * omp_fy;
    float w10 = omp_fx * fy;
    float w11 = fx * fy;

    int row0 = y0 * src_stride;
    int row1 = y1 * src_stride;
    int cx0 = x0 * 3;
    int cx1 = x1 * 3;

    int s00 = row0 + cx0;
    int s01 = row0 + cx1;
    int s10 = row1 + cx0;
    int s11 = row1 + cx1;

    #pragma unroll
    for (int c = 0; c < 3; c++) {
        float v = (float)src[s00+c] * w00 + (float)src[s01+c] * w01
                + (float)src[s10+c] * w10 + (float)src[s11+c] * w11;
        float scale = (c == 0) ? norm_scale_r : (c == 1) ? norm_scale_g : norm_scale_b;
        float bias  = (c == 0) ? norm_bias_r  : (c == 1) ? norm_bias_g  : norm_bias_b;
        dst[idx * 3 + c] = v * scale + bias;
    }
}
