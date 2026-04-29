// include/harvest_sdk.h
//
// Tomato Harvest SDK — Public C API
// Version 0.1.0
//
// This is the external contract. NEVER break compatibility without bumping
// VERSION_MAJOR and documenting the migration path.
//
// Thread safety: HarvestSDK* is NOT thread-safe per instance.
// Create one instance per thread if concurrent analysis is needed.

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

/* ─── Version ──────────────────────────────────────────────────────────────── */

#define HARVEST_SDK_VERSION_MAJOR 0
#define HARVEST_SDK_VERSION_MINOR 1
#define HARVEST_SDK_VERSION_PATCH 0

/* ─── Error codes ─────────────────────────────────────────────────────────── */

#define HARVEST_OK                  0
#define HARVEST_ERR_NULL_INPUT      1   /* NULL pointer passed where not allowed */
#define HARVEST_ERR_INVALID_IMAGE   2   /* image dimensions or channel count invalid */
#define HARVEST_ERR_FILE_NOT_FOUND  3   /* image file path does not exist */
#define HARVEST_ERR_NO_OPENCV       4   /* SDK built without OpenCV (Fase 1 stub) */
#define HARVEST_ERR_NO_SAMPLES      5   /* harvest_sdk_project called with 0 samples */
#define HARVEST_ERR_INVALID_AREA    6   /* area_m2 <= 0 */
#define HARVEST_ERR_INTERNAL        99  /* unexpected internal error */

/* ─── Opaque handle ───────────────────────────────────────────────────────── */

/** Opaque handle — implementation is private. Obtain via harvest_sdk_create(). */
typedef struct HarvestSDK HarvestSDK;

/* ─── Configuration ───────────────────────────────────────────────────────── */

/**
 * HarvestConfig — parameters passed at SDK creation time.
 *
 * All fields have safe defaults. Zero-initialise the struct and only set
 * the fields you want to override:
 *
 *   HarvestConfig cfg = {0};
 *   cfg.confidence_threshold = 0.80f;
 *   HarvestSDK* sdk = harvest_sdk_create(cfg);
 */
typedef struct {
    /** Detection confidence threshold [0.0, 1.0]. Default: 0.70. */
    float       confidence_threshold;

    /** Resize input if wider than this (px). Default: 1280. 0 = no resize. */
    int         max_image_width;

    /** GPU acceleration. 0 = CPU only (default and recommended). */
    int         use_gpu;

    /** Path to calibration JSON. NULL = built-in tomato BR default profile. */
    const char* calibration_file;
} HarvestConfig;

/* ─── Per-image result ────────────────────────────────────────────────────── */

/**
 * ImageResult — output of a single image analysis.
 *
 * Always check error_code == HARVEST_OK before reading numeric fields.
 * If error_code != 0, error_msg contains a human-readable description.
 */
typedef struct {
    int    fruit_count;              /**< Number of fruits detected */
    float  estimated_weight_kg;      /**< Total weight for fruits in the image */
    float  avg_fruit_diameter_cm;    /**< Mean apparent diameter of detected fruits */
    float  coverage_percent;         /**< Fruit coverage over image area [0, 100] */
    float  confidence;               /**< Overall detection confidence [0.0, 1.0] */
    int    error_code;               /**< 0 = success; see HARVEST_ERR_* constants */
    char   error_msg[256];           /**< Human-readable error description */
} ImageResult;

/* ─── Farm-level projection ──────────────────────────────────────────────── */

/**
 * HarvestEstimate — aggregate result for a full farm area.
 *
 * Produced by harvest_sdk_project() from multiple ImageResult samples.
 */
typedef struct {
    float  total_weight_kg;    /**< Central estimate for the full area */
    float  weight_per_m2;      /**< Density: kg/m² */
    float  weight_min_kg;      /**< Confidence interval lower bound */
    float  weight_max_kg;      /**< Confidence interval upper bound */
    float  confidence;         /**< Aggregate confidence [0.0, 1.0] */
    int    samples_used;       /**< Samples included in the projection */
    int    samples_rejected;   /**< Samples excluded (below threshold) */
} HarvestEstimate;

