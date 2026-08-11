cmake_minimum_required(VERSION 3.20)

project(UsbPortToggle LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(UsbPortToggle WIN32
    src/main.cpp
    src/UsbDeviceManager.cpp
    src/UsbPortToggle.rc
)

target_include_directories(UsbPortToggle PRIVATE
    ${CMAKE_SOURCE_DIR}/src
)

target_compile_definitions(UsbPortToggle PRIVATE UNICODE _UNICODE)
target_link_libraries(UsbPortToggle PRIVATE setupapi cfgmgr32 comctl32)
