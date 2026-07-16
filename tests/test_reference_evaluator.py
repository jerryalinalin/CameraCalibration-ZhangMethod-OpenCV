import importlib.util
import json
import math
from pathlib import Path
import sys
import unittest

import numpy as np


ROOT = Path(__file__).resolve().parents[1]
MODULE_PATH = ROOT / "tools" / "evaluate_sample.py"


def load_module():
    spec = importlib.util.spec_from_file_location("evaluate_sample", MODULE_PATH)
    if spec is None or spec.loader is None:
        raise RuntimeError("cannot load reference evaluator")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


class MetricTests(unittest.TestCase):
    def test_rmse_and_mean_euclidean_error(self):
        module = load_module()
        observed = np.array([[[0.0, 0.0]], [[3.0, 4.0]]], dtype=np.float32)
        projected = np.zeros_like(observed)
        rmse, mean = module.compute_errors(observed, projected)
        self.assertAlmostEqual(rmse, math.sqrt(12.5))
        self.assertAlmostEqual(mean, 2.5)

    def test_empty_points_are_rejected(self):
        module = load_module()
        with self.assertRaises(ValueError):
            module.compute_errors(np.empty((0, 1, 2)), np.empty((0, 1, 2)))


def check_results() -> None:
    result_dir = ROOT / "examples" / "results"
    metrics = json.loads((result_dir / "reference_metrics.json").read_text(encoding="utf-8"))
    assert metrics["generated_by"] == "Python OpenCV reference evaluator"
    assert metrics["image_size"] == [640, 480]
    assert metrics["valid_view_count"] == 7
    assert len(metrics["valid_images"]) == 7
    assert len(metrics["per_view_rmse"]) == 7
    assert math.isfinite(metrics["overall_rmse"])
    assert metrics["overall_rmse"] > 0.0
    assert abs(metrics["opencv_rms"] - metrics["overall_rmse"]) < 1e-6
    assert len(metrics["camera_matrix"]) == 3
    assert len(metrics["distortion_coefficients"]) == 5
    for name in ["corners_montage.jpg", "undistortion_comparison.jpg"]:
        assert (result_dir / name).is_file(), name
    print("reference results contract: OK")


if __name__ == "__main__":
    if "--check-results" in sys.argv:
        check_results()
    else:
        unittest.main()
