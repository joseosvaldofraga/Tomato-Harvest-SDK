// src/fruit_detector.hpp
//
// Tomato Harvest SDK — Vision Pipeline: Contour Detection.

#pragma once

#include "internal_types.hpp"
#include <vector>

#if HARVEST_OPENCV_AVAILABLE
#include <opencv2/core.hpp>

namespace harvest {

class FruitDetector {
public:
    explicit FruitDetector(const CalibrationProfile& profile);

    /**
     * Extracts contours from the binary mask, filters them, and extracts bounding boxes.
     *
     * @param binary_mask   Output from FruitSegmentor (CV_8UC1).
     * @param scale_factor  Resize ratio from ImagePreprocessor (new_w / old_w).
     * @return              List of DetectedFruit, mapped to original image coordinates.
     */
    std::vector<DetectedFruit> detect(const cv::Mat& binary_mask, float scale_factor) const;

private:
    float min_area_;
    float max_area_;
    float min_circularity_;
};

} // namespace harvest
#endif // HARVEST_OPENCV_AVAILABLE
