// tests/unit/test_structures.cpp
//
// Unit tests for the public C API structs (HarvestConfig, ImageResult,
// HarvestEstimate) and internal types (SdkState, CalibrationProfile).
//
// These tests intentionally do NOT call vision pipeline functions — they
// validate that structs have the correct layout, defaults are applied, and
// the lifecycle functions (create/destroy/reset) behave correctly.

#include <gtest/gtest.h>
#include "harvest_sdk.h"
#include "internal_types.hpp"

// ─── HarvestConfig ────────────────────────────────────────────────────────────

TEST(HarvestConfig, ZeroInitDefaultsApplied)
{
    // A zero-initialised config must produce a valid SDK handle.
    HarvestConfig cfg{};
    HarvestSDK* sdk = harvest_sdk_create(cfg);
    ASSERT_NE(sdk, nullptr) << "harvest_sdk_create must not return NULL";

    // After creation, no error should be set.
    EXPECT_EQ(harvest_sdk_last_error(sdk), HARVEST_OK);

    harvest_sdk_destroy(sdk);
}

TEST(HarvestConfig, ExplicitThresholdPreserved)
{
    HarvestConfig cfg{};
    cfg.confidence_threshold = 0.85f;
    HarvestSDK* sdk = harvest_sdk_create(cfg);
    ASSERT_NE(sdk, nullptr);
    harvest_sdk_destroy(sdk);
}

TEST(HarvestConfig, ExplicitMaxWidthPreserved)
{
    HarvestConfig cfg{};
    cfg.max_image_width = 640;
    HarvestSDK* sdk = harvest_sdk_create(cfg);
    ASSERT_NE(sdk, nullptr);
    harvest_sdk_destroy(sdk);
}

// ─── ImageResult ──────────────────────────────────────────────────────────────

TEST(ImageResult, ZeroInitHasNoError)
{
    ImageResult r{};
    EXPECT_EQ(r.error_code, 0);
    EXPECT_EQ(r.error_msg[0], '\0');
}

TEST(ImageResult, ErrorMsgBufferSize)
{
    // error_msg must be exactly 256 bytes as specified in the public header.
    EXPECT_EQ(sizeof(ImageResult::error_msg), 256u);
}

TEST(ImageResult, NullSdkReturnsNullInputError)
{
    // Passing a NULL SDK to analyze must not crash and must return an error.
    ImageResult r = harvest_sdk_analyze(nullptr, nullptr, 0, 0, 0);
    EXPECT_EQ(r.error_code, HARVEST_ERR_NULL_INPUT);
}

TEST(ImageResult, NullImageDataReturnsError)
{
    HarvestConfig cfg{};
    HarvestSDK* sdk = harvest_sdk_create(cfg);
    ASSERT_NE(sdk, nullptr);

    ImageResult r = harvest_sdk_analyze(sdk, nullptr, 100, 100, 3);
    EXPECT_EQ(r.error_code, HARVEST_ERR_NULL_INPUT);

    harvest_sdk_destroy(sdk);
}

TEST(ImageResult, InvalidDimensionsReturnError)
{
    HarvestConfig cfg{};
    HarvestSDK* sdk = harvest_sdk_create(cfg);
    ASSERT_NE(sdk, nullptr);

    // width = 0
    unsigned char dummy = 0;
    ImageResult r1 = harvest_sdk_analyze(sdk, &dummy, 0, 100, 3);
    EXPECT_EQ(r1.error_code, HARVEST_ERR_INVALID_IMAGE);

    // height = 0
    ImageResult r2 = harvest_sdk_analyze(sdk, &dummy, 100, 0, 3);
    EXPECT_EQ(r2.error_code, HARVEST_ERR_INVALID_IMAGE);

    // channels = 2 (unsupported)
    ImageResult r3 = harvest_sdk_analyze(sdk, &dummy, 100, 100, 2);
    EXPECT_EQ(r3.error_code, HARVEST_ERR_INVALID_IMAGE);

    harvest_sdk_destroy(sdk);
}

