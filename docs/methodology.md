# Methodology — Tomato Harvest SDK

> Mathematical foundations and algorithm descriptions.

---

## Pipeline Overview

```
Image
  │
  ▼
[1. Pre-processing]
  │   • Resize to max_image_width (preserving aspect ratio)
  │   • Convert RGB → BGR → HSV
  │   • Gaussian denoising (σ=1.0, kernel 5×5)
  │
  ▼
[2. Fruit Segmentation]
  │   • Threshold HSV mask using two red ranges (hue wrap-around)
  │   • Morphological opening (noise removal)
  │   • Morphological closing (gap filling)
  │
  ▼
[3. Fruit Detection]
  │   • findContours on binary mask
  │   • Filter by area, circularity, aspect ratio
  │   • Compute bounding circle per contour → diameter_px
  │
  ▼
[4. Weight Estimation]
  │   • Convert diameter_px → diameter_cm (via px_per_cm ratio)
  │   • Apply cubic polynomial regression:
  │       w = a·d³ + b·d² + c·d + intercept
  │
  ▼
[5. Farm Projection]
      • Compute mean weight density across valid samples
      • Apply 95% confidence interval:
          margin = 1.96 × σ / √n
      • Total estimate = mean_density × area_m2
```

---

## 1. Pre-processing

### Adaptive Resize

If `image_width > max_image_width`, the image is downscaled:

```
scale = max_image_width / image_width
new_height = image_height × scale
```

Interpolation: bilinear (good trade-off between quality and speed).

### Colour Space Conversion

OpenCV HSV convention:
- H: [0, 180] (degrees ÷ 2)
- S: [0, 255]
- V: [0, 255]

---

## 2. HSV Segmentation

Tomato red occupies **two disconnected hue bands** due to the hue axis wrap-around:

| Band | H range | Notes |
|------|---------|-------|
| 1 | [0°, 10°] | Warm red |
| 2 | [160°, 180°] | Warm red (wrap) |

The final mask is the **union** of both bands:

```
mask = mask_band1 | mask_band2
```

### Morphological Operations

1. **Opening** (erosion → dilation): removes thin noise blobs.
2. **Closing** (dilation → erosion): fills small holes inside fruit contours.

Kernel sizes are configurable in the calibration profile.

---

## 3. Fruit Detection

### Contour Filtering

For each contour `C`:

1. **Area filter**: `min_fruit_area_px2 ≤ area(C) ≤ max_fruit_area_px2`
2. **Circularity filter**: `circularity(C) ≥ min_circularity`

   ```
   circularity = 4π × area / perimeter²
   ```

   A perfect circle has circularity = 1.0. Tomatoes are typically 0.60–0.85.

3. **Diameter**: extracted from the minimum enclosing circle radius.

---

## 4. Weight Estimation

### Pixel-to-cm Conversion

```
diameter_cm = diameter_px / px_per_cm
```

If `px_per_cm = 0` (automatic mode), the heuristic assumes the mean tomato diameter at the 75th percentile is `diameter_mean_cm` from the profile.

### Weight Regression

```
weight_kg = a·d³ + b·d² + c·d + intercept
```

Coefficients are fit by least squares on a calibration dataset.
The `_r_squared` field in the profile documents fit quality.

---

## 5. Farm Projection

Given `n` valid samples with weights `w₁ … wₙ`:

```
mean  = Σwᵢ / n
σ     = √[ Σ(wᵢ - mean)² / (n−1) ]
SEM   = σ / √n
margin = 1.96 × SEM     (95% CI, normal approximation)

total_weight = mean × area_m2
weight_min   = max(0, mean - margin) × area_m2
weight_max   = (mean + margin) × area_m2
```

> **Note**: the normal approximation is valid for n ≥ 30. For smaller samples, a t-distribution will be used in Phase 3.

---

## References

- EMBRAPA Hortaliças — Boletins técnicos de tomaticultura
- CONAB — Série histórica de produção de tomate por microrregião
- OpenCV — HSV segmentation: https://docs.opencv.org/4.x/df/d9d/tutorial_py_colorspaces.html
- OpenCV — Contour detection: https://docs.opencv.org/4.x/d4/d73/tutorial_py_contours_begin.html
