cmake_minimum_required(VERSION 3.21)

project(NumericalLab LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(SFML 2.6 COMPONENTS graphics window system CONFIG REQUIRED)
find_package(imgui CONFIG REQUIRED)
find_package(ImGui-SFML CONFIG REQUIRED)
find_package(implot CONFIG REQUIRED)
find_package(Eigen3 CONFIG REQUIRED)

add_executable(NumericalLab
    src/main.cpp
 "src/bitsection.cpp" "src/bitsection.h" "src/math_func.h" "src/math_func.cpp" "src/tests.h")

target_link_libraries(NumericalLab PRIVATE
    sfml-graphics
    sfml-window
    sfml-system
    imgui::imgui
    ImGui-SFML::ImGui-SFML
    implot::implot
    Eigen3::Eigen
)

add_executable(SystemLab src/system_main.cpp src/linear_solvers.h src/newton_system.h)
target_link_libraries(SystemLab PRIVATE Eigen3::Eigen)