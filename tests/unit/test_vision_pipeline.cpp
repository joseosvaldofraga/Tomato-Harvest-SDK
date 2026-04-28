// tests/unit/test_vision_pipeline.cpp
//
// Unit tests for the vision pipeline.
// Creates synthetic images in memory to validate detection logic
// without relying on external file loading.

#include <gtest/gtest.h>
#include "harvest_sdk.h"

#if HARVEST_OPENCV_AVAILABLE
#include <opencv2/core.hpp>
#include <opencv2/imgproc.hpp>
#include <vector>

TEST(VisionPipeline, SyntheticTomatoDetection)
{
    // Create a 640x480 RGB image
    // Background: dark green (RGB: 50, 100, 50)
    cv::Mat mock_img(480, 640, CV_8UC3, cv::Scalar(50, 100, 50)); 
    
    // Draw a synthetic "tomato" (a red circle)
    // RGB red is (255, 0, 0)
    cv::circle(mock_img, cv::Point(320, 240), 60, cv::Scalar(255, 0, 0), cv::FILLED);

    HarvestConfig cfg{};
    cfg.confidence_threshold = 0.50f;
    cfg.max_image_width      = 1280;
    HarvestSDK* sdk = harvest_sdk_create(cfg);
    ASSERT_NE(sdk, nullptr);

    // Run analysis
    ImageResult r = harvest_sdk_analyze(sdk, mock_img.data, mock_img.cols, mock_img.rows, 3);
    
    EXPECT_EQ(r.error_code, HARVEST_OK) << "Analysis failed: " << r.error_msg;
    EXPECT_EQ(r.fruit_count, 1) << "Should detect exactly 1 synthetic fruit";
    EXPECT_GT(r.confidence, 0.5f) << "Confidence should be high for a perfect circle";
    EXPECT_GT(r.coverage_percent, 0.0f);

    harvest_sdk_destroy(sdk);
}

TEST(VisionPipeline, EmptyBackgroundNoDetections)
{
    // Background only
    cv::Mat mock_img(480, 640, CV_8UC3, cv::Scalar(50, 100, 50)); 

    HarvestConfig cfg{};
    HarvestSDK* sdk = harvest_sdk_create(cfg);
    ASSERT_NE(sdk, nullptr);

    ImageResult r = harvest_sdk_analyze(sdk, mock_img.data, mock_img.cols, mock_img.rows, 3);
    
    EXPECT_EQ(r.error_code, HARVEST_OK);
    EXPECT_EQ(r.fruit_count, 0) << "Should detect 0 fruits on an empty background";
    EXPECT_EQ(r.coverage_percent, 0.0f);
    EXPECT_FLOAT_EQ(r.confidence, 0.0f);

    harvest_sdk_destroy(sdk);
}

#endif // HARVEST_OPENCV_AVAILABLE
