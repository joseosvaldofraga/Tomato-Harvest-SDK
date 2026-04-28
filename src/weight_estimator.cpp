// src/weight_estimator.cpp

#include "weight_estimator.hpp"
#include <algorithm>

namespace harvest {

WeightEstimator::WeightEstimator(const CalibrationProfile& profile)
    : model_(profile.weight_model)
    , px_per_cm_(profile.px_per_cm)
{
}

void WeightEstimator::estimate(std::vector<DetectedFruit>& fruits) const
{
    if (fruits.empty()) return;

    float effective_px_per_cm = px_per_cm_;

    // Heuristic: If px_per_cm is 0 (auto-mode), we assume the median fruit
    // diameter in the image corresponds to a standard 7.0 cm tomato.
    if (effective_px_per_cm <= 0.0f) {
        std::vector<float> diams;
        diams.reserve(fruits.size());
        for (const auto& f : fruits) {
            diams.push_back(f.bbox.diameterPx());
        }
        std::sort(diams.begin(), diams.end());
        float median_px = diams[diams.size() / 2];
        
        if (median_px < 1.0f) median_px = 1.0f; // Prevent div-by-zero
        
        effective_px_per_cm = median_px / 7.0f;
    }

    for (auto& fruit : fruits) {
        // 1. Convert pixel diameter to physical cm
        float d_px = fruit.bbox.diameterPx();
        fruit.diameter_cm = d_px / effective_px_per_cm;

        // 2. Apply cubic polynomial regression: weight_kg = a*d³ + b*d² + c*d + intercept
        float d  = fruit.diameter_cm;
        float d2 = d * d;
        float d3 = d2 * d;

        float weight = model_.a * d3 + model_.b * d2 + model_.c * d + model_.intercept;

        // 3. Safety clipping
        if (weight < 0.0f) weight = 0.0f;
        
        fruit.weight_kg = weight;
    }
}

} // namespace harvest
