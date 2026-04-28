# API Reference — Tomato Harvest SDK

Version: **0.1.0**

> The public C API is the only external contract of this SDK.
> Signatures will not change without a `VERSION_MAJOR` bump.

---

## Include

```c
#include "harvest_sdk.h"
```

---

## Version Macros

```c
HARVEST_SDK_VERSION_MAJOR   // 0
HARVEST_SDK_VERSION_MINOR   // 1
HARVEST_SDK_VERSION_PATCH   // 0
```

---

## Error Codes

| Constant | Value | Meaning |
|----------|-------|---------|
| `HARVEST_OK` | 0 | Success |
| `HARVEST_ERR_NULL_INPUT` | 1 | NULL pointer passed where not allowed |
| `HARVEST_ERR_INVALID_IMAGE` | 2 | Bad image dimensions or channel count |
| `HARVEST_ERR_FILE_NOT_FOUND` | 3 | Image file not found |
| `HARVEST_ERR_NO_OPENCV` | 4 | Built without OpenCV (vision disabled) |
| `HARVEST_ERR_NO_SAMPLES` | 5 | `harvest_sdk_project` called with 0 samples |
| `HARVEST_ERR_INVALID_AREA` | 6 | `area_m2` ≤ 0 |
| `HARVEST_ERR_INTERNAL` | 99 | Unexpected internal error |

---

## Structs

### `HarvestConfig`

Configuration passed at SDK creation. Zero-init and override only what you need.

| Field | Type | Default | Description |
|-------|------|---------|-------------|
| `confidence_threshold` | `float` | `0.70` | Detection confidence threshold [0.0, 1.0] |
| `max_image_width` | `int` | `1280` | Max width before resize (0 = no resize) |
| `use_gpu` | `int` | `0` | GPU acceleration (0 = CPU only) |
| `calibration_file` | `const char*` | `NULL` | Path to JSON profile (NULL = default) |

### `ImageResult`

Output of a single image analysis. Always check `error_code` first.

| Field | Type | Description |
|-------|------|-------------|
| `fruit_count` | `int` | Number of fruits detected |
| `estimated_weight_kg` | `float` | Total estimated weight |
| `avg_fruit_diameter_cm` | `float` | Mean apparent diameter |
| `coverage_percent` | `float` | Fruit coverage over image [0, 100] |
| `confidence` | `float` | Detection confidence [0.0, 1.0] |
| `error_code` | `int` | 0 = success; see HARVEST_ERR_* |
| `error_msg` | `char[256]` | Human-readable error description |

### `HarvestEstimate`

Aggregate result for a full farm area from multiple samples.

| Field | Type | Description |
|-------|------|-------------|
| `total_weight_kg` | `float` | Central weight estimate |
| `weight_per_m2` | `float` | Density in kg/m² |
| `weight_min_kg` | `float` | Lower bound of confidence interval |
| `weight_max_kg` | `float` | Upper bound of confidence interval |
| `confidence` | `float` | Aggregate confidence [0.0, 1.0] |
| `samples_used` | `int` | Samples accepted in projection |
| `samples_rejected` | `int` | Samples below threshold or errored |

---

## Functions

### Lifecycle

#### `harvest_sdk_create`

```c
HarvestSDK* harvest_sdk_create(HarvestConfig config);
```

Allocates and initialises an SDK instance. Returns `NULL` on allocation failure.

#### `harvest_sdk_destroy`

```c
void harvest_sdk_destroy(HarvestSDK* sdk);
```

Releases all resources. Passing `NULL` is a no-op.

#### `harvest_sdk_reset`

```c
void harvest_sdk_reset(HarvestSDK* sdk);
```

Clears accumulated state (errors, internal buffers). Allows reuse without re-creation.

---

### Analysis

#### `harvest_sdk_analyze`

```c
ImageResult harvest_sdk_analyze(
    HarvestSDK*          sdk,
    const unsigned char* image_data,
    int                  width,
    int                  height,
    int                  channels    // 3=RGB, 4=RGBA
);
```

Analyses a raw pixel buffer. The buffer is not retained after the call returns.

#### `harvest_sdk_analyze_file`

```c
ImageResult harvest_sdk_analyze_file(
    HarvestSDK* sdk,
    const char* file_path
);
```

Loads an image from disk (JPEG, PNG, BMP, TIFF) and analyses it.
Requires OpenCV at build time; returns `HARVEST_ERR_NO_OPENCV` otherwise.

---

### Projection

#### `harvest_sdk_project`

```c
HarvestEstimate harvest_sdk_project(
    HarvestSDK*        sdk,
    const ImageResult* samples,
    int                sample_count,
    float              area_m2
);
```

Projects per-image sample results to a total farm area.
Samples with `error_code != HARVEST_OK` or confidence below threshold are automatically rejected.

---

### Utilities

#### `harvest_sdk_version`

```c
const char* harvest_sdk_version(void);
```

Returns the version string (e.g. `"0.1.0"`). Never NULL.

#### `harvest_sdk_last_error`

```c
int harvest_sdk_last_error(HarvestSDK* sdk);
```

Returns the last error code. `HARVEST_OK` (0) if no error since last reset.

#### `harvest_sdk_error_string`

```c
const char* harvest_sdk_error_string(int error_code);
```

Returns a human-readable English description for a `HARVEST_ERR_*` constant.

---

## Thread Safety

> `HarvestSDK*` is **not thread-safe per instance**.
> Create one instance per thread if concurrent analysis is required.

---

## Versioning Policy

- `PATCH` bump — bug fixes, no API change.
- `MINOR` bump — new functions added (backwards compatible).
- `MAJOR` bump — breaking API change; migration guide required.
