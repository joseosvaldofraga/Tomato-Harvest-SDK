// src/calibration_loader.hpp
//
// Tomato Harvest SDK — Calibration JSON parsing.

#pragma once

#include "internal_types.hpp"
#include <string>

namespace harvest {

class CalibrationLoader {
public:
    /**
     * Loads a calibration profile from a JSON file.
     * If fields are missing in the JSON, they fall back to default values.
     *
     * @param path Full path to the JSON file.
     * @return CalibrationProfile populated with the file's data.
     * @throws std::runtime_error if file cannot be opened or JSON is malformed.
     */
    static CalibrationProfile loadFromFile(const std::string& path);

    /**
     * Returns the built-in default profile (tomate_rasteiro_br).
     */
    static CalibrationProfile getDefaultProfile() noexcept;
};

} // namespace harvest
