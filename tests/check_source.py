from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]


def require(path: str, *needles: str) -> None:
    text = (ROOT / path).read_text(encoding="utf-8")
    for needle in needles:
        if needle not in text:
            raise AssertionError(f"{path}: missing {needle!r}")


def main() -> None:
    require(
        "CMakeLists.txt",
        "find_package(OpenCV REQUIRED",
        "CXX_STANDARD 17",
        "add_executable(camera_calibration",
        "add_test(NAME core_behavior",
    )
    require(
        "include/camera_calibration/calibration.hpp",
        "compute_rmse",
        "compute_mean_euclidean_error",
        "require_consistent_size",
        "CalibrationResult",
    )
    require(
        "src/calibration.cpp",
        "CALIB_FIX_K3",
        "camera_matrix",
        "distortion_coefficients",
        "overall_rmse",
        "per_view_rmse",
        "valid_images",
        "std::filesystem::create_directories",
    )
    require("src/main.cpp", "parse_arguments", "run_calibration")

    source = "\n".join(
        path.read_text(encoding="utf-8")
        for path in [ROOT / "src" / "calibration.cpp", ROOT / "src" / "main.cpp"]
    )
    forbidden = ["system(", "D:\\\\", "C:\\\\Users", "opencv_world460d"]
    for needle in forbidden:
        if needle in source:
            raise AssertionError(f"forbidden source fragment: {needle!r}")

    print("source contract: OK")


if __name__ == "__main__":
    main()
