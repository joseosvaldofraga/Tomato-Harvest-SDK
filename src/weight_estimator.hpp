// src/weight_estimator.hpp
//
// Tomato Harvest SDK — Estimation Pipeline: Physical size and weight.

#pragma once

#include "internal_types.hpp"
#include <vector>

namespace harvest {

class WeightEstimator {
public:
    explicit WeightEstimator(const CalibrationProfile& profile);

    /**
     * Estimates physical diameter and weight for a list of detected fruits.
     * Modifies the `diameter_cm` and `weight_kg` fields in each DetectedFruit.
     * 
     * @param fruits List of fruits detected by FruitDetector.
     */
    void estimate(std::vector<DetectedFruit>& fruits) const;

private:
    WeightRegressionCoeffs model_;
    float px_per_cm_;
};

} // namespace harvest