/* ─── Lifecycle ───────────────────────────────────────────────────────────── */

/**
 * harvest_sdk_create — allocate and initialise an SDK instance.
 *
 * @param config   Configuration struct (copied; caller may free after call).
 * @return         Pointer to a new HarvestSDK, or NULL on allocation failure.
 */
HarvestSDK* harvest_sdk_create(HarvestConfig config);

/**
 * harvest_sdk_destroy — release all resources owned by the SDK instance.
 *
 * After this call, the pointer is invalid. Passing NULL is a no-op.
 */
void harvest_sdk_destroy(HarvestSDK* sdk);

/**
 * harvest_sdk_reset — clear accumulated state (samples, errors).
 *
 * The SDK can be reused for a new analysis session without re-creating it.
 */
void harvest_sdk_reset(HarvestSDK* sdk);
 
/**
 * harvest_sdk_set_scale_from_object — overrides auto-calibration using a known dimension.
 * 
 * @param sdk        Valid HarvestSDK handle.
 * @param object_px  Size of the object in pixels (e.g. width of the crate in the image).
 * @param object_cm  Real size of the object in cm (e.g. 56.0 for a standard crate).
 */
void harvest_sdk_set_scale_from_object(HarvestSDK* sdk, float object_px, float object_cm);

/* ─── Analysis ────────────────────────────────────────────────────────────── */

/**
 * harvest_sdk_analyze — analyse a raw image buffer.
 *
 * @param sdk         Valid HarvestSDK handle.
 * @param image_data  Raw pixel data in row-major order.
 * @param width       Image width in pixels (> 0).
 * @param height      Image height in pixels (> 0).
 * @param channels    3 = RGB, 4 = RGBA.
 * @return            ImageResult. Check error_code before reading other fields.
 */
ImageResult harvest_sdk_analyze(
    HarvestSDK*          sdk,
    const unsigned char* image_data,
    int                  width,
    int                  height,
    int                  channels
);

/**
 * harvest_sdk_analyze_file — analyse an image loaded from disk.
 *
 * Supported formats: JPEG, PNG, BMP, TIFF (requires OpenCV at build time).
 *
 * @param sdk        Valid HarvestSDK handle.
 * @param file_path  Null-terminated path to the image file.
 * @return           ImageResult. Check error_code before reading other fields.
 */
ImageResult harvest_sdk_analyze_file(
    HarvestSDK* sdk,
    const char* file_path
);

/* ─── Projection ─────────────────────────────────────────────────────────── */

/**
 * harvest_sdk_project — project per-image samples to a total farm area.
 *
 * Samples with error_code != HARVEST_OK or confidence below the configured
 * threshold are automatically rejected and counted in samples_rejected.
 *
 * @param sdk           Valid HarvestSDK handle.
 * @param samples       Array of ImageResult from previous analyze calls.
 * @param sample_count  Length of the samples array (> 0).
 * @param area_m2       Total farm area in square metres (> 0).
 * @return              HarvestEstimate with totals and confidence interval.
 */
HarvestEstimate harvest_sdk_project(
    HarvestSDK*        sdk,
    const ImageResult* samples,
    int                sample_count,
    float              area_m2
);

/* ─── Utilities ─────────────────────────────────────────────────────────── */

/**
 * harvest_sdk_version — version string of the compiled library.
 *
 * @return Null-terminated string, e.g. "0.1.0". Never NULL.
 */
const char* harvest_sdk_version(void);

/**
 * harvest_sdk_last_error — retrieve the last error code from the SDK instance.
 *
 * @param sdk  Valid HarvestSDK handle (or NULL, returns HARVEST_ERR_NULL_INPUT).
 * @return     HARVEST_OK (0) if no error occurred since last reset.
 */
int harvest_sdk_last_error(HarvestSDK* sdk);

/**
 * harvest_sdk_error_string — human-readable description of an error code.
 *
 * @param error_code  One of the HARVEST_ERR_* constants.
 * @return            Null-terminated English description. Never NULL.
 */
const char* harvest_sdk_error_string(int error_code);

#ifdef __cplusplus
}
#endif
