#pragma once

#include <opencv2/core.hpp>

#include <filesystem>
#include <string>
#include <vector>

namespace camera_calibration {

struct Options {
    std::filesystem::path input = "examples/input";
    std::filesystem::path output = "output";
    int board_cols = 8;
    int board_rows = 6;
    double square_size = 10.0;
    int min_views = 3;
    bool show = false;
};

struct ViewError {
    std::string image;
    double rmse = 0.0;
};

struct CalibrationResult {
    cv::Size image_size;
    cv::Mat camera_matrix;
    cv::Mat distortion_coefficients;
    std::vector<cv::Mat> rotation_vectors;
    std::vector<cv::Mat> translation_vectors;
    std::vector<std::string> valid_images;
    std::vector<ViewError> per_view_rmse;
    double opencv_rms = 0.0;
    double overall_rmse = 0.0;
    double mean_euclidean_error = 0.0;
};

double compute_rmse(const std::vector<cv::Point2f>& observed,
                    const std::vector<cv::Point2f>& projected);
double compute_mean_euclidean_error(const std::vector<cv::Point2f>& observed,
                                    const std::vector<cv::Point2f>& projected);
void require_consistent_size(cv::Size expected, cv::Size actual, const std::string& image_name);
Options parse_arguments(int argc, char* argv[]);
CalibrationResult run_calibration(const Options& options);

}  // namespace camera_calibration
