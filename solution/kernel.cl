// ============================================================
// kernel.cl — resize_bilinear_normalized
// BEST: 1D NDRange + uchar4 vload4 + float3 vstore3
// ============================================================

__kernel void resize_bilinear_normalized(
    __global const uchar* __restrict src,
    __global float* __restrict dst,
    const int src_width,
    const int src_height,
    const int src_stride,
    const int dst_width,
    const int dst_height,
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

    int x0 = convert_int_rtn(sx);
    int y0 = convert_int_rtn(sy);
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

    uchar4 v00 = vload4(0, src + row0 + cx0);
    uchar4 v01 = vload4(0, src + row0 + cx1);
    uchar4 v10 = vload4(0, src + row1 + cx0);
    uchar4 v11 = vload4(0, src + row1 + cx1);

    float4 f00 = convert_float4(v00);
    float4 f01 = convert_float4(v01);
    float4 f10 = convert_float4(v10);
    float4 f11 = convert_float4(v11);

    float4 result = f00 * w00 + f01 * w01 + f10 * w10 + f11 * w11;

    float3 out;
    out.x = mad(result.x, norm_scale_r, norm_bias_r);
    out.y = mad(result.y, norm_scale_g, norm_bias_g);
    out.z = mad(result.z, norm_scale_b, norm_bias_b);
    vstore3(out, idx, dst);
}
