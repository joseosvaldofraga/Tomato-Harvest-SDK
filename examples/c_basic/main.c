// examples/c_basic/main.c
//
// Tomato Harvest SDK — minimal C usage example.
//
// Demonstrates the full lifecycle:
//   create → analyze_file → project → destroy
//
// Build (after building the SDK):
//   gcc -o harvest_example main.c -I../../include -L../../build -lharvest_sdk
//
// Run:
//   ./harvest_example path/to/image.jpg [area_m2]

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "harvest_sdk.h"

static void print_image_result(const ImageResult* r, int index)
{
    printf("\n  Sample %d:\n", index + 1);
    if (r->error_code != 0) {
        printf("    ERROR %d: %s\n", r->error_code, r->error_msg);
        return;
    }
    printf("    Fruits detected  : %d\n",     r->fruit_count);
    printf("    Estimated weight : %.3f kg\n", r->estimated_weight_kg);
    printf("    Avg diameter     : %.1f cm\n", r->avg_fruit_diameter_cm);
    printf("    Coverage         : %.1f %%\n", r->coverage_percent);
    printf("    Confidence       : %.0f %%\n", r->confidence * 100.0f);
}

static void print_harvest_estimate(const HarvestEstimate* est)
{
    printf("\n=== Farm Harvest Estimate ===\n");
    printf("  Total weight     : %.1f kg\n",   est->total_weight_kg);
    printf("  Confidence range : %.1f – %.1f kg\n",
           est->weight_min_kg, est->weight_max_kg);
    printf("  Density          : %.2f kg/m²\n", est->weight_per_m2);
    printf("  Confidence       : %.0f %%\n",    est->confidence * 100.0f);
    printf("  Samples used     : %d\n",         est->samples_used);
    printf("  Samples rejected : %d\n",         est->samples_rejected);
}

int main(int argc, char* argv[])
{
    printf("Tomato Harvest SDK %s\n", harvest_sdk_version());
    printf("=============================\n");

    if (argc < 2) {
        printf("Usage: %s <image_path> [area_m2]\n\n", argv[0]);
        printf("  image_path  Path to a JPEG or PNG image of tomato plants\n");
        printf("  area_m2     Total farm area in m² (default: 1000)\n\n");
        printf("Note: Vision analysis requires OpenCV (Phase 2+).\n");
        return 0;
    }

    const char* image_path = argv[1];
    float area_m2 = (argc >= 3) ? (float)atof(argv[2]) : 1000.0f;

    /* ── Create SDK instance ─────────────────────────────────────────────── */

    HarvestConfig cfg;
    memset(&cfg, 0, sizeof(cfg));
    cfg.confidence_threshold = 0.70f;
    cfg.max_image_width      = 1280;
    cfg.use_gpu              = 0;
    cfg.calibration_file     = NULL;  /* use default tomato BR profile */

    HarvestSDK* sdk = harvest_sdk_create(cfg);
    if (!sdk) {
        fprintf(stderr, "ERROR: Failed to create SDK instance\n");
        return 1;
    }

    /* ── Analyse image ───────────────────────────────────────────────────── */

    printf("\nAnalysing: %s\n", image_path);

    ImageResult result = harvest_sdk_analyze_file(sdk, image_path);
    print_image_result(&result, 0);

    if (result.error_code != 0) {
        fprintf(stderr, "\nAnalysis failed (code %d): %s\n",
                result.error_code,
                harvest_sdk_error_string(result.error_code));
        harvest_sdk_destroy(sdk);
        return 1;
    }

    /* ── Project to farm area ────────────────────────────────────────────── */

    HarvestEstimate estimate = harvest_sdk_project(sdk, &result, 1, area_m2);
    print_harvest_estimate(&estimate);

    printf("\nDone.\n");

    /* ── Cleanup ─────────────────────────────────────────────────────────── */

    harvest_sdk_destroy(sdk);
    return 0;
}
