// src/fruit_detector.cpp

#include "fruit_detector.hpp"

#if HARVEST_OPENCV_AVAILABLE
#include <opencv2/imgproc.hpp>
#include <cmath>

namespace harvest {

FruitDetector::FruitDetector(const CalibrationProfile& profile)
    : min_area_(profile.min_fruit_area_px2)
    , max_area_(profile.max_fruit_area_px2)
    , min_circularity_(profile.min_circularity)
{
}

std::vector<DetectedFruit> FruitDetector::detect(const cv::Mat& binary_mask, float scale_factor) const
{
    if (binary_mask.empty()) return {};

    // 1. Transformada de Distância para encontrar centros de massa individuais
    cv::Mat dist;
    cv::distanceTransform(binary_mask, dist, cv::DIST_L2, 3);
    
    double maxVal;
    cv::minMaxLoc(dist, nullptr, &maxVal);
    
    // 2. Isolar picos (cada pico é o centro de um tomate)
    cv::Mat markers;
    cv::threshold(dist, markers, 0.35 * maxVal, 255, cv::THRESH_BINARY);
    markers.convertTo(markers, CV_8U);

    std::vector<std::vector<cv::Point>> contours;
    std::vector<cv::Vec4i> hierarchy;
    cv::findContours(markers, contours, hierarchy, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);

    std::vector<DetectedFruit> fruits;
    fruits.reserve(contours.size());
    
    constexpr double pi = 3.141592653589793;
    float inv_scale = (scale_factor > 0.0f) ? (1.0f / scale_factor) : 1.0f;

    for (const auto& contour : contours) {
        cv::Point2f center;
        float marker_radius;
        cv::minEnclosingCircle(contour, center, marker_radius);

        // O valor na transformada de distância é o raio real do fruto naquele ponto
        int cx = static_cast<int>(center.x);
        int cy = static_cast<int>(center.y);
        
        // Bounds check
        if (cx < 0 || cx >= dist.cols || cy < 0 || cy >= dist.rows) continue;
        
        float actual_radius = dist.at<float>(cy, cx);
        double actual_area = pi * actual_radius * actual_radius;

        // Filtro de Área
        if (actual_area < min_area_ || actual_area > max_area_) {
            continue;
        }

        // Criar o fruto detectado
        DetectedFruit fruit{};
        fruit.bbox.x      = static_cast<int>((center.x - actual_radius) * inv_scale);
        fruit.bbox.y      = static_cast<int>((center.y - actual_radius) * inv_scale);
        fruit.bbox.width  = static_cast<int>((actual_radius * 2.0f) * inv_scale);
        fruit.bbox.height = fruit.bbox.width;
        
        // Confiança baseada na circularidade do pico (geralmente alta)
        fruit.confidence = 0.90f; 

        fruits.push_back(fruit);
    }

    return fruits;
}

} // namespace harvest
#endif // HARVEST_OPENCV_AVAILABLE
