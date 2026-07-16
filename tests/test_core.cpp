#include "camera_calibration/calibration.hpp"

#include <cmath>
#include <iostream>
#include <stdexcept>
#include <vector>

namespace {

void require(bool condition, const char* message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

void require_near(double actual, double expected, double tolerance, const char* message) {
    if (std::abs(actual - expected) > tolerance) {
        throw std::runtime_error(message);
    }
}

}  // namespace

int main() {
    using camera_calibration::compute_mean_euclidean_error;
    using camera_calibration::compute_rmse;
    using camera_calibration::require_consistent_size;

    const std::vector<cv::Point2f> observed{{0.0F, 0.0F}, {3.0F, 4.0F}};
    const std::vector<cv::Point2f> projected{{0.0F, 0.0F}, {0.0F, 0.0F}};
    require_near(compute_rmse(observed, projected), std::sqrt(12.5), 1e-9,
                 "RMSE formula is incorrect");
    require_near(compute_mean_euclidean_error(observed, projected), 2.5, 1e-9,
                 "mean Euclidean error formula is incorrect");

    require_consistent_size(cv::Size(640, 480), cv::Size(640, 480), "same.jpg");
    bool mismatch_rejected = false;
    try {
        require_consistent_size(cv::Size(640, 480), cv::Size(4000, 3000), "mixed.jpg");
    } catch (const std::invalid_argument&) {
        mismatch_rejected = true;
    }
    require(mismatch_rejected, "mixed image sizes must be rejected");

    bool empty_points_rejected = false;
    try {
        compute_rmse({}, {});
    } catch (const std::invalid_argument&) {
        empty_points_rejected = true;
    }
    require(empty_points_rejected, "empty point sets must be rejected");

    std::cout << "core behavior: OK\n";
    return 0;
}
