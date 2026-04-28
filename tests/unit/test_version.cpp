// tests/unit/test_version.cpp
//
// Unit tests for harvest_sdk_version() and the HARVEST_SDK_VERSION_* macros.
//
// These tests ensure that:
//   - The version string is consistent with the compile-time macros.
//   - The string follows semantic versioning format (MAJOR.MINOR.PATCH).
//   - harvest_sdk_error_string() covers all known error codes.

#include <gtest/gtest.h>
#include <cstring>
#include <cstdio>
#include "harvest_sdk.h"

// ─── Version string ───────────────────────────────────────────────────────────

TEST(Version, NotNull)
{
    const char* v = harvest_sdk_version();
    ASSERT_NE(v, nullptr);
}

TEST(Version, NonEmpty)
{
    const char* v = harvest_sdk_version();
    EXPECT_GT(std::strlen(v), 0u);
}

TEST(Version, ConsistentWithMacros)
{
    char expected[32];
    std::snprintf(expected, sizeof(expected), "%d.%d.%d",
                  HARVEST_SDK_VERSION_MAJOR,
                  HARVEST_SDK_VERSION_MINOR,
                  HARVEST_SDK_VERSION_PATCH);

    EXPECT_STREQ(harvest_sdk_version(), expected)
        << "harvest_sdk_version() must match the HARVEST_SDK_VERSION_* macros";
}

TEST(Version, SemanticVersioningFormat)
{
    // Must contain exactly two dots.
    const char* v = harvest_sdk_version();
    int dots = 0;
    for (const char* p = v; *p != '\0'; ++p) {
        if (*p == '.') ++dots;
    }
    EXPECT_EQ(dots, 2) << "Version string must be MAJOR.MINOR.PATCH";
}

TEST(Version, MajorIs0)
{
    // Sanity check: Phase 1 is still pre-1.0
    EXPECT_EQ(HARVEST_SDK_VERSION_MAJOR, 0);
}

// ─── Error string table ───────────────────────────────────────────────────────

TEST(ErrorString, OkCodeReturnsSuccess)
{
    const char* s = harvest_sdk_error_string(HARVEST_OK);
    ASSERT_NE(s, nullptr);
    EXPECT_GT(std::strlen(s), 0u);
}

TEST(ErrorString, AllDefinedCodesHaveDescription)
{
    const int codes[] = {
        HARVEST_OK,
        HARVEST_ERR_NULL_INPUT,
        HARVEST_ERR_INVALID_IMAGE,
        HARVEST_ERR_FILE_NOT_FOUND,
        HARVEST_ERR_NO_OPENCV,
        HARVEST_ERR_NO_SAMPLES,
        HARVEST_ERR_INVALID_AREA,
    };

    for (int code : codes) {
        const char* s = harvest_sdk_error_string(code);
        EXPECT_NE(s, nullptr)   << "error_string(" << code << ") returned NULL";
        EXPECT_GT(std::strlen(s), 0u) << "error_string(" << code << ") returned empty string";
    }
}

TEST(ErrorString, UnknownCodeReturnsNonNull)
{
    // Must not crash or return NULL for unknown codes
    const char* s = harvest_sdk_error_string(9999);
    EXPECT_NE(s, nullptr);
}

// ─── last_error on NULL handle ────────────────────────────────────────────────

TEST(LastError, NullHandleReturnsNullInputError)
{
    int err = harvest_sdk_last_error(nullptr);
    EXPECT_EQ(err, HARVEST_ERR_NULL_INPUT);
}

TEST(LastError, FreshHandleReturnsOk)
{
    HarvestConfig cfg{};
    HarvestSDK* sdk = harvest_sdk_create(cfg);
    ASSERT_NE(sdk, nullptr);

    EXPECT_EQ(harvest_sdk_last_error(sdk), HARVEST_OK);

    harvest_sdk_destroy(sdk);
}
