// src/fruit_segmentor.hpp
//
// Tomato Harvest SDK — Vision Pipeline: Segmentation.

#pragma once

#include "internal_types.hpp"

#if HARVEST_OPENCV_AVAILABLE
#include <opencv2/core.hpp>

namespace harvest {

class FruitSegmentor {
public:
    explicit FruitSegmentor(const CalibrationProfile& profile);

    /**
     * Creates a binary mask isolating the fruits from the background.
     *
     * @param hsv_image Output from ImagePreprocessor (CV_8UC3, HSV).
     * @return          Binary mask (CV_8UC1), 255 = fruit, 0 = background.
     */
    cv::Mat segment(const cv::Mat& hsv_image) const;

private:
    std::array<HsvRange, 2> ranges_;
};

} // namespace harvest
#endif // HARVEST_OPENCV_AVAILABLE
