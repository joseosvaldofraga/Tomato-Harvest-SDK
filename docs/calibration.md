# Calibration Guide

> See `calibration/README.md` for the full guide.

This document provides additional context on the calibration system architecture.

## Profile Schema Version

Current schema version: **1.0**

Profile files are validated at SDK load time. Fields missing from the JSON
fall back to the built-in defaults (same as `tomato_default.json`).

## Adding a New Profile

1. Copy `calibration/profiles/tomato_default.json` to a new file.
2. Adjust HSV ranges using the HSV picker tool (Phase 2+).
3. Collect diameter/weight measurements and fit the regression (Phase 3+).
4. Set `px_per_cm_default` if shooting distance is known.
5. Pass the path via `HarvestConfig.calibration_file`.
6. Validate against a ground-truth dataset (≥ 20 images).
