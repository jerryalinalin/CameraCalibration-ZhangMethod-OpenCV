#include "camera_calibration/calibration.hpp"

#include <exception>
#include <iostream>
#include <string>

namespace {

void print_usage() {
    std::cout
        << "Usage: camera_calibration [options]\n"
        << "  --input DIR         calibration image directory\n"
        << "  --output DIR        result directory\n"
        << "  --board-cols N      chessboard inner-corner columns (default: 8)\n"
        << "  --board-rows N      chessboard inner-corner rows (default: 6)\n"
        << "  --square-size VALUE physical square size (default: 10.0)\n"
        << "  --min-views N       minimum complete views (default: 3)\n"
        << "  --show              display corner detection\n"
        << "  --headless          disable windows (default)\n"
        << "  --help              show this message\n";
}

}  // namespace

int main(int argc, char* argv[]) {
    for (int index = 1; index < argc; ++index) {
        if (std::string(argv[index]) == "--help") {
            print_usage();
            return 0;
        }
    }

    try {
        const auto options = camera_calibration::parse_arguments(argc, argv);
        const auto result = camera_calibration::run_calibration(options);
        std::cout << "valid views: " << result.valid_images.size() << '\n'
                  << "OpenCV RMS: " << result.opencv_rms << " px\n"
                  << "overall RMSE: " << result.overall_rmse << " px\n"
                  << "mean Euclidean error: " << result.mean_euclidean_error << " px\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "calibration failed: " << error.what() << '\n';
        return 1;
    }
}
