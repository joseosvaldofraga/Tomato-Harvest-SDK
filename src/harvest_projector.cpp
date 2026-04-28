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

} // namespace harvest
