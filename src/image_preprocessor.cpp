// src/image_preprocessor.cpp

#include "image_preprocessor.hpp"

#if HARVEST_OPENCV_AVAILABLE
#include <opencv2/imgproc.hpp>
#include <stdexcept>

namespace harvest {

ImagePreprocessor::ImagePreprocessor(int max_image_width)
    : max_width_(max_image_width)
{
}

cv::Mat ImagePreprocessor::process(const ImageBuffer& buffer, float& out_scale_factor) const
{
    out_scale_factor = 1.0f;

    if (buffer.empty()) {
        throw std::invalid_argument("Empty image buffer passed to preprocessor");
    }

    // Wrap the raw buffer in a cv::Mat. Does not copy data.
    int cv_type = (buffer.channels() == 4) ? CV_8UC4 : CV_8UC3;
    cv::Mat raw(buffer.height, buffer.width, cv_type,
                const_cast<uint8_t*>(buffer.data.data()));

    // 1. Adaptive resize
    cv::Mat resized;
    if (max_width_ > 0 && raw.cols > max_width_) {
        out_scale_factor = static_cast<float>(max_width_) / static_cast<float>(raw.cols);
        int new_height = static_cast<int>(raw.rows * out_scale_factor);
        cv::resize(raw, resized, cv::Size(max_width_, new_height), 0, 0, cv::INTER_LINEAR);
    } else {
        resized = raw;
    }

    // 2. Color conversion (RGB/RGBA -> HSV)
    cv::Mat hsv;
    if (buffer.format == PixelFormat::RGBA) {
        // Drop alpha channel
        cv::Mat rgb;
        cv::cvtColor(resized, rgb, cv::COLOR_RGBA2RGB);
        cv::cvtColor(rgb, hsv, cv::COLOR_RGB2HSV);
    } else {
        cv::cvtColor(resized, hsv, cv::COLOR_RGB2HSV);
    }

    // 3. Denoising
    cv::Mat blurred;
    cv::GaussianBlur(hsv, blurred, cv::Size(5, 5), 1.0);

    return blurred;
}

} // namespace harvest
#endif // HARVEST_OPENCV_AVAILABLE
