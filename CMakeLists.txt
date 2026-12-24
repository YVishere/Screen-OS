cmake_minimum_required(VERSION 3.28.0)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(screenOS)

target_include_directories(app 
    PRIVATE 
        inc
)

target_sources(app 
    PRIVATE 
        src/main.cpp
        src/IOManagement.cpp
        src/SD_intf.cpp
        src/inputs.cpp
        src/display/display.cpp
        src/display/text.cpp
        src/display/fps.cpp
        src/display/fileBrowser.cpp
        src/display/fileViewer.cpp
)
