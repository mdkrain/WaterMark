cmake_minimum_required(VERSION 3.16)
project(WaterMark VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find packages (vcpkg will handle the paths)
find_package(OpenCV REQUIRED)
find_package(exiv2 CONFIG REQUIRED)

# Source files
set(SOURCES
    src/main.cpp
    src/watermark.cpp
    src/exif_handler.cpp
    src/resource.rc
)

set(HEADERS
    src/watermark.h
    src/exif_handler.h
)

# Create executable
add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS})

# Link libraries
target_link_libraries(${PROJECT_NAME} PRIVATE
    ${OpenCV_LIBS}
    Exiv2::exiv2lib
)

# Include directories
target_include_directories(${PROJECT_NAME} PRIVATE
    ${OpenCV_INCLUDE_DIRS}
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)
if(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE /utf-8)
endif()
# Set output name
set_target_properties(${PROJECT_NAME} PROPERTIES
    OUTPUT_NAME "watermark"
)
