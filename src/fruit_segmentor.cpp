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
    cv::Mat mask1, mask2, final_mask;

    // Band 1: Hue near 0 (e.g. 0-10)
    const auto& r1 = ranges_[0];
    cv::inRange(hsv_image,
                cv::Scalar(r1.h_low, r1.s_low, r1.v_low),
                cv::Scalar(r1.h_high, r1.s_high, r1.v_high),
                mask1);

    // Band 2: Hue near 180 (e.g. 160-180)
    const auto& r2 = ranges_[1];
    cv::inRange(hsv_image,
                cv::Scalar(r2.h_low, r2.s_low, r2.v_low),
                cv::Scalar(r2.h_high, r2.s_high, r2.v_high),
                mask2);

    // Combine masks (union)
    cv::bitwise_or(mask1, mask2, final_mask);

    // Morphological operations to clean up the mask
    // Opening (erode -> dilate): removes small noise blobs
    cv::Mat kernel_open = cv::getStructuringElement(cv::MORPH_ELLIPSE, cv::Size(5, 5));
    cv::morphologyEx(final_mask, final_mask, cv::MORPH_OPEN, kernel_open);

    // Closing (dilate -> erode): fills small holes inside valid blobs
    cv::Mat kernel_close = cv::getStructuringElement(cv::MORPH_ELLIPSE, cv::Size(7, 7));
    cv::morphologyEx(final_mask, final_mask, cv::MORPH_CLOSE, kernel_close);

    return final_mask;
}

} // namespace harvest
#endif // HARVEST_OPENCV_AVAILABLE
