# examples/python_script/analyze_field.py
import argparse
import os
import glob
import sys

try:
    import harvest_sdk_python
except ImportError:
    print("Error: harvest_sdk_python not found. Please install the Python bindings first:")
    print("       cd bindings/python && pip install .")
    sys.exit(1)

def main():
    parser = argparse.ArgumentParser(description="Batch process tomato images using Harvest SDK")
    parser.add_argument("image_dir", type=str, help="Directory containing farm images")
    parser.add_argument("--area", type=float, default=1000.0, help="Total farm area in square meters")
    args = parser.parse_args()

    print("Initializing C++ SDK engine...")
    sdk = harvest_sdk_python.HarvestSDK(
        confidence_threshold=0.5,
        max_image_width=1280,
        use_gpu=0,
        calibration_file=""
    )

    valid_extensions = ("*.jpg", "*.jpeg", "*.png", "*.JPG", "*.PNG")
    image_paths = []
    for ext in valid_extensions:
        image_paths.extend(glob.glob(os.path.join(args.image_dir, ext)))

    if not image_paths:
        print(f"No images found in {args.image_dir}")
        return

    print(f"Found {len(image_paths)} images. Analyzing...")
    
    samples = []
    for path in image_paths:
        # Calls C++ cv::imread natively via analyze_file for maximum speed
        result = sdk.analyze_file(path)
        if result.error_code == harvest_sdk_python.HARVEST_OK:
            samples.append(result)
            print(f"✅ {os.path.basename(path)}: {result.fruit_count} fruits, {result.estimated_weight_kg:.2f} kg")
        else:
            print(f"❌ {os.path.basename(path)}: Failed ({result.error_msg})")

    if not samples:
        print("\nNo valid samples could be processed.")
        return

    print("\nProjecting to full farm area...")
    est = sdk.project(samples, args.area)

    print("-" * 40)
    print("🌾 HARVEST ESTIMATE REPORT 🌾")
    print(f"Area Configured  : {args.area} m²")
    print(f"Samples Used     : {est.samples_used} (Rejected: {est.samples_rejected})")
    print(f"Density          : {est.weight_per_m2:.2f} kg / m²")
    print(f"Confidence (Stat): {est.confidence * 100.0:.1f} %")
    print(f"Min Yield (95%)  : {est.weight_min_kg:.2f} kg")
    print(f"Max Yield (95%)  : {est.weight_max_kg:.2f} kg")
    print(f"TOTAL YIELD      : {est.total_weight_kg:.2f} kg")
    print("-" * 40)

if __name__ == "__main__":
    main()
