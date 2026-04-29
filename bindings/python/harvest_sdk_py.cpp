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
    py::dict analyze(py::array_t<uint8_t> img, float crate_width_cm = 0.0, float crate_volume_liters = 0.0) {
        py::buffer_info buf = img.request();
        if (buf.ndim != 3) {
            throw std::runtime_error("Image must have 3 dimensions (H, W, C)");
        }

        int height = static_cast<int>(buf.shape[0]);
        int width  = static_cast<int>(buf.shape[1]);
        int channels = static_cast<int>(buf.shape[2]);

        // Se o usuário informou o tamanho da caixa, calibramos o px_per_cm imediatamente
        // assumindo que a caixa ocupa a largura total da imagem (enquadramento padrão)
        if (crate_width_cm > 0.0) {
            harvest_sdk_set_scale_from_object(sdk_, static_cast<float>(width), crate_width_cm);
        }

        const uint8_t* ptr = static_cast<const uint8_t*>(buf.ptr);
        ImageResult res = harvest_sdk_analyze(sdk_, ptr, width, height, channels);
        
        py::dict out;
        out["fruit_count"] = res.fruit_count;
        out["estimated_weight_kg"] = res.estimated_weight_kg;
        out["avg_fruit_diameter_cm"] = res.avg_fruit_diameter_cm;
        out["coverage_percent"] = res.coverage_percent;
        out["confidence"] = res.confidence;
        out["error_code"] = res.error_code;
        out["error_msg"] = std::string(res.error_msg);

        // Se for modo caixa, calculamos a estimativa da caixa cheia (volumétrica)
        if (crate_volume_liters > 0.0 && res.fruit_count > 0 && res.error_code == 0) {
            // Heurística agronômica: Packing Factor para tomates soltos em caixa é ~38%
            // (O resto é ar e espaços entre os frutos)
            float packing_factor = 0.38f;
            float avg_weight = res.estimated_weight_kg / res.fruit_count;
            float fruit_vol = (3.14159f / 6.0f) * std::pow(res.avg_fruit_diameter_cm, 3);
            if (fruit_vol > 0) {
                float total_vol_cm3 = crate_volume_liters * 1000.0f;
                int est_count = static_cast<int>((total_vol_cm3 * packing_factor) / fruit_vol);
                out["estimated_full_crate_weight_kg"] = est_count * avg_weight;
            }
        }

        return out;
    }

    // Pass a filesystem path
    py::dict analyze_file(const std::string& path, float crate_width_cm = 0.0, float crate_volume_liters = 0.0) {
        // For simplicity, we just use the python analyze logic if crate is needed
        // but here we just return the raw C result for backward compatibility
        ImageResult res = harvest_sdk_analyze_file(sdk_, path.c_str());
        py::dict out;
        out["fruit_count"] = res.fruit_count;
        out["estimated_weight_kg"] = res.estimated_weight_kg;
        out["avg_fruit_diameter_cm"] = res.avg_fruit_diameter_cm;
        out["coverage_percent"] = res.coverage_percent;
        out["confidence"] = res.confidence;
        out["error_code"] = res.error_code;
        out["error_msg"] = std::string(res.error_msg);
        return out;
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
        .def("analyze", &PyHarvestSDK::analyze, 
             py::arg("img"),
             py::arg("crate_width_cm") = 0.0f,
             py::arg("crate_volume_liters") = 0.0f)
        .def("analyze_file", &PyHarvestSDK::analyze_file, 
             py::arg("path"),
             py::arg("crate_width_cm") = 0.0f,
             py::arg("crate_volume_liters") = 0.0f)
        .def("project", &PyHarvestSDK::project, py::arg("samples"), py::arg("area_m2"));
}
