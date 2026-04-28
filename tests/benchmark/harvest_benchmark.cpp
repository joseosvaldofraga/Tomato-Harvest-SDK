// tests/benchmark/harvest_benchmark.cpp
//
// Microbenchmarks for the Tomato Harvest SDK using Google Benchmark.
// Measures end-to-end latency of the C++ vision pipeline.

#include <benchmark/benchmark.h>
#include "harvest_sdk.h"

#if HARVEST_OPENCV_AVAILABLE
#include <opencv2/core.hpp>
#include <opencv2/imgproc.hpp>

static void BM_HarvestAnalyze(benchmark::State& state) {
    int width = state.range(0);
    int height = state.range(1);

    // Create a mock RGB image for the requested resolution
    cv::Mat mock_img(height, width, CV_8UC3, cv::Scalar(50, 100, 50));
    
    // Draw 15 synthetic tomatoes (red circles) scattered around the image
    for (int i = 0; i < 15; ++i) {
        int x = (width / 15) * i + 50;
        int y = height / 2 + (i % 2 == 0 ? 50 : -50);
        cv::circle(mock_img, cv::Point(x, y), 45, cv::Scalar(255, 0, 0), cv::FILLED);
    }

    HarvestConfig cfg{};
    cfg.max_image_width = 1280; // Internal resize limit to prevent CPU thrashing on 4K
    HarvestSDK* sdk = harvest_sdk_create(cfg);

    // Benchmark loop
    for (auto _ : state) {
        ImageResult r = harvest_sdk_analyze(sdk, mock_img.data, mock_img.cols, mock_img.rows, 3);
        benchmark::DoNotOptimize(r);
    }

    harvest_sdk_destroy(sdk);
}

// Run benchmarks with standard resolutions: 720p, 1080p, 4K
BENCHMARK(BM_HarvestAnalyze)
    ->Args({1280, 720})
    ->Args({1920, 1080})
    ->Args({3840, 2160})
    ->Unit(benchmark::kMillisecond);

#else

static void BM_NoOp(benchmark::State& state) {
    for (auto _ : state) {
        benchmark::DoNotOptimize(1);
    }
}
BENCHMARK(BM_NoOp);

#endif // HARVEST_OPENCV_AVAILABLE

BENCHMARK_MAIN();
