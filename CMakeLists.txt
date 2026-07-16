cmake_minimum_required(VERSION 3.16)
project(CameraCalibrationZhangMethod LANGUAGES CXX)

find_package(OpenCV REQUIRED COMPONENTS core imgproc imgcodecs calib3d highgui)

add_library(calibration_core src/calibration.cpp)
target_include_directories(calibration_core PUBLIC include ${OpenCV_INCLUDE_DIRS})
target_link_libraries(calibration_core PUBLIC ${OpenCV_LIBS})
set_target_properties(calibration_core PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED YES)

add_executable(camera_calibration src/main.cpp)
target_link_libraries(camera_calibration PRIVATE calibration_core)
set_target_properties(camera_calibration PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED YES)

include(CTest)
if(BUILD_TESTING)
  add_executable(test_core tests/test_core.cpp)
  target_link_libraries(test_core PRIVATE calibration_core)
  set_target_properties(test_core PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED YES)
  add_test(NAME core_behavior COMMAND test_core)
endif()
