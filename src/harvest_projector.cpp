// src/harvest_projector.cpp

#include "harvest_projector.hpp"
#include "internal_types.hpp"
#include <cmath>
#include <numeric>
#include <algorithm>
#include <vector>

namespace harvest {

HarvestProjector::HarvestProjector(float confidence_threshold)
    : threshold_(confidence_threshold)
{
}

HarvestEstimate HarvestProjector::project(const ImageResult* samples, int count, float area_m2) const
{
    HarvestEstimate est{};
    if (count <= 0 || area_m2 <= 0.0f) return est;

    std::vector<float> densities;
    densities.reserve(count);

    int rejected = 0;
    for (int i = 0; i < count; ++i) {
        const ImageResult& s = samples[i];
        if (s.error_code != HARVEST_OK || s.confidence < threshold_) {
            ++rejected;
            continue;
        }
        // In Phase 3, we treat each image's total weight as the weight per square meter (density).
        // A true implementation might divide this by the actual physical FOV area of the photo.
        densities.push_back(s.estimated_weight_kg);
    }

    if (densities.empty()) {
        est.samples_rejected = rejected;
        return est;
    }

    const float n = static_cast<float>(densities.size());
    const float mean = std::accumulate(densities.begin(), densities.end(), 0.0f) / n;

    // Sample variance (n-1)
    float variance = 0.0f;
    for (float d : densities) {
        float diff = d - mean;
        variance += diff * diff;
    }
    variance = (n > 1.0f) ? (variance / (n - 1.0f)) : 0.0f;
    const float stddev = std::sqrt(variance);

    // Standard Error of the Mean (SEM) -> 95% Confidence Interval
    const float sem = (n > 0.0f) ? (stddev / std::sqrt(n)) : 0.0f;
    const float margin = kConfidenceIntervalSigma * sem;

    est.total_weight_kg  = mean * area_m2;
    est.weight_per_m2    = mean;
    est.weight_min_kg    = std::max(0.0f, (mean - margin) * area_m2);
    est.weight_max_kg    = (mean + margin) * area_m2;
    
    // Simple heuristic for aggregate confidence based on sample size (Central Limit Theorem)
    est.confidence       = (n >= 30.0f) ? 0.95f : ((n >= 10.0f) ? 0.80f : 0.50f);
    
    est.samples_used     = static_cast<int>(n);
    est.samples_rejected = rejected;

    return est;
}

float HarvestProjector::estimate_crate_weight(const std::vector<DetectedFruit>& top_fruits, 
                                            const CrateInfo& crate) const {
    if (top_fruits.empty() || crate.volume_liters <= 0) return 0.0f;
    
    float avg_weight = 0;
    float avg_diameter = 0;
    int count = 0;
    for (const auto& f : top_fruits) {
        if (f.confidence >= threshold_) {
            avg_weight += f.weight_kg;
            avg_diameter += f.diameter_cm;
            count++;
        }
    }
    
    if (count == 0) return 0.0f;
    avg_weight /= count;
    avg_diameter /= count;
    
    // Safety check for diameter
    if (avg_diameter <= 1.5f) avg_diameter = 7.0f; 

    // Packing factor for tomatoes in crates (standard is ~62% fruit, ~38% air)
    float packing_factor = 0.62f; 
    
    // Calculate volume of a single fruit (cm3)
    float fruit_vol_cm3 = (3.14159f / 6.0f) * std::pow(avg_diameter, 3);
    
    // Crate usable volume (cm3)
    float crate_vol_cm3 = crate.volume_liters * 1000.0f;
    
    // Estimated number of fruits in the entire crate
    int estimated_total_count = static_cast<int>((crate_vol_cm3 * packing_factor) / fruit_vol_cm3);
    
    return estimated_total_count * avg_weight;
}

} // namespace harvest
