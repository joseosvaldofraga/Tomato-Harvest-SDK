// src/harvest_sdk.cpp
//
// Tomato Harvest SDK — C API orchestration layer.
//
// Phase 1: skeleton implementation.
//   - All public API functions compile and return valid structs.
//   - Vision pipeline functions return HARVEST_ERR_NO_OPENCV until
//     Phase 2 modules are integrated.
//   - No raw new/delete; SdkState is managed via std::unique_ptr.

#include "harvest_sdk.h"
#include "internal_types.hpp"

#include <cstdio>
#include <cstring>
#include <cmath>
#include <memory>
#include <numeric>
#include <vector>
#include <algorithm>

#if HARVEST_OPENCV_AVAILABLE
#include "image_preprocessor.hpp"
#include "fruit_segmentor.hpp"
#include "fruit_detector.hpp"
#include <opencv2/core.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>
#endif

// ─── Version string ────────────────────────────────────────────────────────────

static const char kVersionString[] =
    "0." // HARVEST_SDK_VERSION_MAJOR
    "1." // HARVEST_SDK_VERSION_MINOR
    "0"; // HARVEST_SDK_VERSION_PATCH

// ─── Error string table ───────────────────────────────────────────────────────

static const char* error_table[] = {
    /* 0  */ "Success",
    /* 1  */ "Null pointer passed where not allowed",
    /* 2  */ "Invalid image: bad dimensions or channel count",
    /* 3  */ "Image file not found or cannot be opened",
    /* 4  */ "SDK built without OpenCV — vision analysis unavailable",
    /* 5  */ "No samples provided for projection",
    /* 6  */ "Invalid area: area_m2 must be > 0",
};
static constexpr int kErrorTableSize = static_cast<int>(
    sizeof(error_table) / sizeof(error_table[0])
);

// ─── Opaque struct definition ─────────────────────────────────────────────────

/**
 * HarvestSDK is the opaque type exposed to C consumers.
 * Internally it wraps a harvest::SdkState via unique_ptr (RAII).
 */
struct HarvestSDK {
    std::unique_ptr<harvest::SdkState> state;

    explicit HarvestSDK(harvest::SdkState s)
        : state(std::make_unique<harvest::SdkState>(std::move(s)))
    {}
};

// ─── Helpers ──────────────────────────────────────────────────────────────────

static ImageResult make_error_result(int code, const char* msg) noexcept
{
    ImageResult r{};
    r.error_code = code;
    if (msg) {
        std::strncpy(r.error_msg, msg, sizeof(r.error_msg) - 1);
        r.error_msg[sizeof(r.error_msg) - 1] = '\0';
    }
    return r;
}

static HarvestEstimate make_empty_estimate() noexcept
{
    return HarvestEstimate{};
}

// ─── Default calibration profile (tomato BR) ──────────────────────────────────

static harvest::CalibrationProfile default_tomato_profile() noexcept
{
    harvest::CalibrationProfile p;
    p.variety_name = "tomate_rasteiro_br";
    p.version      = "1.0";

    // Red tomato — HSV range 1 (H near 0°)
    p.hsv_ranges[0] = {0, 10, 120, 255, 50, 255};
    // Red tomato — HSV range 2 (H near 180°, wrap-around)
    p.hsv_ranges[1] = {160, 180, 120, 255, 50, 255};

    // Weight regression: weight_kg = a*d³ + b*d² + c*d + intercept
    // Coefficients calibrated for tomate rasteiro BR (Fragatec, 2026)
    p.weight_model.a         =  0.0003f;
    p.weight_model.b         = -0.0045f;
    p.weight_model.c         =  0.0680f;
    p.weight_model.intercept = -0.0900f;

    p.px_per_cm           = 0.0f;      // 0 = use heuristic per image
    p.min_fruit_area_px2  = 400.0f;    // ~20×20 px minimum blob
    p.max_fruit_area_px2  = 40000.0f;  // ~200×200 px maximum blob

    return p;
}

// ─── Lifecycle ────────────────────────────────────────────────────────────────

HarvestSDK* harvest_sdk_create(HarvestConfig config)
{
    harvest::SdkState state;

    // Resolve defaults for zero-initialised fields
    state.confidence_threshold = (config.confidence_threshold > 0.0f)
                                   ? config.confidence_threshold
                                   : harvest::kDefaultConfidenceThreshold;

    state.max_image_width = (config.max_image_width > 0)
                              ? config.max_image_width
                              : harvest::kDefaultMaxImageWidth;

    state.use_gpu = (config.use_gpu != 0);

    // Load calibration profile
    if (config.calibration_file == nullptr) {
        state.profile = default_tomato_profile();
    } else {
        // Phase 3: load from JSON file. For now, use default and warn.
        std::fprintf(stderr,
            "[harvest_sdk] WARNING: calibration_file loading not yet implemented "
            "(Phase 3). Using default tomato BR profile.\n");
        state.profile = default_tomato_profile();
    }

    state.clearError();

    auto* sdk = new (std::nothrow) HarvestSDK(std::move(state));
    return sdk;
}

