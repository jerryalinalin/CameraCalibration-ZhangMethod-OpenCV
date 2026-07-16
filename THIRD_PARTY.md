# 第三方组件与数据边界

## OpenCV

本项目使用 OpenCV 的 `calib3d`、`imgproc`、`imgcodecs`、`highgui` 和 `core` 模块完成角点检测、亚像素优化、相机标定、重投影与去畸变。

- 官方仓库：<https://github.com/opencv/opencv>
- 官方标定接口：<https://docs.opencv.org/master/d9/d0c/group__calib3d.html>
- 许可证：Apache License 2.0

仓库不包含 OpenCV 源码、动态库、静态库或调试符号。使用者需通过系统包管理器或自行安装的 OpenCV 提供构建依赖。

## 示例数据

`examples/input/` 中的 7 张棋盘格照片来自本项目采集材料，只用于复现仓库内的标定流程。图片保持原始像素内容，仅采用中性文件名；未包含设备、时间、位置或身份 EXIF 信息。
