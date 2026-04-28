# Integration Guide — Tomato Harvest SDK

> How to consume the SDK from different languages and platforms.

---

## C / C++

See `examples/c_basic/main.c` for a full example.

```c
#include "harvest_sdk.h"

HarvestConfig cfg = {0};
cfg.confidence_threshold = 0.70f;

HarvestSDK* sdk = harvest_sdk_create(cfg);
ImageResult r   = harvest_sdk_analyze_file(sdk, "field.jpg");

if (r.error_code == 0) {
    printf("Fruits: %d | Weight: %.2f kg\n",
           r.fruit_count, r.estimated_weight_kg);
}

harvest_sdk_destroy(sdk);
```

---

## Python (Phase 4)

Python bindings via pybind11 will be available in Phase 4.
Expected usage:

```python
import harvest_sdk

sdk = harvest_sdk.create(confidence_threshold=0.70)
result = sdk.analyze_file("field.jpg")

print(f"Fruits: {result.fruit_count}")
print(f"Weight: {result.estimated_weight_kg:.2f} kg")
```

---

## Django / Flask REST (Phase 4)

A REST wrapper example (`examples/rest_wrapper/`) will wrap the Python binding
and expose an HTTP endpoint for analysis.

---

## Android / Kotlin (Phase 5)

Android NDK build and Java/Kotlin bindings are planned for Phase 5.
The JNI interface will mirror the C API closely.

---

## Node.js / Dart / Swift

Any language that supports C FFI can bind directly to the shared library:

```
libharvest_sdk.so  (Linux)
libharvest_sdk.dylib (macOS — Phase 5)
```

The C ABI is stable and versioned. Use the `HARVEST_SDK_VERSION_*` macros to check compatibility at build time.

---

## Thread Safety

Each `HarvestSDK*` instance is **not thread-safe**.
For concurrent workloads, create one instance per thread:

```c
// Thread A
HarvestSDK* sdk_a = harvest_sdk_create(cfg);

// Thread B (separate instance)
HarvestSDK* sdk_b = harvest_sdk_create(cfg);
```

---

## CMake Integration (FetchContent)

```cmake
include(FetchContent)
FetchContent_Declare(
    harvest_sdk
    GIT_REPOSITORY https://github.com/fragatec/tomato-harvest-sdk.git
    GIT_TAG        v0.1.0
)
FetchContent_MakeAvailable(harvest_sdk)

target_link_libraries(my_app PRIVATE harvest_sdk)
```