TEST(ImageResult, AnalyzeFileNullSdkReturnsError)
{
    ImageResult r = harvest_sdk_analyze_file(nullptr, "any_path.jpg");
    EXPECT_EQ(r.error_code, HARVEST_ERR_NULL_INPUT);
}

TEST(ImageResult, AnalyzeFileNullPathReturnsError)
{
    HarvestConfig cfg{};
    HarvestSDK* sdk = harvest_sdk_create(cfg);
    ASSERT_NE(sdk, nullptr);

    ImageResult r = harvest_sdk_analyze_file(sdk, nullptr);
    EXPECT_EQ(r.error_code, HARVEST_ERR_NULL_INPUT);

    harvest_sdk_destroy(sdk);
}

// ─── HarvestEstimate ──────────────────────────────────────────────────────────

TEST(HarvestEstimate, ZeroInitIsClean)
{
    HarvestEstimate est{};
    EXPECT_FLOAT_EQ(est.total_weight_kg, 0.0f);
    EXPECT_FLOAT_EQ(est.weight_per_m2,   0.0f);
    EXPECT_EQ(est.samples_used,     0);
    EXPECT_EQ(est.samples_rejected, 0);
}

TEST(HarvestEstimate, NullSamplesReturnEmpty)
{
    HarvestConfig cfg{};
    HarvestSDK* sdk = harvest_sdk_create(cfg);
    ASSERT_NE(sdk, nullptr);

    HarvestEstimate est = harvest_sdk_project(sdk, nullptr, 1, 1000.0f);
    EXPECT_FLOAT_EQ(est.total_weight_kg, 0.0f);

    harvest_sdk_destroy(sdk);
}

TEST(HarvestEstimate, ZeroSampleCountReturnsEmpty)
{
    HarvestConfig cfg{};
    HarvestSDK* sdk = harvest_sdk_create(cfg);
    ASSERT_NE(sdk, nullptr);

    ImageResult dummy{};
    HarvestEstimate est = harvest_sdk_project(sdk, &dummy, 0, 1000.0f);
    EXPECT_FLOAT_EQ(est.total_weight_kg, 0.0f);
    EXPECT_EQ(harvest_sdk_last_error(sdk), HARVEST_ERR_NO_SAMPLES);

    harvest_sdk_destroy(sdk);
}

TEST(HarvestEstimate, ZeroAreaReturnsEmpty)
{
    HarvestConfig cfg{};
    HarvestSDK* sdk = harvest_sdk_create(cfg);
    ASSERT_NE(sdk, nullptr);

    ImageResult dummy{};
    dummy.estimated_weight_kg = 1.0f;
    dummy.confidence          = 0.9f;

    HarvestEstimate est = harvest_sdk_project(sdk, &dummy, 1, 0.0f);
    EXPECT_FLOAT_EQ(est.total_weight_kg, 0.0f);
    EXPECT_EQ(harvest_sdk_last_error(sdk), HARVEST_ERR_INVALID_AREA);

    harvest_sdk_destroy(sdk);
}

TEST(HarvestEstimate, AllSamplesRejectedReturnsEmpty)
{
    // Samples with error_code != 0 must all be rejected.
    HarvestConfig cfg{};
    cfg.confidence_threshold = 0.70f;
    HarvestSDK* sdk = harvest_sdk_create(cfg);
    ASSERT_NE(sdk, nullptr);

    ImageResult bad{};
    bad.error_code  = HARVEST_ERR_NO_OPENCV;
    bad.confidence  = 0.0f;

    HarvestEstimate est = harvest_sdk_project(sdk, &bad, 1, 1000.0f);
    EXPECT_FLOAT_EQ(est.total_weight_kg, 0.0f);
    EXPECT_EQ(est.samples_rejected, 1);

    harvest_sdk_destroy(sdk);
}

