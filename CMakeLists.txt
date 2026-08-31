# cmake_minimum_required(VERSION 3.12)
# project(study_14)

# set(CMAKE_CXX_STANDARD 11)
# set(CMAKE_CXX_STANDARD_REQUIRED ON)

# find_package(OpenCV REQUIRED)
# include_directories(${OpenCV_INCLUDE_DIRS})

# # 海康 MVS SDK:头文件登记 + 库文件所在楼层 + 点名链接
# include_directories(/opt/MVS/include)
# link_directories(/opt/MVS/lib/64)

# add_executable(go main.cpp detector.cpp armor.cpp classify.cpp solver.cpp)
# target_link_libraries(go ${OpenCV_LIBS} MvCameraControl)

# # 标定程序单独一个可执行文件
# add_executable(calibrate calibrate.cpp)
# target_link_libraries(calibrate ${OpenCV_LIBS} MvCameraControl)

cmake_minimum_required(VERSION 3.12)
project(new_3)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenCV REQUIRED)
include_directories(${OpenCV_INCLUDE_DIRS})

include_directories(/opt/MVS/include)
link_directories(/opt/MVS/lib/64)

aux_source_directory(${PROJECT_SOURCE_DIR}/demo SRC_demo)
aux_source_directory(${PROJECT_SOURCE_DIR}/modelmy SRC_modelmy)
aux_source_directory(${PROJECT_SOURCE_DIR}/cali SRC_cali)

include_directories(${PROJECT_SOURCE_DIR}/demo)
include_directories(${PROJECT_SOURCE_DIR}/modelmy)
include_directories(${PROJECT_SOURCE_DIR}/cali)
include_directories(${PROJECT_SOURCE_DIR}/io)

add_executable(go main.cpp ${SRC_demo} ${SRC_modelmy} ${SRC_cali})
target_link_libraries(go ${OpenCV_LIBS} MvCameraControl)

add_executable(calibrate calibrate.cpp)
target_link_libraries(calibrate ${OpenCV_LIBS} MvCameraControl)