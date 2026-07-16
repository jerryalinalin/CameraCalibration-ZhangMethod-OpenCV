#include "camera_calibration/calibration.hpp"

#include <opencv2/calib3d.hpp>
#include <opencv2/highgui.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>

#include <algorithm>
#include <cmath>
#include <cctype>
#include <iostream>
#include <stdexcept>
#include <utility>

namespace camera_calibration {
namespace {

void require_matching_points(const std::vector<cv::Point2f>& observed,
                             const std::vector<cv::Point2f>& projected) {
    if (observed.empty() || observed.size() != projected.size()) {
        throw std::invalid_argument("point sets must be non-empty and have equal size");
    }
}

std::vector<std::filesystem::path> list_images(const std::filesystem::path& input) {
    if (!std::filesystem::is_directory(input)) {
        throw std::invalid_argument("input directory does not exist: " + input.string());
    }

    std::vector<std::filesystem::path> images;
    for (const auto& entry : std::filesystem::directory_iterator(input)) {
        if (!entry.is_regular_file()) {
            continue;
        }
        std::string extension = entry.path().extension().string();
        std::transform(extension.begin(), extension.end(), extension.begin(),
                       [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
        if (extension == ".jpg" || extension == ".jpeg" || extension == ".png" ||
            extension == ".bmp") {
            images.push_back(entry.path());
        }
    }
    std::sort(images.begin(), images.end());
    if (images.empty()) {
        throw std::invalid_argument("input directory contains no supported images");
    }
    return images;
}

std::vector<cv::Point3f> make_object_points(cv::Size board_size, double square_size) {
    std::vector<cv::Point3f> points;
    points.reserve(static_cast<std::size_t>(board_size.area()));
    for (int row = 0; row < board_size.height; ++row) {
        for (int col = 0; col < board_size.width; ++col) {
            points.emplace_back(static_cast<float>(col * square_size),
                                static_cast<float>(row * square_size), 0.0F);
        }
    }
    return points;
}

std::string require_value(int argc, char* argv[], int& index, const std::string& option) {
    if (index + 1 >= argc) {
        throw std::invalid_argument("missing value for " + option);
    }
    return argv[++index];
}

void validate_options(const Options& options) {
    if (options.board_cols < 2 || options.board_rows < 2) {
        throw std::invalid_argument("board dimensions must both be at least 2");
    }
    if (options.square_size <= 0.0) {
        throw std::invalid_argument("square size must be positive");
    }
    if (options.min_views < 3) {
        throw std::invalid_argument("minimum valid views must be at least 3");
    }
}

void write_result(const std::filesystem::path& path, const Options& options,
                  const CalibrationResult& result) {
    cv::FileStorage storage(path.string(), cv::FileStorage::WRITE);
    if (!storage.isOpened()) {
        throw std::runtime_error("cannot write calibration file: " + path.string());
    }

    storage << "calibration_model" << "pinhole";
    storage << "calibration_flags" << "CALIB_FIX_K3";
    storage << "image_width" << result.image_size.width;
    storage << "image_height" << result.image_size.height;
    storage << "board_cols" << options.board_cols;
    storage << "board_rows" << options.board_rows;
    storage << "square_size" << options.square_size;
    storage << "camera_matrix" << result.camera_matrix;
    storage << "distortion_coefficients" << result.distortion_coefficients;
    storage << "opencv_rms" << result.opencv_rms;
    storage << "overall_rmse" << result.overall_rmse;
    storage << "mean_euclidean_error" << result.mean_euclidean_error;

    storage << "valid_images" << "[";
    for (const auto& image : result.valid_images) {
        storage << image;
    }
    storage << "]";

    storage << "per_view_rmse" << "[";
    for (const auto& view : result.per_view_rmse) {
        storage << "{" << "image" << view.image << "rmse" << view.rmse << "}";
    }
    storage << "]";

    storage << "rotation_vectors" << "[";
    for (const auto& vector : result.rotation_vectors) {
        storage << vector;
    }
    storage << "]";
    storage << "translation_vectors" << "[";
    for (const auto& vector : result.translation_vectors) {
        storage << vector;
    }
    storage << "]";
}

}  // namespace

double compute_rmse(const std::vector<cv::Point2f>& observed,
                    const std::vector<cv::Point2f>& projected) {
    require_matching_points(observed, projected);
    double squared_error = 0.0;
    for (std::size_t index = 0; index < observed.size(); ++index) {
        const double dx = static_cast<double>(observed[index].x - projected[index].x);
        const double dy = static_cast<double>(observed[index].y - projected[index].y);
        squared_error += dx * dx + dy * dy;
    }
    return std::sqrt(squared_error / static_cast<double>(observed.size()));
}

double compute_mean_euclidean_error(const std::vector<cv::Point2f>& observed,
                                    const std::vector<cv::Point2f>& projected) {
    require_matching_points(observed, projected);
    double total_distance = 0.0;
    for (std::size_t index = 0; index < observed.size(); ++index) {
        const double dx = static_cast<double>(observed[index].x - projected[index].x);
        const double dy = static_cast<double>(observed[index].y - projected[index].y);
        total_distance += std::hypot(dx, dy);
    }
    return total_distance / static_cast<double>(observed.size());
}

void require_consistent_size(cv::Size expected, cv::Size actual, const std::string& image_name) {
    if (expected != actual) {
        throw std::invalid_argument("mixed image size at " + image_name + ": expected " +
                                    std::to_string(expected.width) + "x" +
                                    std::to_string(expected.height) + ", got " +
                                    std::to_string(actual.width) + "x" +
                                    std::to_string(actual.height));
    }
}

Options parse_arguments(int argc, char* argv[]) {
    Options options;
    for (int index = 1; index < argc; ++index) {
        const std::string argument = argv[index];
        if (argument == "--input") {
            options.input = require_value(argc, argv, index, argument);
        } else if (argument == "--output") {
            options.output = require_value(argc, argv, index, argument);
        } else if (argument == "--board-cols") {
            options.board_cols = std::stoi(require_value(argc, argv, index, argument));
        } else if (argument == "--board-rows") {
            options.board_rows = std::stoi(require_value(argc, argv, index, argument));
        } else if (argument == "--square-size") {
            options.square_size = std::stod(require_value(argc, argv, index, argument));
        } else if (argument == "--min-views") {
            options.min_views = std::stoi(require_value(argc, argv, index, argument));
        } else if (argument == "--show") {
            options.show = true;
        } else if (argument == "--headless") {
            options.show = false;
        } else {
            throw std::invalid_argument("unknown option: " + argument);
        }
    }
    validate_options(options);
    return options;
}

CalibrationResult run_calibration(const Options& options) {
    validate_options(options);
    const auto image_paths = list_images(options.input);
    const cv::Size board_size(options.board_cols, options.board_rows);

    std::vector<std::vector<cv::Point2f>> image_points;
    std::vector<cv::Mat> valid_images;
    CalibrationResult result;

    const auto corners_dir = options.output / "corners";
    std::filesystem::create_directories(corners_dir);

    for (const auto& path : image_paths) {
        cv::Mat image = cv::imread(path.string(), cv::IMREAD_COLOR);
        if (image.empty()) {
            throw std::runtime_error("cannot read image: " + path.string());
        }
        if (result.image_size.empty()) {
            result.image_size = image.size();
        } else {
            require_consistent_size(result.image_size, image.size(), path.filename().string());
        }

        std::vector<cv::Point2f> corners;
        const bool found = cv::findChessboardCorners(
            image, board_size, corners, cv::CALIB_CB_ADAPTIVE_THRESH | cv::CALIB_CB_NORMALIZE_IMAGE);
        if (!found || corners.size() != static_cast<std::size_t>(board_size.area())) {
            std::cerr << "skip image without complete board: " << path.filename().string() << '\n';
            continue;
        }

        cv::Mat gray;
        cv::cvtColor(image, gray, cv::COLOR_BGR2GRAY);
        cv::cornerSubPix(gray, corners, cv::Size(11, 11), cv::Size(-1, -1),
                         cv::TermCriteria(cv::TermCriteria::EPS | cv::TermCriteria::COUNT, 30,
                                          0.01));

        cv::Mat annotated = image.clone();
        cv::drawChessboardCorners(annotated, board_size, corners, true);
        const auto annotated_path = corners_dir / (path.stem().string() + "_corners.jpg");
        if (!cv::imwrite(annotated_path.string(), annotated)) {
            throw std::runtime_error("cannot write annotated image: " + annotated_path.string());
        }
        if (options.show) {
            cv::imshow("Detected corners", annotated);
            cv::waitKey(250);
        }

        image_points.push_back(std::move(corners));
        valid_images.push_back(std::move(image));
        result.valid_images.push_back(path.filename().string());
    }

    if (options.show) {
        cv::destroyAllWindows();
    }
    if (image_points.size() < static_cast<std::size_t>(options.min_views)) {
        throw std::runtime_error("not enough valid calibration views: " +
                                 std::to_string(image_points.size()));
    }

    const auto object_template = make_object_points(board_size, options.square_size);
    const std::vector<std::vector<cv::Point3f>> object_points(image_points.size(),
                                                              object_template);
    result.camera_matrix = cv::Mat::eye(3, 3, CV_64F);
    result.distortion_coefficients = cv::Mat::zeros(1, 5, CV_64F);
    result.opencv_rms = cv::calibrateCamera(
        object_points, image_points, result.image_size, result.camera_matrix,
        result.distortion_coefficients, result.rotation_vectors, result.translation_vectors,
        cv::CALIB_FIX_K3);

    double total_squared_error = 0.0;
    double total_distance = 0.0;
    std::size_t total_points = 0;
    for (std::size_t index = 0; index < image_points.size(); ++index) {
        std::vector<cv::Point2f> projected;
        cv::projectPoints(object_points[index], result.rotation_vectors[index],
                          result.translation_vectors[index], result.camera_matrix,
                          result.distortion_coefficients, projected);
        result.per_view_rmse.push_back(
            {result.valid_images[index], compute_rmse(image_points[index], projected)});
        for (std::size_t point = 0; point < projected.size(); ++point) {
            const double dx = static_cast<double>(image_points[index][point].x - projected[point].x);
            const double dy = static_cast<double>(image_points[index][point].y - projected[point].y);
            total_squared_error += dx * dx + dy * dy;
            total_distance += std::hypot(dx, dy);
        }
        total_points += projected.size();
    }
    result.overall_rmse = std::sqrt(total_squared_error / static_cast<double>(total_points));
    result.mean_euclidean_error = total_distance / static_cast<double>(total_points);

    write_result(options.output / "calibration.yaml", options, result);
    cv::Mat undistorted;
    cv::undistort(valid_images.front(), undistorted, result.camera_matrix,
                  result.distortion_coefficients);
    if (!cv::imwrite((options.output / "undistorted_first.jpg").string(), undistorted)) {
        throw std::runtime_error("cannot write undistorted sample");
    }

    return result;
}

}  // namespace camera_calibration
