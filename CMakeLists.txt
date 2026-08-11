cmake_minimum_required(VERSION 3.20)

project(UsbPortToggle LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)


# ============================================================
# SDL3
# ============================================================

set(SDL3_ROOT
    ${CMAKE_SOURCE_DIR}/SDL3
)


# ============================================================
# Application
# ============================================================

add_executable(UsbPortToggle
    src/main.cpp
    src/UsbDeviceManager.cpp
    src/GamerSection.cpp
)


# ============================================================
# Include directories
# ============================================================

target_include_directories(UsbPortToggle PRIVATE

    ${CMAKE_SOURCE_DIR}/src

    ${SDL3_ROOT}/include
)


# ============================================================
# Windows definitions
# ============================================================

target_compile_definitions(
    UsbPortToggle
    PRIVATE
    UNICODE
    _UNICODE
)


# ============================================================
# SDL3 library
# ============================================================

target_link_directories(
    UsbPortToggle
    PRIVATE
    ${SDL3_ROOT}/lib
)


# ============================================================
# Libraries
# ============================================================

target_link_libraries(
    UsbPortToggle
    PRIVATE

    SDL3

    setupapi
    cfgmgr32
    comctl32
)