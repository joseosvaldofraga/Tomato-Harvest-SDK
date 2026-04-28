// src/fruit_detector.cpp

#include "fruit_detector.hpp"

#if HARVEST_OPENCV_AVAILABLE
#include <opencv2/imgproc.hpp>
#include <cmath>

namespace harvest {

FruitDetector::FruitDetector(const CalibrationProfile& profile)
    : min_area_(profile.min_fruit_area_px2)
    , max_area_(profile.max_fruit_area_px2)
    , min_circularity_(0.55f) // Hardcoded for Phase 2; planned to move to profile in Phase 3
{
}

std::vector<DetectedFruit> FruitDetector::detect(const cv::Mat& binary_mask, float scale_factor) const
{
    std::vector<std::vector<cv::Point>> contours;
    std::vector<cv::Vec4i> hierarchy;

    // Retrieve only extreme outer contours (ignores nested holes)
    cv::findContours(binary_mask, contours, hierarchy, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);

    std::vector<DetectedFruit> fruits;
    fruits.reserve(contours.size());

    constexpr double pi = 3.141592653589793;

    for (const auto& contour : contours) {
        // Filter by Area
        double area = cv::contourArea(contour);
        if (area < min_area_ || area > max_area_) {
            continue;
        }

        // Filter by Circularity
        double perimeter = cv::arcLength(contour, true);
        if (perimeter <= 0.0) continue;

        double circularity = 4.0 * pi * area / (perimeter * perimeter);
        if (circularity < min_circularity_) {
            continue;
        }

        // Extract Minimum Enclosing Circle
        cv::Point2f center;
        float radius = 0.0f;
        cv::minEnclosingCircle(contour, center, radius);

        // Map back to original image coordinates
        float inv_scale = (scale_factor > 0.0f) ? (1.0f / scale_factor) : 1.0f;

        DetectedFruit fruit{};
        fruit.bbox.x      = static_cast<int>((center.x - radius) * inv_scale);
        fruit.bbox.y      = static_cast<int>((center.y - radius) * inv_scale);
        fruit.bbox.width  = static_cast<int>((radius * 2.0f) * inv_scale);
        fruit.bbox.height = fruit.bbox.width; // Minimum enclosing circle generates a square BBox
        
        // In Phase 2, weight_kg and diameter_cm are not yet calculated (that's Phase 3).
        // We use circularity as a proxy for detection confidence.
        fruit.confidence = static_cast<float>(circularity);
        if (fruit.confidence > 1.0f) {
            fruit.confidence = 1.0f;
        }

        fruits.push_back(fruit);
    }

    return fruits;
}

} // namespace harvest
#endif // HARVEST_OPENCV_AVAILABLE
