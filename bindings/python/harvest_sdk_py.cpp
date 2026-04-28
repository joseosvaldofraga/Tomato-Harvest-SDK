// bindings/python/harvest_sdk_py.cpp
//
// Python Bindings for Tomato Harvest SDK using pybind11.

#include <pybind11/pybind11.h>
#include <pybind11/numpy.h>
#include <pybind11/stl.h>
#include "harvest_sdk.h"
#include <stdexcept>
#include <vector>
#include <string>

namespace py = pybind11;

// Wrapper for the SDK instance to manage RAII cleanly in Python
class PyHarvestSDK {
public:
    PyHarvestSDK(float confidence_threshold, int max_image_width, int use_gpu, const std::string& calibration_file) {
        HarvestConfig config{};
        config.confidence_threshold = confidence_threshold;
        config.max_image_width = max_image_width;
        config.use_gpu = use_gpu;
        config.calibration_file = calibration_file.empty() ? nullptr : calibration_file.c_str();

        sdk_ = harvest_sdk_create(config);
        if (!sdk_) {
            throw std::runtime_error("Failed to create HarvestSDK");
        }
    }

    ~PyHarvestSDK() {
        if (sdk_) {
            harvest_sdk_destroy(sdk_);
            sdk_ = nullptr;
        }
    }

    // Pass a numpy array (e.g. from cv2.imread or PIL)
    ImageResult analyze(py::array_t<uint8_t> img) {
        py::buffer_info buf = img.request();
        if (buf.ndim != 3) {
            throw std::runtime_error("Image must have 3 dimensions (H, W, C)");
        }

        int height = static_cast<int>(buf.shape[0]);
        int width  = static_cast<int>(buf.shape[1]);
        int channels = static_cast<int>(buf.shape[2]);

        if (channels != 3 && channels != 4) {
            throw std::runtime_error("Image must be RGB (3 channels) or RGBA (4 channels)");
        }

        const uint8_t* ptr = static_cast<const uint8_t*>(buf.ptr);
        return harvest_sdk_analyze(sdk_, ptr, width, height, channels);
    }

    // Pass a filesystem path
    ImageResult analyze_file(const std::string& path) {
        return harvest_sdk_analyze_file(sdk_, path.c_str());
    }

    // Projects a list of ImageResult instances into a full Farm estimate
    HarvestEstimate project(const std::vector<ImageResult>& samples, float area_m2) {
        return harvest_sdk_project(sdk_, samples.data(), static_cast<int>(samples.size()), area_m2);
    }

private:
    HarvestSDK* sdk_ = nullptr;
};

PYBIND11_MODULE(harvest_sdk_python, m) {
    m.doc() = "Tomato Harvest SDK — Official Python Bindings";

    m.attr("HARVEST_OK")             = HARVEST_OK;
    m.attr("HARVEST_ERR_INTERNAL")   = HARVEST_ERR_INTERNAL;
    m.attr("HARVEST_ERR_NO_OPENCV")  = HARVEST_ERR_NO_OPENCV;
    m.attr("HARVEST_ERR_NO_SAMPLES") = HARVEST_ERR_NO_SAMPLES;

    py::class_<ImageResult>(m, "ImageResult")
        .def(py::init<>())
        .def_readonly("fruit_count", &ImageResult::fruit_count)
        .def_readonly("estimated_weight_kg", &ImageResult::estimated_weight_kg)
        .def_readonly("avg_fruit_diameter_cm", &ImageResult::avg_fruit_diameter_cm)
        .def_readonly("coverage_percent", &ImageResult::coverage_percent)
        .def_readonly("confidence", &ImageResult::confidence)
        .def_readonly("error_code", &ImageResult::error_code)
        .def_property_readonly("error_msg", [](const ImageResult& r) { return std::string(r.error_msg); });

    py::class_<HarvestEstimate>(m, "HarvestEstimate")
        .def(py::init<>())
        .def_readonly("total_weight_kg", &HarvestEstimate::total_weight_kg)
        .def_readonly("weight_min_kg", &HarvestEstimate::weight_min_kg)
        .def_readonly("weight_max_kg", &HarvestEstimate::weight_max_kg)
        .def_readonly("weight_per_m2", &HarvestEstimate::weight_per_m2)
        .def_readonly("confidence", &HarvestEstimate::confidence)
        .def_readonly("samples_used", &HarvestEstimate::samples_used)
        .def_readonly("samples_rejected", &HarvestEstimate::samples_rejected);

    py::class_<PyHarvestSDK>(m, "HarvestSDK")
        .def(py::init<float, int, int, const std::string&>(),
             py::arg("confidence_threshold") = 0.5f,
             py::arg("max_image_width") = 1280,
             py::arg("use_gpu") = 0,
             py::arg("calibration_file") = "")
        .def("analyze", &PyHarvestSDK::analyze, py::arg("img_numpy_array"))
        .def("analyze_file", &PyHarvestSDK::analyze_file, py::arg("image_path"))
        .def("project", &PyHarvestSDK::project, py::arg("samples"), py::arg("area_m2"));
}
