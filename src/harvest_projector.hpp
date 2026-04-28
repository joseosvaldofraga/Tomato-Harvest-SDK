// src/harvest_projector.hpp
//
// Tomato Harvest SDK — Estimation Pipeline: Farm Projection.

#pragma once

#include "harvest_sdk.h"

namespace harvest {

class HarvestProjector {
public:
    explicit HarvestProjector(float confidence_threshold);

    /**
     * Projects a set of image sample results to a full farm area.
     * Computes mean density and 95% confidence interval using standard error.
     * 
     * @param samples Array of ImageResult from previous analyze calls
     * @param count   Number of samples
     * @param area_m2 Total farm area
     * @return        Aggregated HarvestEstimate
     */
    HarvestEstimate project(const ImageResult* samples, int count, float area_m2) const;

private:
    float threshold_;
};

} // namespace harvest