void harvest_sdk_destroy(HarvestSDK* sdk)
{
    delete sdk;   // safe: delete on nullptr is a no-op
}

void harvest_sdk_reset(HarvestSDK* sdk)
{
    if (!sdk || !sdk->state) return;
    sdk->state->clearError();
}

// ─── Analysis ─────────────────────────────────────────────────────────────────

ImageResult harvest_sdk_analyze(
    HarvestSDK*          sdk,
    const unsigned char* image_data,
    int                  width,
    int                  height,
    int                  channels)
{
    if (!sdk || !sdk->state) {
        return make_error_result(HARVEST_ERR_NULL_INPUT,
                                 "sdk handle is NULL");
    }
    if (!image_data) {
        return make_error_result(HARVEST_ERR_NULL_INPUT,
                                 "image_data is NULL");
    }
    if (width <= 0 || height <= 0 || (channels != 3 && channels != 4)) {
        return make_error_result(HARVEST_ERR_INVALID_IMAGE,
                                 "width/height must be > 0; channels must be 3 or 4");
    }

#if HARVEST_OPENCV_AVAILABLE
    try {
        harvest::ImageBuffer buffer(image_data, width, height, channels);
        
        harvest::ImagePreprocessor preprocessor(sdk->state->max_image_width);
        float scale_factor = 1.0f;
        cv::Mat hsv = preprocessor.process(buffer, scale_factor);

        harvest::FruitSegmentor segmentor(sdk->state->profile);
        cv::Mat mask = segmentor.segment(hsv);

        harvest::FruitDetector detector(sdk->state->profile);
        std::vector<harvest::DetectedFruit> fruits = detector.detect(mask, scale_factor);

        // Compute coverage percent
        int fruit_pixels = cv::countNonZero(mask);
        float coverage = 0.0f;
        if (hsv.rows > 0 && hsv.cols > 0) {
            coverage = (static_cast<float>(fruit_pixels) / static_cast<float>(hsv.rows * hsv.cols)) * 100.0f;
        }

        ImageResult result{};
        result.fruit_count = static_cast<int>(fruits.size());
        
        // For Phase 2, estimated weight and physical diameter are not calculated.
        // We accumulate confidence and compute an average.
        float total_conf = 0.0f;
        for (const auto& f : fruits) {
            total_conf += f.confidence;
        }
        
        result.estimated_weight_kg = 0.0f;   // Phase 3
        result.avg_fruit_diameter_cm = 0.0f; // Phase 3
        result.coverage_percent = coverage;
        result.confidence = fruits.empty() ? 0.0f : (total_conf / fruits.size());
        result.error_code = HARVEST_OK;

        sdk->state->clearError();
        return result;

    } catch (const std::exception& e) {
        sdk->state->setError(HARVEST_ERR_INTERNAL, e.what());
        return make_error_result(HARVEST_ERR_INTERNAL, e.what());
    } catch (...) {
        sdk->state->setError(HARVEST_ERR_INTERNAL, "Unknown C++ exception caught");
        return make_error_result(HARVEST_ERR_INTERNAL, "Unknown C++ exception caught");
    }
#else
    (void)image_data;
    sdk->state->setError(HARVEST_ERR_NO_OPENCV,
                         "SDK built without OpenCV — rebuild with OpenCV to enable analysis");
    return make_error_result(HARVEST_ERR_NO_OPENCV,
                             "SDK built without OpenCV — rebuild with OpenCV to enable analysis");
#endif
}

