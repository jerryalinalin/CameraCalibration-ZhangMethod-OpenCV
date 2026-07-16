"""Independent Python/OpenCV reference evaluation for the bundled sample dataset."""

import argparse
import json
import math
from pathlib import Path

import cv2
import numpy as np


BOARD_SIZE = (8, 6)
SQUARE_SIZE = 10.0
MIN_VIEWS = 3


def compute_errors(observed: np.ndarray, projected: np.ndarray) -> tuple[float, float]:
    if observed.size == 0 or observed.shape != projected.shape:
        raise ValueError("point sets must be non-empty and have equal shape")
    differences = observed.reshape(-1, 2).astype(np.float64) - projected.reshape(-1, 2)
    squared_distances = np.sum(differences * differences, axis=1)
    rmse = math.sqrt(float(np.mean(squared_distances)))
    mean_euclidean = float(np.mean(np.sqrt(squared_distances)))
    return rmse, mean_euclidean


def list_images(input_dir: Path) -> list[Path]:
    supported = {".jpg", ".jpeg", ".png", ".bmp"}
    images = sorted(path for path in input_dir.iterdir() if path.suffix.lower() in supported)
    if not images:
        raise ValueError(f"no calibration images in {input_dir}")
    return images


def object_template() -> np.ndarray:
    points = np.zeros((BOARD_SIZE[0] * BOARD_SIZE[1], 3), dtype=np.float32)
    points[:, :2] = np.mgrid[0 : BOARD_SIZE[0], 0 : BOARD_SIZE[1]].T.reshape(-1, 2)
    points[:, :2] *= SQUARE_SIZE
    return points


def label_image(image: np.ndarray, label: str) -> np.ndarray:
    result = image.copy()
    cv2.rectangle(result, (0, 0), (result.shape[1], 34), (20, 20, 20), -1)
    cv2.putText(result, label, (10, 24), cv2.FONT_HERSHEY_SIMPLEX, 0.65, (255, 255, 255),
                2, cv2.LINE_AA)
    return result


def build_montage(images: list[np.ndarray]) -> np.ndarray:
    tiles = [cv2.resize(image, (320, 240), interpolation=cv2.INTER_AREA) for image in images]
    blank = np.zeros_like(tiles[0])
    while len(tiles) < 8:
        tiles.append(blank.copy())
    return np.vstack([np.hstack(tiles[:4]), np.hstack(tiles[4:8])])


def evaluate(input_dir: Path, output_dir: Path) -> dict:
    output_dir.mkdir(parents=True, exist_ok=True)
    image_paths = list_images(input_dir)
    expected_size = None
    image_points: list[np.ndarray] = []
    valid_images: list[str] = []
    source_images: list[np.ndarray] = []
    annotated_images: list[np.ndarray] = []
    rejected_images: list[str] = []

    flags = cv2.CALIB_CB_ADAPTIVE_THRESH | cv2.CALIB_CB_NORMALIZE_IMAGE
    criteria = (cv2.TERM_CRITERIA_EPS | cv2.TERM_CRITERIA_COUNT, 30, 0.01)
    for path in image_paths:
        image = cv2.imread(str(path), cv2.IMREAD_COLOR)
        if image is None:
            raise ValueError(f"cannot read {path}")
        size = (image.shape[1], image.shape[0])
        if expected_size is None:
            expected_size = size
        elif size != expected_size:
            raise ValueError(f"mixed image size at {path.name}: {size} != {expected_size}")

        found, corners = cv2.findChessboardCorners(image, BOARD_SIZE, flags)
        if not found or corners is None or len(corners) != BOARD_SIZE[0] * BOARD_SIZE[1]:
            rejected_images.append(path.name)
            continue
        gray = cv2.cvtColor(image, cv2.COLOR_BGR2GRAY)
        corners = cv2.cornerSubPix(gray, corners, (11, 11), (-1, -1), criteria)
        annotated = image.copy()
        cv2.drawChessboardCorners(annotated, BOARD_SIZE, corners, True)
        annotated_images.append(label_image(annotated, path.name))
        image_points.append(corners)
        valid_images.append(path.name)
        source_images.append(image)

    if expected_size is None or len(image_points) < MIN_VIEWS:
        raise ValueError(f"not enough valid views: {len(image_points)}")

    template = object_template()
    object_points = [template.copy() for _ in image_points]
    opencv_rms, camera_matrix, distortion, rvecs, tvecs = cv2.calibrateCamera(
        object_points,
        image_points,
        expected_size,
        None,
        None,
        flags=cv2.CALIB_FIX_K3,
    )

    per_view = []
    total_squared = 0.0
    total_distance = 0.0
    total_points = 0
    for name, observed, object_view, rvec, tvec in zip(
        valid_images, image_points, object_points, rvecs, tvecs
    ):
        projected, _ = cv2.projectPoints(object_view, rvec, tvec, camera_matrix, distortion)
        rmse, mean_euclidean = compute_errors(observed, projected)
        differences = observed.reshape(-1, 2).astype(np.float64) - projected.reshape(-1, 2)
        squared = np.sum(differences * differences, axis=1)
        total_squared += float(np.sum(squared))
        total_distance += float(np.sum(np.sqrt(squared)))
        total_points += len(squared)
        per_view.append(
            {"image": name, "rmse": rmse, "mean_euclidean_error": mean_euclidean}
        )

    overall_rmse = math.sqrt(total_squared / total_points)
    overall_mean = total_distance / total_points
    undistorted = cv2.undistort(source_images[0], camera_matrix, distortion)
    comparison = np.hstack(
        [label_image(source_images[0], "Original"), label_image(undistorted, "Undistorted")]
    )
    cv2.imwrite(str(output_dir / "corners_montage.jpg"), build_montage(annotated_images))
    cv2.imwrite(str(output_dir / "undistortion_comparison.jpg"), comparison)

    metrics = {
        "generated_by": "Python OpenCV reference evaluator",
        "opencv_version": cv2.__version__,
        "calibration_model": "pinhole",
        "calibration_flags": ["CALIB_FIX_K3"],
        "image_size": list(expected_size),
        "board_inner_corners": list(BOARD_SIZE),
        "square_size": SQUARE_SIZE,
        "valid_view_count": len(valid_images),
        "valid_images": valid_images,
        "rejected_images": rejected_images,
        "opencv_rms": float(opencv_rms),
        "overall_rmse": overall_rmse,
        "mean_euclidean_error": overall_mean,
        "per_view_rmse": per_view,
        "camera_matrix": camera_matrix.tolist(),
        "distortion_coefficients": distortion.reshape(-1).tolist(),
        "rotation_vectors": [vector.reshape(-1).tolist() for vector in rvecs],
        "translation_vectors": [vector.reshape(-1).tolist() for vector in tvecs],
    }
    (output_dir / "reference_metrics.json").write_text(
        json.dumps(metrics, ensure_ascii=False, indent=2) + "\n", encoding="utf-8"
    )
    return metrics


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--input", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    metrics = evaluate(args.input, args.output)
    print(f"valid views: {metrics['valid_view_count']}")
    print(f"OpenCV RMS: {metrics['opencv_rms']:.6f} px")
    print(f"overall RMSE: {metrics['overall_rmse']:.6f} px")
    print(f"mean Euclidean error: {metrics['mean_euclidean_error']:.6f} px")


if __name__ == "__main__":
    main()
