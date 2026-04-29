// src/fruit_segmentor.cpp

#include "fruit_segmentor.hpp"

#if HARVEST_OPENCV_AVAILABLE
#include <opencv2/imgproc.hpp>

namespace harvest {

FruitSegmentor::FruitSegmentor(const CalibrationProfile& profile)
    : ranges_(profile.hsv_ranges)
{
}

cv::Mat FruitSegmentor::segment(const cv::Mat& hsv_image) const
{
    cv::Mat combined_mask = cv::Mat::zeros(hsv_image.size(), CV_8UC1);

    for (const auto& range : ranges_) {
        cv::Mat range_mask;
        cv::inRange(hsv_image,
                    cv::Scalar(range.h_low, range.s_low, range.v_low),
                    cv::Scalar(range.h_high, range.s_high, range.v_high),
                    range_mask);
        cv::bitwise_or(combined_mask, range_mask, combined_mask);
    }

    // Morphological operations to clean up the mask
    // Opening (erode -> dilate): removes small noise blobs
    cv::Mat kernel_open = cv::getStructuringElement(cv::MORPH_ELLIPSE, cv::Size(5, 5));
    cv::morphologyEx(combined_mask, combined_mask, cv::MORPH_OPEN, kernel_open);

    // Closing (dilate -> erode): fills small holes inside valid blobs
    cv::Mat kernel_close = cv::getStructuringElement(cv::MORPH_ELLIPSE, cv::Size(7, 7));
    cv::morphologyEx(combined_mask, combined_mask, cv::MORPH_CLOSE, kernel_close);

    return combined_mask;
}

} // namespace harvest
#endif // HARVEST_OPENCV_AVAILABLE