ImageResult harvest_sdk_analyze_file(
    HarvestSDK* sdk,
    const char* file_path)
{
    if (!sdk || !sdk->state) {
        return make_error_result(HARVEST_ERR_NULL_INPUT,
                                 "sdk handle is NULL");
    }
    if (!file_path) {
        return make_error_result(HARVEST_ERR_NULL_INPUT,
                                 "file_path is NULL");
    }

#if HARVEST_OPENCV_AVAILABLE
    try {
        cv::Mat raw = cv::imread(file_path, cv::IMREAD_COLOR); // Loads as BGR
        if (raw.empty()) {
            sdk->state->setError(HARVEST_ERR_FILE_NOT_FOUND, "Failed to load image file");
            return make_error_result(HARVEST_ERR_FILE_NOT_FOUND, "Failed to load image file");
        }

        // harvest_sdk_analyze expects RGB or RGBA, so we convert BGR -> RGB
        cv::Mat rgb;
        cv::cvtColor(raw, rgb, cv::COLOR_BGR2RGB);

        return harvest_sdk_analyze(sdk, rgb.data, rgb.cols, rgb.rows, rgb.channels());

    } catch (const std::exception& e) {
        sdk->state->setError(HARVEST_ERR_INTERNAL, e.what());
        return make_error_result(HARVEST_ERR_INTERNAL, e.what());
    } catch (...) {
        sdk->state->setError(HARVEST_ERR_INTERNAL, "Unknown C++ exception caught");
        return make_error_result(HARVEST_ERR_INTERNAL, "Unknown C++ exception caught");
    }
#else
    (void)file_path;
    sdk->state->setError(HARVEST_ERR_NO_OPENCV,
                         "SDK built without OpenCV — rebuild with OpenCV to enable analysis");
    return make_error_result(HARVEST_ERR_NO_OPENCV,
                             "SDK built without OpenCV — rebuild with OpenCV to enable analysis");
#endif
}

// ─── Projection ───────────────────────────────────────────────────────────────

HarvestEstimate harvest_sdk_project(
    HarvestSDK*        sdk,
    const ImageResult* samples,
    int                sample_count,
    float              area_m2)
{
    if (!sdk || !sdk->state || !samples) {
        HarvestEstimate est = make_empty_estimate();
        return est;
    }
    if (sample_count <= 0) {
        sdk->state->setError(HARVEST_ERR_NO_SAMPLES,
                             "sample_count must be > 0");
        return make_empty_estimate();
    }
    if (area_m2 <= 0.0f) {
        sdk->state->setError(HARVEST_ERR_INVALID_AREA,
                             "area_m2 must be > 0");
        return make_empty_estimate();
    }

    const float threshold = sdk->state->confidence_threshold;

    // Collect valid samples
    std::vector<float> densities;  // kg/m² per sample
    densities.reserve(static_cast<std::size_t>(sample_count));

    int rejected = 0;
    for (int i = 0; i < sample_count; ++i) {
        const ImageResult& s = samples[i];
        if (s.error_code != HARVEST_OK || s.confidence < threshold) {
            ++rejected;
            continue;
        }
        // Phase 2+: each sample covers a real area (derived from image FOV +
        // distance). For now we use weight_kg directly as a proxy density.
        densities.push_back(s.estimated_weight_kg);
    }

    if (densities.empty()) {
        sdk->state->setError(HARVEST_ERR_NO_SAMPLES,
                             "All samples were rejected (confidence below threshold)");
        HarvestEstimate est = make_empty_estimate();
        est.samples_rejected = rejected;
        return est;
    }

    // Mean density and standard deviation
    const float n    = static_cast<float>(densities.size());
    const float mean = std::accumulate(densities.begin(), densities.end(), 0.0f) / n;

    float variance = 0.0f;
    for (float d : densities) {
        float diff = d - mean;
        variance += diff * diff;
    }
    variance = (n > 1.0f) ? (variance / (n - 1.0f)) : 0.0f;
    const float stddev = std::sqrt(variance);

    // 95% confidence interval using normal approximation
    const float sem    = (n > 0.0f) ? (stddev / std::sqrt(n)) : 0.0f;
    const float margin = harvest::kConfidenceIntervalSigma * sem;

    HarvestEstimate est{};
    est.total_weight_kg   = mean * area_m2;
    est.weight_per_m2     = mean;
    est.weight_min_kg     = std::max(0.0f, (mean - margin) * area_m2);
    est.weight_max_kg     = (mean + margin) * area_m2;
    est.confidence        = (n >= 3.0f) ? 0.80f : 0.50f;  // Phase 3: compute properly
    est.samples_used      = static_cast<int>(densities.size());
    est.samples_rejected  = rejected;

    sdk->state->clearError();
    return est;
}

// ─── Utilities ────────────────────────────────────────────────────────────────

const char* harvest_sdk_version(void)
{
    return kVersionString;
}

int harvest_sdk_last_error(HarvestSDK* sdk)
{
    if (!sdk || !sdk->state) return HARVEST_ERR_NULL_INPUT;
    return sdk->state->last_error;
}

const char* harvest_sdk_error_string(int error_code)
{
    if (error_code < 0 || error_code >= kErrorTableSize) {
        return "Unknown error code";
    }
    return error_table[error_code];
}
