# Tomato Harvest SDK

> Standalone C++ engine for tomato harvest volume estimation from smartphone or drone images. Runs **100% offline**, no cloud dependency.

[![CI](https://github.com/fragatec/tomato-harvest-sdk/actions/workflows/ci.yml/badge.svg)](https://github.com/fragatec/tomato-harvest-sdk/actions/workflows/ci.yml)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)
[![C++17](https://img.shields.io/badge/C%2B%2B-17-blue.svg)](https://isocpp.org/std/the-standard)

## What it does

```
Image (camera/drone)
        ↓
  [Pre-processing]    → color normalization, resize, denoising
        ↓
  [Segmentation]      → separates fruit from leaf background via HSV
        ↓
  [Fruit detection]   → counts fruit, extracts bounding boxes
        ↓
  [Weight estimation] → regression: apparent diameter → real weight
        ↓
  [Farm projection]   → extrapolates samples to total area
        ↓
  HarvestEstimate { count, weight_kg, confidence, area_m2 }
```

## Key Features

- 🍅 **Tomato-specific**: tuned for *Solanum lycopersicum* (staked and trailing varieties)
- 📴 **Fully offline**: no network required, no cloud account, no API keys
- ⚡ **Fast**: results in seconds on low-cost hardware (Raspberry Pi 4+)
- 🔌 **Clean C API**: integrate from Python, Java, Kotlin, Swift, Dart, Node.js, .NET
- 🎚️ **Calibratable**: JSON profile per variety or region
- 🔍 **Auditable**: classical computer vision algorithms only — no ML black box

## Platform Support

| Platform             | Status           |
|----------------------|------------------|
| Linux x86_64         | ✅ Primary        |
| Raspberry Pi 4 (ARM64)| ✅ Supported     |
| Android NDK (ARM64)  | 🔄 Roadmap Phase 3|
| macOS Apple Silicon  | 🔄 Roadmap Phase 3|

**Minimum requirements**: 512 MB RAM, 2MP camera.

## Quick Start

### Dependencies (Ubuntu/Debian)

```bash
sudo apt install -y \
  build-essential cmake git \
  libopencv-dev \
  libgtest-dev \
  python3-dev pybind11-dev \
  valgrind
```

### Build

```bash
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Debug
make -j$(nproc)
ctest --output-on-failure
```

### Basic C Usage

```c
#include "harvest_sdk.h"

HarvestConfig cfg = {
    .confidence_threshold = 0.70f,
    .max_image_width       = 1280,
    .use_gpu               = 0,
    .calibration_file      = NULL   // uses default tomato BR profile
};

HarvestSDK* sdk = harvest_sdk_create(cfg);

ImageResult r = harvest_sdk_analyze_file(sdk, "field_photo.jpg");
if (r.error_code == 0) {
    printf("Fruits detected: %d\n",   r.fruit_count);
    printf("Estimated weight: %.2f kg\n", r.estimated_weight_kg);
    printf("Confidence: %.0f%%\n",    r.confidence * 100.0f);
}

harvest_sdk_destroy(sdk);
```

## Repository Structure

```
tomato-harvest-sdk/
├── include/harvest_sdk.h       # Public C API — the only external contract
├── src/                        # Engine implementation (C++17)
├── tests/unit/                 # Per-module unit tests (GTest)
├── tests/integration/          # Full pipeline tests with real images
├── tests/benchmark/            # Latency, throughput, memory usage
├── calibration/profiles/       # JSON calibration profiles per variety
├── data/samples/               # Reference images with ground truth
├── docs/                       # Technical documentation
├── examples/                   # Integration examples (C, Python, REST)
└── bindings/                   # Language bindings (Python, Java, C#)
```

## Documentation

- [API Reference](docs/api_reference.md)
- [Methodology](docs/methodology.md)
- [Calibration Guide](docs/calibration.md)
- [Integration Guide](docs/integration_guide.md)
- [Benchmarks](docs/benchmarks.md)

## Roadmap

- **Phase 1** ✅ — Repository structure, C API, base data types, CI
- **Phase 2** 🔄 — Vision pipeline (preprocessor, segmentor, detector)
- **Phase 3** 🔄 — Weight estimation, farm projection, calibration system
- **Phase 4** 🔄 — Python bindings, REST example, v0.1.0 release
- **Phase 5** 🔄 — Android NDK, Java/Kotlin bindings, multi-crop support

## License

[MIT](LICENSE) — free for open-source and commercial use.
For white-label or dedicated support, contact Fragatec.

---

*tomato-harvest-sdk — Standalone harvest estimation SDK.*
*Developed by Fragatec.*
