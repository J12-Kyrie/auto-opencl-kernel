// ============================================================
// benchmark.cpp — CPU vs GPU comparison for resize_bilinear_normalized
// Build: cmake ../host && make -j$(nproc)
// Run:   ./benchmark [--quick|--stride|--full] [--output bench.log]
// ============================================================

#include <CL/cl.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <vector>
#include <string>
#include <chrono>
#include <fstream>
#include <sstream>

#define CL_CHECK(call, msg) do { \
    cl_int e = (call); \
    if (e != CL_SUCCESS) { fprintf(stderr, "CL Error %d: %s\n", e, msg); return false; } \
} while(0)

static float readGpuTemp() {
    const char* zones[] = {
        "/sys/class/thermal/thermal_zone0/temp",
        "/sys/class/thermal/thermal_zone1/temp",
        "/sys/class/thermal/thermal_zone5/temp",
    };
    for (const char* z : zones) {
        std::ifstream f(z);
        if (f.is_open()) {
            int temp_mc; f >> temp_mc;
            return temp_mc / 1000.0f;
        }
    }
    return -1.0f;
}

struct ProblemSize {
    int src_w, src_h, src_stride;
    int dst_w, dst_h;
};

static const ProblemSize QUICK[] = {
    {320, 240, 960, 448, 448},
    {1920, 1080, 5760, 448, 448},
};
static const int QUICK_N = 2;

static const ProblemSize STRIDE[] = {
    {320, 240, 960, 448, 448},
    {640, 480, 1920, 448, 448},
    {1280, 720, 3840, 448, 448},
    {1920, 1080, 5760, 448, 448},
};
static const int STRIDE_N = 4;

static const ProblemSize FULL[] = {
    {320, 240, 960, 448, 448},
    {640, 480, 1920, 448, 448},
    {1280, 720, 3840, 448, 448},
    {1920, 1080, 5760, 448, 448},
};
static const int FULL_N = 4;

static const float MEAN_R = 0.485f, MEAN_G = 0.456f, MEAN_B = 0.406f;
static const float INV_STD_R = 4.367f, INV_STD_G = 4.464f, INV_STD_B = 4.444f;

static bool initOpenCL(cl_platform_id* plat, cl_device_id* dev,
                       cl_context* ctx, cl_command_queue* q) {
    cl_platform_id platforms[4]; cl_uint nplat;
    CL_CHECK(clGetPlatformIDs(4, platforms, &nplat), "getPlatformIDs");
    if (nplat == 0) { fprintf(stderr, "No OpenCL platforms\n"); return false; }
    *plat = platforms[0];
    cl_device_id devices[4]; cl_uint ndev;
    CL_CHECK(clGetDeviceIDs(*plat, CL_DEVICE_TYPE_GPU, 4, devices, &ndev), "getDeviceIDs(GPU)");
    if (ndev == 0)
        CL_CHECK(clGetDeviceIDs(*plat, CL_DEVICE_TYPE_DEFAULT, 4, devices, &ndev), "getDeviceIDs(DEFAULT)");
    if (ndev == 0) { fprintf(stderr, "No OpenCL devices\n"); return false; }
    *dev = devices[0];
    char name[256]; size_t wgs;
    clGetDeviceInfo(*dev, CL_DEVICE_NAME, 256, name, NULL);
    clGetDeviceInfo(*dev, CL_DEVICE_MAX_WORK_GROUP_SIZE, sizeof(size_t), &wgs, NULL);
    fprintf(stdout, "Device: %s | Max WG: %zu\n", name, wgs);
    cl_int err;
    *ctx = clCreateContext(NULL, 1, dev, NULL, NULL, &err);
    CL_CHECK(err, "createContext");
    cl_queue_properties q_props[] = {CL_QUEUE_PROPERTIES, CL_QUEUE_PROFILING_ENABLE, 0};
    *q = clCreateCommandQueueWithProperties(*ctx, *dev, q_props, &err);
    CL_CHECK(err, "createCommandQueue");
    return true;
}

