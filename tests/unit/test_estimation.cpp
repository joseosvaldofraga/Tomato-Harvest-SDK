// tests/unit/test_estimation.cpp
//
// Unit tests for the mathematical estimation pipeline (Phase 3).
// Tests CalibrationLoader (JSON), WeightEstimator, and HarvestProjector.

#include <gtest/gtest.h>
#include "internal_types.hpp"
#include "calibration_loader.hpp"
#include "weight_estimator.hpp"
#include "harvest_projector.hpp"
#include <fstream>
#include <cstdio>

TEST(Estimation, DefaultProfile)
{
    auto profile = harvest::CalibrationLoader::getDefaultProfile();
    EXPECT_EQ(profile.variety_name, "tomate_rasteiro_br");
    EXPECT_GT(profile.max_fruit_area_px2, profile.min_fruit_area_px2);
}

TEST(Estimation, LoadJsonProfile)
{
    const char* filename = "test_profile_tmp.json";
    std::ofstream out(filename);
    out << R"({
        "variety_name": "custom_tomato",
        "diameter_estimation": {"px_per_cm_default": 15.0},
        "weight_regression": {"a": 0.001, "b": 0.0, "c": 0.1, "intercept": 0.0}
    })";
    out.close();

    auto profile = harvest::CalibrationLoader::loadFromFile(filename);
    EXPECT_EQ(profile.variety_name, "custom_tomato");
    EXPECT_FLOAT_EQ(profile.px_per_cm, 15.0f);
    EXPECT_FLOAT_EQ(profile.weight_model.a, 0.001f);
    EXPECT_FLOAT_EQ(profile.weight_model.b, 0.0f);
    
    std::remove(filename);
}

TEST(Estimation, WeightEstimatorCalculatesWeight)
{
    harvest::CalibrationProfile profile;
    profile.px_per_cm = 10.0f; // 10 px = 1 cm
    profile.weight_model.a = 0.0f;
    profile.weight_model.b = 0.0f;
    profile.weight_model.c = 0.1f; // weight = 0.1 * diameter
    profile.weight_model.intercept = 0.0f;

    harvest::WeightEstimator estimator(profile);

    std::vector<harvest::DetectedFruit> fruits(1);
    // 50 px diameter -> 5 cm diameter
    fruits[0].bbox.width = 50;
    fruits[0].bbox.height = 50;

    estimator.estimate(fruits);

    EXPECT_FLOAT_EQ(fruits[0].diameter_cm, 5.0f);
    EXPECT_FLOAT_EQ(fruits[0].weight_kg, 0.5f); // 0.1 * 5.0
}

TEST(Estimation, HarvestProjectorAggregates)
{
    harvest::HarvestProjector projector(0.5f); // threshold 0.5

    ImageResult samples[2]{};
    samples[0].error_code = 0;
    samples[0].confidence = 0.9f;
    samples[0].estimated_weight_kg = 2.0f; // 2 kg in this sample

    samples[1].error_code = 0;
    samples[1].confidence = 0.8f;
    samples[1].estimated_weight_kg = 4.0f; // 4 kg in this sample

    // Area: 1000 m2
    // Mean density: 3.0 kg/sample
    // Total should be 3000 kg.
    HarvestEstimate est = projector.project(samples, 2, 1000.0f);

    EXPECT_EQ(est.samples_used, 2);
    EXPECT_EQ(est.samples_rejected, 0);
    EXPECT_FLOAT_EQ(est.weight_per_m2, 3.0f);
    EXPECT_FLOAT_EQ(est.total_weight_kg, 3000.0f);
    
    // With variance > 0, min/max should straddle the mean.
    EXPECT_LT(est.weight_min_kg, est.total_weight_kg);
    EXPECT_GT(est.weight_max_kg, est.total_weight_kg);
}

TEST(Estimation, HarvestProjectorRejectsLowConfidence)
{
    harvest::HarvestProjector projector(0.85f); // High threshold

    ImageResult samples[2]{};
    samples[0].error_code = 0;
    samples[0].confidence = 0.9f;
    samples[0].estimated_weight_kg = 2.0f;

    samples[1].error_code = 0;
    samples[1].confidence = 0.8f; // Below threshold
    samples[1].estimated_weight_kg = 4.0f;

    HarvestEstimate est = projector.project(samples, 2, 1000.0f);

    EXPECT_EQ(est.samples_used, 1);
    EXPECT_EQ(est.samples_rejected, 1);
    EXPECT_FLOAT_EQ(est.total_weight_kg, 2000.0f); // Only the first sample counts
}
