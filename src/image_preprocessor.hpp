// src/image_preprocessor.hpp
//
// Tomato Harvest SDK — Vision Pipeline: Preprocessing.

#pragma once

#include "internal_types.hpp"

#if HARVEST_OPENCV_AVAILABLE
#include <opencv2/core.hpp>

namespace harvest {

class ImagePreprocessor {
public:
    explicit ImagePreprocessor(int max_image_width);

    /**
     * Processes the raw image buffer:
     *  - Resizes to max_image_width preserving aspect ratio
     *  - Converts RGB/RGBA to HSV color space
     *  - Applies Gaussian blur to denoise
     *
     * @param buffer           The raw pixel buffer (RGB or RGBA)
     * @param out_scale_factor Set to the resize ratio (new_width / old_width).
     *                         Used to scale detections back to original coords.
     * @return                 cv::Mat of type CV_8UC3 in HSV color space.
     * @throws                 std::invalid_argument if buffer is empty.
     */
    cv::Mat process(const ImageBuffer& buffer, float& out_scale_factor) const;

private:
    int max_width_;
};

} // namespace harvest
#endif // HARVEST_OPENCV_AVAILABLE
