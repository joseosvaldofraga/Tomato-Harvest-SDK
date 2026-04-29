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

#include "calibration_loader.hpp"
#include "weight_estimator.hpp"
#include "harvest_projector.hpp"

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

// Default calibration logic is now handled by CalibrationLoader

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
    try {
        if (config.calibration_file == nullptr || std::strlen(config.calibration_file) == 0) {
            state.profile = harvest::CalibrationLoader::getDefaultProfile();
        } else {
            state.profile = harvest::CalibrationLoader::loadFromFile(config.calibration_file);
        }
        state.clearError();
    } catch (const std::exception& e) {
        state.profile = harvest::CalibrationLoader::getDefaultProfile();
        state.setError(HARVEST_ERR_FILE_NOT_FOUND, e.what());
    }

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

void harvest_sdk_set_scale_from_object(HarvestSDK* sdk, float object_px, float object_cm)
{
    if (!sdk || !sdk->state || object_px <= 0 || object_cm <= 0) return;
    sdk->state->profile.px_per_cm = object_px / object_cm;
    sdk->state->profile.auto_calibrate_on_median = false;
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

        harvest::WeightEstimator estimator(sdk->state->profile);
        estimator.estimate(fruits);

        // Compute coverage percent
        int fruit_pixels = cv::countNonZero(mask);
        float coverage = 0.0f;
        if (hsv.rows > 0 && hsv.cols > 0) {
            coverage = (static_cast<float>(fruit_pixels) / static_cast<float>(hsv.rows * hsv.cols)) * 100.0f;
        }

        ImageResult result{};
        result.fruit_count = static_cast<int>(fruits.size());
        
        float total_conf   = 0.0f;
        float total_weight = 0.0f;
        float total_diam   = 0.0f;

        for (const auto& f : fruits) {
            total_conf   += f.confidence;
            total_weight += f.weight_kg;
            total_diam   += f.diameter_cm;
        }
        
        result.estimated_weight_kg   = total_weight;
        result.avg_fruit_diameter_cm = fruits.empty() ? 0.0f : (total_diam / fruits.size());
        result.coverage_percent      = coverage;
        result.confidence            = fruits.empty() ? 0.0f : (total_conf / fruits.size());
        result.error_code            = HARVEST_OK;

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

    harvest::HarvestProjector projector(sdk->state->confidence_threshold);
    HarvestEstimate est = projector.project(samples, sample_count, area_m2);
    
    // HarvestProjector sets samples_rejected properly
    if (est.samples_used == 0) {
        sdk->state->setError(HARVEST_ERR_NO_SAMPLES,
                             "All samples were rejected (confidence below threshold)");
    } else {
        sdk->state->clearError();
    }
    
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
