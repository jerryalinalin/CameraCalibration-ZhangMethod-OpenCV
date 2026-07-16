# Camera Calibration: Zhang Method

基于 C++17 与 OpenCV 的棋盘格相机标定项目。程序从多视角图像中提取亚像素角点，估计针孔相机内参、畸变系数和逐视图外参，并输出标准重投影误差与去畸变结果。

![七视图角点检测结果](examples/results/corners_montage.jpg)

## 项目特点

- 使用 `findChessboardCorners` 与 `cornerSubPix` 完成 `8×6` 内角点检测和亚像素优化。
- 校验所有输入图像尺寸一致；混合分辨率会直接失败，不自动缩放标定数据。
- 使用 `calibrateCamera` 估计内参、畸变、旋转向量和平移向量，固定三阶径向项 `k3`。
- 同时输出 OpenCV 返回 RMS、按全部角点计算的总体 RMSE、平均欧氏误差和逐视图 RMSE。
- 结果包含图像尺寸、棋盘参数、有效图片清单、相机矩阵、畸变系数与外参。
- 默认无界面运行，支持 Linux、Visual Studio 与 GitHub Actions 的 CMake 流程。

## 样例参考结果

仓库使用 7 张统一为 `640×480` 的真实棋盘格照片进行独立参考复算，棋盘规格为 `8×6` 个内角点，方格尺寸参数为 `10.0`。

| 指标 | 参考结果 |
| --- | ---: |
| 有效视图 | 7 / 7 |
| OpenCV RMS | 0.341935 px |
| 总体重投影 RMSE | 0.341935 px |
| 平均欧氏误差 | 0.281962 px |

这些数值由 Python OpenCV 4.12 参考脚本生成，用于独立核对数据集和误差公式；它们不代表本机已经完成 C++ 编译。完整矩阵、畸变参数与逐图结果见 [`reference_metrics.json`](examples/results/reference_metrics.json)。

![首张样例去畸变对比](examples/results/undistortion_comparison.jpg)

## 构建

### Ubuntu / Debian

```bash
sudo apt-get update
sudo apt-get install -y build-essential cmake libopencv-dev
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

### Windows / Visual Studio 2022

安装“使用 C++ 的桌面开发”、CMake 和 OpenCV 后运行：

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 `
  -DOpenCV_DIR="C:/path/to/opencv/build" -DBUILD_TESTING=ON
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

项目不提交 `.sln`、`.vcxproj` 或本机 OpenCV 属性表。需要传统 Visual Studio 解决方案时，可由 CMake 在当前机器上生成。

## 运行

使用仓库样例进行无界面标定：

```bash
./build/camera_calibration \
  --input examples/input \
  --output output \
  --board-cols 8 \
  --board-rows 6 \
  --square-size 10.0 \
  --min-views 3 \
  --headless
```

Windows 多配置构建的可执行文件通常位于 `build/Release/`：

```powershell
.\build\Release\camera_calibration.exe `
  --input examples\input `
  --output output `
  --headless
```

添加 `--show` 可逐图显示角点检测窗口。`--help` 可查看全部参数。

输出目录包含：

```text
output/
├── calibration.yaml       # 内参、畸变、外参、数据集元信息和误差
├── undistorted_first.jpg  # 首个有效视图的去畸变结果
└── corners/               # 每张有效图片的角点可视化
```

平移向量与 `--square-size` 使用同一世界单位。例如方格边长实际为 10 mm 且参数输入 `10.0` 时，平移向量单位为 mm，不是像素。

## 输入要求

- 所有照片必须来自同一相机、同一分辨率和固定焦距设置。
- 棋盘格应保持平整，方格边长需准确测量。
- 图像应覆盖不同位置和姿态，并尽量覆盖画面边缘。
- `--board-cols` 与 `--board-rows` 表示内角点数量，不是黑白方格数量。
- 建议采集 10 至 20 张质量良好的视图；仓库的 7 张样例主要用于演示和回归测试。

## 参考复算

安装 `opencv-python`、`numpy` 与 `Pillow` 后，可重新生成参考结果：

```bash
python tools/evaluate_sample.py --input examples/input --output examples/results
python -m unittest tests/test_reference_evaluator.py -v
python tests/test_reference_evaluator.py --check-results
```

## 项目结构

```text
├── include/camera_calibration/  # 公共数据结构与误差接口
├── src/                         # 标定流程和 CLI
├── tests/                       # C++ 行为测试与仓库契约
├── tools/                       # Python OpenCV 独立参考复算
├── examples/input/              # 7 张统一尺寸样例
├── examples/results/            # 可核验指标与结果图
└── docs/technical_report.md     # 原理、实现与结果说明
```

## 文档与边界

- [技术报告](docs/technical_report.md)
- [第三方组件与数据边界](THIRD_PARTY.md)
- [MIT License](LICENSE)

样例标定参数只对应当前数据集，不应直接用于其他相机。实际部署前应使用目标设备重新采集数据，并结合去畸变效果、视图覆盖和下游任务误差共同验证。
