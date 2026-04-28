# Calibration Guide

> How to calibrate the Tomato Harvest SDK for a new tomato variety or region.

---

## Overview

The SDK ships with a default profile (`tomato_default.json`) calibrated for *tomate rasteiro* (trailing tomato) under Brazilian field conditions.

If your variety, lighting conditions, or camera optics differ significantly, you should create a custom profile.

---

## Calibration Parameters

### 1. HSV Colour Ranges

Tomato red wraps around the HSV hue axis, so **two ranges** are required:

| Range | H | S | V | Description |
|-------|---|---|---|-------------|
| 1 | 0–10 | 120–255 | 50–255 | Red near 0° |
| 2 | 160–180 | 120–255 | 50–255 | Red near 180° |

**To adjust:**
1. Take 10–20 reference photos of your variety under typical field conditions.
2. Use the HSV picker tool: `calibration/tools/hsv_picker.py` (Phase 2+).
3. Update `hsv_color_ranges` in your profile JSON.

### 2. Weight Regression

The SDK estimates weight from fruit diameter using a cubic polynomial:

```
weight_kg = a × d³ + b × d² + c × d + intercept
```

where `d` is the fruit diameter in cm.

**To calibrate:**
1. Collect ≥ 50 fruits.
2. Measure diameter with a calliper (cm).
3. Weigh each fruit (kg).
4. Run `calibration/tools/fit_weight_model.py --data measurements.csv` (Phase 3+).
5. Copy the output coefficients to `weight_regression` in your profile.

### 3. Pixel-to-cm Ratio

If you know the shooting distance and camera specs, set `px_per_cm_default`:

```json
"px_per_cm_default": 12.5
```

Set to `0` to use the automatic heuristic (less accurate).

### 4. Morphology Filters

| Parameter | Default | Effect |
|-----------|---------|--------|
| `opening_kernel_size` | 5 | Removes small noise blobs |
| `closing_kernel_size` | 7 | Fills gaps in fruit contours |
| `min_fruit_area_px2` | 400 | Minimum blob size (≈20×20 px) |
| `max_fruit_area_px2` | 40000 | Maximum blob size (≈200×200 px) |
| `min_circularity` | 0.55 | Rejects elongated non-fruit shapes |

---

## Creating a Custom Profile

```bash
cp calibration/profiles/tomato_default.json \
   calibration/profiles/my_variety.json
```

Edit `my_variety.json` and pass it at SDK creation:

```c
HarvestConfig cfg = {0};
cfg.calibration_file = "calibration/profiles/my_variety.json";
HarvestSDK* sdk = harvest_sdk_create(cfg);
```

---

## Validation Workflow

1. Prepare a validation set: 20 photos with **manual fruit counts** recorded in `data/samples/ground_truth.json`.
2. Run the SDK on each photo.
3. Compare SDK counts to ground truth — target MAE < 15%.
4. Adjust HSV ranges or morphology filters as needed.

---

*Calibration tool automation is planned for Phase 3.*
