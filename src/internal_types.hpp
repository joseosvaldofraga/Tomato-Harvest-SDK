// src/internal_types.hpp
//
// Tomato Harvest SDK — Internal types and constants.
//
// This header is NOT part of the public API. Never include it from
// any file exposed to SDK consumers.

#pragma once

#include <cstdint>
#include <cstring>
#include <vector>
#include <string>
#include <array>

namespace harvest {

// ─── Constants ───────────────────────────────────────────────────────────────

/** Default confidence threshold when none is specified in HarvestConfig. */
static constexpr float kDefaultConfidenceThreshold = 0.70f;

/** Default maximum image width (pixels) before adaptive resize. */
static constexpr int kDefaultMaxImageWidth = 1280;

/**
 * Minimum reasonable fruit diameter (cm) used to filter spurious detections.
 * Fruits smaller than this are treated as noise.
 */
static constexpr float kMinFruitDiameterCm = 1.5f;

/**
 * Maximum reasonable fruit diameter (cm) used to filter oversized blobs
 * (usually merged fruits or background artefacts).
 */
static constexpr float kMaxFruitDiameterCm = 12.0f;

/** Number of standard deviations used for the confidence interval in projections. */
static constexpr float kConfidenceIntervalSigma = 1.96f;   // 95 % CI

/** Maximum length of a file path accepted by the SDK (including null terminator). */
static constexpr std::size_t kMaxFilePathLen = 4096;

// ─── Image buffer ─────────────────────────────────────────────────────────────

/** Supported pixel formats for raw image input. */
enum class PixelFormat : uint8_t {
    RGB   = 3,
    RGBA  = 4,
};

/**
 * ImageBuffer — owns a copy of raw pixel data for internal processing.
 *
 * Constructed from the pointer/dims provided by the caller in harvest_sdk_analyze().
 * RAII: data is freed when the object goes out of scope.
 */
struct ImageBuffer {
    std::vector<uint8_t> data;
    int                  width    = 0;
    int                  height   = 0;
    PixelFormat          format   = PixelFormat::RGB;

    ImageBuffer() = default;

    ImageBuffer(const uint8_t* src, int w, int h, int channels)
        : width(w)
        , height(h)
        , format(channels == 4 ? PixelFormat::RGBA : PixelFormat::RGB)
    {
        const std::size_t bytes = static_cast<std::size_t>(w) * h * channels;
        data.resize(bytes);
        std::memcpy(data.data(), src, bytes);
    }

    bool empty()    const noexcept { return data.empty(); }
    int  channels() const noexcept { return static_cast<int>(format); }
    std::size_t bytes() const noexcept { return data.size(); }
};

// ─── HSV colour range ─────────────────────────────────────────────────────────

/**
 * HsvRange — defines a colour band in OpenCV HSV space.
 *
 * OpenCV HSV convention:
 *   H: [0, 180]   (degrees / 2)
 *   S: [0, 255]
 *   V: [0, 255]
 *
 * Two ranges are needed for hues that wrap around 0° (e.g. red).
 * Use HsvRange::isValid() to check bounds before passing to OpenCV.
 */
struct HsvRange {
    uint8_t h_low  = 0;
    uint8_t h_high = 180;
    uint8_t s_low  = 0;
    uint8_t s_high = 255;
    uint8_t v_low  = 0;
    uint8_t v_high = 255;

    bool isValid() const noexcept {
        return h_low  <= h_high &&
               s_low  <= s_high &&
               v_low  <= v_high &&
               h_high <= 180;
    }
};

// ─── Detected fruit ───────────────────────────────────────────────────────────

/**
 * BoundingBox — axis-aligned rectangle in pixel coordinates.
 */
struct BoundingBox {
    int x      = 0;    /**< Left edge (pixels from left border) */
    int y      = 0;    /**< Top edge  (pixels from top border)  */
    int width  = 0;
    int height = 0;

    /** Approximate diameter as mean of width and height. */
    float diameterPx() const noexcept {
        return (width + height) * 0.5f;
    }

    /** Area in pixels². */
    int area() const noexcept { return width * height; }
};

struct CrateInfo {
    float length_cm = 0.0f;
    float width_cm  = 0.0f;
    float height_cm = 0.0f;
    float volume_liters = 0.0f;
};

/**
 * DetectedFruit — represents a single fruit found in one image.
 */
struct DetectedFruit {
    BoundingBox bbox;
    float       diameter_cm  = 0.0f;   /**< Physical diameter (calibration-dependent) */
    float       weight_kg    = 0.0f;   /**< Estimated weight (model-dependent) */
    float       confidence   = 0.0f;   /**< Per-fruit detection confidence [0, 1] */
};

// ─── Calibration profile (in-memory representation) ──────────────────────────

/**
 * WeightRegressionCoeffs — simple cubic polynomial mapping diameter to weight.
 *
 * weight_kg = a * d³ + b * d² + c * d + intercept
 * where d = diameter in cm.
 *
 * Loaded from calibration/profiles/[name].json at SDK creation time.
 */
struct WeightRegressionCoeffs {
    float a          = 0.0f;
    float b          = 0.0f;
    float c          = 0.0f;
    float intercept  = 0.0f;
};

/**
 * CalibrationProfile — all parameters for a specific tomato variety / region.
 */
struct CalibrationProfile {
    std::string              variety_name;        /**< e.g. "tomate_rasteiro_br" */
    std::string              version;             /**< profile schema version */

    /** Color bands for segmentation (Red, Green, Yellow, etc.). */
    std::vector<HsvRange>    hsv_ranges;

    WeightRegressionCoeffs   weight_model;

    /** Pixels-per-cm ratio at the calibration distance. 0 = use heuristic. */
    float                    px_per_cm       = 0.0f;

    float                    min_fruit_area_px2      = 400.0f;
    float                    max_fruit_area_px2      = 40000.0f;
    float                    min_circularity         = 0.55f;

    /** Heuristics for pixels-to-cm conversion. */
    float                    expected_median_diameter_cm = 7.0f;
    bool                     auto_calibrate_on_median    = true;
};

// ─── Internal SDK state ───────────────────────────────────────────────────────

/**
 * SdkState — private implementation state hidden behind the opaque HarvestSDK*.
 *
 * All members are value-initialised at construction; no raw owning pointers.
 */
struct SdkState {
    CalibrationProfile  profile;
    float               confidence_threshold = kDefaultConfidenceThreshold;
    int                 max_image_width      = kDefaultMaxImageWidth;
    bool                use_gpu              = false;
    int                 last_error           = 0;
    char                last_error_msg[256]  = {};

    void clearError() noexcept {
        last_error = 0;
        last_error_msg[0] = '\0';
    }

    void setError(int code, const char* msg) noexcept {
        last_error = code;
        if (msg) {
            std::strncpy(last_error_msg, msg, sizeof(last_error_msg) - 1);
            last_error_msg[sizeof(last_error_msg) - 1] = '\0';
        }
    }
};

}  // namespace harvest
