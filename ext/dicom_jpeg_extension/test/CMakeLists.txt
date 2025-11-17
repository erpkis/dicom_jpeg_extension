# test/CMakeLists.txt
cmake_minimum_required(VERSION 3.14)
project(dicom_converter_tests)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find packages
find_package(GTest REQUIRED)
find_package(Threads REQUIRED)
find_package(DCMTK REQUIRED)
find_package(JPEG REQUIRED)

# Include directories
include_directories(
    ${GTEST_INCLUDE_DIRS}
    ${DCMTK_INCLUDE_DIRS}
    ${CMAKE_SOURCE_DIR}/include
)

# Source files
set(TEST_SOURCES
    dicom_image_conventer_test.cpp
    ../src/DicomImageConventer.cpp
    jpeg_encoder_test.cpp
    ../src/jpeg_encoder/JpegEncoder.cpp
    pdf_encoder_test.cpp
    ../src/pdf_encoder/PdfEncoder.cpp
    sr_encoder_test.cpp
    ../src/sr_encoder/SrEncoder.cpp
)

# Test executable
add_executable(converter_tests ${TEST_SOURCES})

# Link libraries
target_link_libraries(converter_tests
    ${GTEST_BOTH_LIBRARIES}
    ${DCMTK_LIBRARIES}
    ${JPEG_LIBRARIES}
    Threads::Threads
    dcmdata
    dcmimgle
    ofstd
    oflog
    dcmjpeg
    ijg8
    ijg12
    ijg16
)

# Enable testing
enable_testing()
add_test(NAME ConverterTests COMMAND converter_tests)

# Coverage (optional)
option(ENABLE_COVERAGE "Enable coverage reporting" OFF)
if(ENABLE_COVERAGE)
    target_compile_options(converter_tests PRIVATE --coverage)
    target_link_options(converter_tests PRIVATE --coverage)
endif()