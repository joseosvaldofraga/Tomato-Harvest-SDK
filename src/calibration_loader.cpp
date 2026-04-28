// src/calibration_loader.cpp

#include "calibration_loader.hpp"
#include <nlohmann/json.hpp>
#include <fstream>
#include <stdexcept>

using json = nlohmann::json;

namespace harvest {

CalibrationProfile CalibrationLoader::getDefaultProfile() noexcept
{
    CalibrationProfile p;
    p.variety_name = "tomate_rasteiro_br";
    p.version      = "1.0";

    // Red tomato — HSV range 1 (H near 0°)
    p.hsv_ranges[0] = {0, 10, 120, 255, 50, 255};
    // Red tomato — HSV range 2 (H near 180°, wrap-around)
    p.hsv_ranges[1] = {160, 180, 120, 255, 50, 255};

    // Cubic polynomial coefficients
    p.weight_model.a         =  0.0003f;
    p.weight_model.b         = -0.0045f;
    p.weight_model.c         =  0.0680f;
    p.weight_model.intercept = -0.0900f;

    p.px_per_cm           = 0.0f;       // 0 = auto heuristic
    p.min_fruit_area_px2  = 400.0f;     // ~20x20px min blob
    p.max_fruit_area_px2  = 40000.0f;   // ~200x200px max blob

    return p;
}

CalibrationProfile CalibrationLoader::loadFromFile(const std::string& path)
{
    std::ifstream file(path);
    if (!file.is_open()) {
        throw std::runtime_error("Failed to open calibration file: " + path);
    }

    json j;
    try {
        file >> j;
    } catch (const json::parse_error& e) {
        throw std::runtime_error(std::string("JSON parse error in ") + path + ": " + e.what());
    }

    // Start with safe defaults, override what is present in the JSON
    CalibrationProfile p = getDefaultProfile();

    if (j.contains("variety_name")) p.variety_name = j["variety_name"];
    if (j.contains("version"))      p.version = j["version"];

    if (j.contains("hsv_color_ranges") && j["hsv_color_ranges"].is_array()) {
        const auto& ranges = j["hsv_color_ranges"];
        if (ranges.size() >= 2) {
            for (int i = 0; i < 2; ++i) {
                const auto& r = ranges[i];
                p.hsv_ranges[i].h_low  = r.value("h_low",  p.hsv_ranges[i].h_low);
                p.hsv_ranges[i].h_high = r.value("h_high", p.hsv_ranges[i].h_high);
                p.hsv_ranges[i].s_low  = r.value("s_low",  p.hsv_ranges[i].s_low);
                p.hsv_ranges[i].s_high = r.value("s_high", p.hsv_ranges[i].s_high);
                p.hsv_ranges[i].v_low  = r.value("v_low",  p.hsv_ranges[i].v_low);
                p.hsv_ranges[i].v_high = r.value("v_high", p.hsv_ranges[i].v_high);
            }
        }
    }

    if (j.contains("weight_regression")) {
        const auto& w = j["weight_regression"];
        p.weight_model.a         = w.value("a", p.weight_model.a);
        p.weight_model.b         = w.value("b", p.weight_model.b);
        p.weight_model.c         = w.value("c", p.weight_model.c);
        p.weight_model.intercept = w.value("intercept", p.weight_model.intercept);
    }

    if (j.contains("diameter_estimation")) {
        const auto& d = j["diameter_estimation"];
        p.px_per_cm = d.value("px_per_cm_default", p.px_per_cm);
        p.expected_median_diameter_cm = d.value("expected_median_diameter_cm", p.expected_median_diameter_cm);
        p.auto_calibrate_on_median = d.value("auto_calibrate_on_median", p.auto_calibrate_on_median);
    }

    if (j.contains("morphology")) {
        const auto& m = j["morphology"];
        p.min_fruit_area_px2 = m.value("min_fruit_area_px2", p.min_fruit_area_px2);
        p.max_fruit_area_px2 = m.value("max_fruit_area_px2", p.max_fruit_area_px2);
        p.min_circularity    = m.value("min_circularity", p.min_circularity);
    }

    return p;
}

} // namespace harvest