static bool buildProgram(cl_context ctx, cl_device_id dev, cl_program* prog,
                         const char* kernel_path) {
    std::ifstream f(kernel_path);
    if (!f.is_open()) { fprintf(stderr, "Cannot open kernel: %s\n", kernel_path); return false; }
    std::string src((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    const char* csrc = src.c_str();
    size_t slen = src.size();
    cl_int err;
    *prog = clCreateProgramWithSource(ctx, 1, &csrc, &slen, &err);
    CL_CHECK(err, "createProgram");
    err = clBuildProgram(*prog, 1, &dev, "-cl-fast-relaxed-math -cl-mad-enable", NULL, NULL);
    if (err != CL_SUCCESS) {
        size_t log_sz;
        clGetProgramBuildInfo(*prog, dev, CL_PROGRAM_BUILD_LOG, 0, NULL, &log_sz);
        std::vector<char> log(log_sz + 1);
        clGetProgramBuildInfo(*prog, dev, CL_PROGRAM_BUILD_LOG, log_sz, log.data(), NULL);
        fprintf(stderr, "Build error:\n%s\n", log.data());
        return false;
    }
    return true;
}

extern void cpu_baseline(const unsigned char* src, std::vector<float>& dst,
                         int src_w, int src_h, int src_stride,
                         int dst_w, int dst_h,
                         float mean_r, float mean_g, float mean_b,
                         float inv_std_r, float inv_std_g, float inv_std_b);

int main(int argc, char** argv) {
    const char* kernel_path = KERNEL_PATH;
    int mode = 1;  // default: stride (all 4 resolutions)
    const char* output_file = nullptr;

    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--quick")) mode = 0;
        else if (!strcmp(argv[i], "--stride")) mode = 1;
        else if (!strcmp(argv[i], "--full")) mode = 2;
        else if (!strcmp(argv[i], "--output") && i+1 < argc) output_file = argv[++i];
        else if (!strcmp(argv[i], "--kernel") && i+1 < argc) kernel_path = argv[++i];
    }

    const ProblemSize* sizes;
    int n_sizes;
    if (mode == 0) { sizes = QUICK; n_sizes = QUICK_N; }
    else if (mode == 1) { sizes = STRIDE; n_sizes = STRIDE_N; }
    else { sizes = FULL; n_sizes = FULL_N; }

    cl_platform_id plat; cl_device_id dev; cl_context ctx; cl_command_queue queue; cl_program prog;
    if (!initOpenCL(&plat, &dev, &ctx, &queue)) return 1;
    if (!buildProgram(ctx, dev, &prog, kernel_path)) return 1;

    cl_int err;
    cl_kernel kernel = clCreateKernel(prog, "resize_bilinear_normalized", &err);
    if (err != CL_SUCCESS) {
        fprintf(stderr, "Failed to create kernel (err %d)\n", err);
        return 1;
    }

    FILE* out = output_file ? fopen(output_file, "w") : stdout;
    fprintf(out, "# CPU vs GPU Benchmark — resize_bilinear_normalized\n");
    fprintf(out, "# Device: Adreno 663 (QCS9075)\n");
    fprintf(out, "# Mode: %s\n", mode == 0 ? "quick" : (mode == 1 ? "stride" : "full"));
    float temp_before = readGpuTemp();
    fprintf(out, "# GPU Temp: %.1fC\n", temp_before);
    fprintf(out, "\n");
    fprintf(out, "%-48s %10s %10s %10s %8s %10s\n",
            "ProblemSize", "CPU_ms", "GPU_ms", "Speedup", "Correct", "Stdev_ms");
    fprintf(out, "%s\n", std::string(106, '-').c_str());

    bool all_pass = true;

    for (int si = 0; si < n_sizes; si++) {
        const ProblemSize& ps = sizes[si];
        size_t src_bytes = (size_t)ps.src_stride * ps.src_h;
        size_t dst_bytes = (size_t)ps.dst_w * ps.dst_h * 3 * sizeof(float);

        cl_mem src_buf = clCreateBuffer(ctx, CL_MEM_READ_ONLY, src_bytes, NULL, &err);
        if (err != CL_SUCCESS) { fprintf(stderr, "src buf alloc fail\n"); all_pass = false; continue; }
        cl_mem dst_buf = clCreateBuffer(ctx, CL_MEM_WRITE_ONLY, dst_bytes, NULL, &err);
        if (err != CL_SUCCESS) { fprintf(stderr, "dst buf alloc fail\n"); clReleaseMemObject(src_buf); all_pass = false; continue; }

        float sx = (float)ps.src_w / (float)ps.dst_w;
        float sy = (float)ps.src_h / (float)ps.dst_h;
        float nsr = INV_STD_R / 255.0f, nsg = INV_STD_G / 255.0f, nsb = INV_STD_B / 255.0f;
        float nbr = -MEAN_R * INV_STD_R, nbg = -MEAN_G * INV_STD_G, nbb = -MEAN_B * INV_STD_B;
        clSetKernelArg(kernel, 0, sizeof(cl_mem), &src_buf);
        clSetKernelArg(kernel, 1, sizeof(cl_mem), &dst_buf);
        clSetKernelArg(kernel, 2, sizeof(int), &ps.src_w);
        clSetKernelArg(kernel, 3, sizeof(int), &ps.src_h);
        clSetKernelArg(kernel, 4, sizeof(int), &ps.src_stride);
        clSetKernelArg(kernel, 5, sizeof(int), &ps.dst_w);
        clSetKernelArg(kernel, 6, sizeof(int), &ps.dst_h);
        clSetKernelArg(kernel, 7, sizeof(float), &sx);
        clSetKernelArg(kernel, 8, sizeof(float), &sy);
        clSetKernelArg(kernel, 9, sizeof(float), &nsr);
        clSetKernelArg(kernel, 10, sizeof(float), &nsg);
        clSetKernelArg(kernel, 11, sizeof(float), &nsb);
        clSetKernelArg(kernel, 12, sizeof(float), &nbr);
        clSetKernelArg(kernel, 13, sizeof(float), &nbg);
        clSetKernelArg(kernel, 14, sizeof(float), &nbb);

        std::vector<unsigned char> src_data(src_bytes);
        for (size_t i = 0; i < src_bytes; i++) src_data[i] = (unsigned char)(i & 0xFF);
        clEnqueueWriteBuffer(queue, src_buf, CL_TRUE, 0, src_bytes, src_data.data(), 0, NULL, NULL);

        size_t global_size = (size_t)ps.dst_w * (size_t)ps.dst_h;

        // ---- CPU Benchmark ----
        const int CPU_ITERS = 10;
        std::vector<float> cpu_out;
        double total_cpu = 0;
        for (int iter = 0; iter < CPU_ITERS; iter++) {
            auto t0 = std::chrono::high_resolution_clock::now();
            cpu_baseline(src_data.data(), cpu_out,
                         ps.src_w, ps.src_h, ps.src_stride,
                         ps.dst_w, ps.dst_h,
                         MEAN_R, MEAN_G, MEAN_B,
                         INV_STD_R, INV_STD_G, INV_STD_B);
            auto t1 = std::chrono::high_resolution_clock::now();
            total_cpu += std::chrono::duration<double, std::milli>(t1 - t0).count();
        }
        double avg_cpu = total_cpu / CPU_ITERS;

        // ---- GPU Benchmark ----
        // Warmup
        for (int w = 0; w < 10; w++) {
            size_t local_ws = 128;
            clEnqueueNDRangeKernel(queue, kernel, 1, NULL, &global_size, &local_ws, 0, NULL, NULL);
            clFinish(queue);
        }

        const int GPU_ITERS = 100;
        double total_gpu = 0;
        std::vector<double> iter_times; iter_times.reserve(GPU_ITERS);

        for (int iter = 0; iter < GPU_ITERS; iter++) {
            cl_event ev;
            size_t local_ws = 128;
            clEnqueueNDRangeKernel(queue, kernel, 1, NULL, &global_size, &local_ws, 0, NULL, &ev);
            clWaitForEvents(1, &ev);
            cl_ulong start, end;
            clGetEventProfilingInfo(ev, CL_PROFILING_COMMAND_START, sizeof(cl_ulong), &start, NULL);
            clGetEventProfilingInfo(ev, CL_PROFILING_COMMAND_END, sizeof(cl_ulong), &end, NULL);
            double kernel_ms = (end - start) / 1e6;
            total_gpu += kernel_ms;
            iter_times.push_back(kernel_ms);
            clReleaseEvent(ev);
        }

        double avg_gpu = total_gpu / GPU_ITERS;
        double sum_sq = 0;
        for (double t : iter_times) { double d = t - avg_gpu; sum_sq += d * d; }
        double stdev = std::sqrt(sum_sq / GPU_ITERS);

        // ---- Correctness Check ----
        bool correct = true;
        {
            std::vector<float> gpu_out(dst_bytes / sizeof(float));
            clEnqueueReadBuffer(queue, dst_buf, CL_TRUE, 0, dst_bytes, gpu_out.data(), 0, NULL, NULL);

            float max_diff = 0;
            size_t count = gpu_out.size();
            for (size_t i = 0; i < count; i++) {
                float d = fabsf(gpu_out[i] - cpu_out[i]);
                if (d > max_diff) max_diff = d;
            }
            correct = (max_diff < 0.01f);
            if (!correct)
                fprintf(stderr, "Correctness FAIL [%dx%d->%dx%d]: max_diff=%.6f\n",
                        ps.src_w, ps.src_h, ps.dst_w, ps.dst_h, max_diff);
        }

        if (!correct) all_pass = false;

        double speedup = avg_cpu / avg_gpu;

        char label[64];
        snprintf(label, sizeof(label), "%dx%d_src_stride=%d_to_%dx%d",
                 ps.src_w, ps.src_h, ps.src_stride, ps.dst_w, ps.dst_h);
        fprintf(out, "%-48s %10.3f %10.3f %8.1fx %10s %10.3f\n",
                label, avg_cpu, avg_gpu, speedup, correct ? "PASS" : "FAIL", stdev);

        clReleaseMemObject(src_buf);
        clReleaseMemObject(dst_buf);
    }

    fprintf(out, "%s\n", std::string(106, '-').c_str());
    fprintf(out, "# Overall: %s\n", all_pass ? "PASS" : "FAIL");

    if (output_file) { fclose(out); fprintf(stdout, "Results written to %s\n", output_file); }

    clReleaseKernel(kernel);
    clReleaseProgram(prog); clReleaseCommandQueue(queue); clReleaseContext(ctx);
    return all_pass ? 0 : 1;
}