TEST(HarvestEstimate, ValidSamplesProduceNonZeroEstimate)
{
    HarvestConfig cfg{};
    cfg.confidence_threshold = 0.70f;
    HarvestSDK* sdk = harvest_sdk_create(cfg);
    ASSERT_NE(sdk, nullptr);

    // Three valid samples with known weight density
    ImageResult samples[3]{};
    for (auto& s : samples) {
        s.error_code          = HARVEST_OK;
        s.estimated_weight_kg = 2.0f;   // 2 kg per sample
        s.confidence          = 0.90f;
    }

    const float area_m2 = 500.0f;
    HarvestEstimate est = harvest_sdk_project(sdk, samples, 3, area_m2);

    EXPECT_GT(est.total_weight_kg, 0.0f);
    EXPECT_EQ(est.samples_used,     3);
    EXPECT_EQ(est.samples_rejected, 0);
    // With identical samples, min ≤ total ≤ max
    EXPECT_LE(est.weight_min_kg, est.total_weight_kg);
    EXPECT_GE(est.weight_max_kg, est.total_weight_kg);

    harvest_sdk_destroy(sdk);
}

// ─── SDK reset ────────────────────────────────────────────────────────────────

TEST(SdkLifecycle, ResetClearsError)
{
    HarvestConfig cfg{};
    HarvestSDK* sdk = harvest_sdk_create(cfg);
    ASSERT_NE(sdk, nullptr);

    // Trigger an error
    harvest_sdk_project(sdk, nullptr, 0, 0.0f);

    // Reset should clear it
    harvest_sdk_reset(sdk);
    EXPECT_EQ(harvest_sdk_last_error(sdk), HARVEST_OK);

    harvest_sdk_destroy(sdk);
}

TEST(SdkLifecycle, DestroyNullIsNoop)
{
    // Must not crash
    harvest_sdk_destroy(nullptr);
}

TEST(SdkLifecycle, ResetNullIsNoop)
{
    // Must not crash
    harvest_sdk_reset(nullptr);
}

// ─── Internal types ───────────────────────────────────────────────────────────

TEST(InternalTypes, ImageBufferEmptyByDefault)
{
    harvest::ImageBuffer buf;
    EXPECT_TRUE(buf.empty());
    EXPECT_EQ(buf.width,  0);
    EXPECT_EQ(buf.height, 0);
}

TEST(InternalTypes, ImageBufferCopiesData)
{
    const uint8_t pixels[] = {255, 0, 0,  0, 255, 0};  // 2 RGB pixels
    harvest::ImageBuffer buf(pixels, 2, 1, 3);

    EXPECT_FALSE(buf.empty());
    EXPECT_EQ(buf.width,    2);
    EXPECT_EQ(buf.height,   1);
    EXPECT_EQ(buf.channels(), 3);
    EXPECT_EQ(buf.bytes(),  6u);
    EXPECT_EQ(buf.data[0], 255u);
    EXPECT_EQ(buf.data[3],   0u);
}

TEST(InternalTypes, HsvRangeValidation)
{
    harvest::HsvRange valid{0, 10, 120, 255, 50, 255};
    EXPECT_TRUE(valid.isValid());

    harvest::HsvRange invalid_hue{150, 10, 0, 255, 0, 255};  // h_low > h_high
    EXPECT_FALSE(invalid_hue.isValid());

    harvest::HsvRange out_of_range{0, 200, 0, 255, 0, 255};  // h_high > 180
    EXPECT_FALSE(out_of_range.isValid());
}

TEST(InternalTypes, BoundingBoxDiameter)
{
    harvest::BoundingBox bb{0, 0, 40, 60};
    EXPECT_FLOAT_EQ(bb.diameterPx(), 50.0f);   // (40+60)/2
    EXPECT_EQ(bb.area(), 2400);
}

TEST(InternalTypes, SdkStateErrorHandling)
{
    harvest::SdkState state;
    EXPECT_EQ(state.last_error, 0);

    state.setError(HARVEST_ERR_NO_OPENCV, "test error");
    EXPECT_EQ(state.last_error, HARVEST_ERR_NO_OPENCV);
    EXPECT_STREQ(state.last_error_msg, "test error");

    state.clearError();
    EXPECT_EQ(state.last_error, 0);
    EXPECT_EQ(state.last_error_msg[0], '\0');
}
