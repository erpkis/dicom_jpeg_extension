#include <gtest/gtest.h>
#include <thread>
#include <vector>
#include <chrono>
#include <atomic>
#include <dcmtk/dcmdata/dcdatset.h>
#include <dcmtk/dcmdata/dcfilefo.h>
#include <dcmtk/dcmdata/dcdeftag.h>
#include "../src/dicom_image_conventer.h"
#include "extension_main_class_test.h"

class DicomImageConverterTest : public ExtensionMainClass {
    protected:
        DcmDataset* get_dataset(const std::string& path, DcmFileFormat& fileformat) {
            OFCondition status = fileformat.loadFile(path.c_str());
            if (status.bad()) {
                throw std::runtime_error("Failed to load DICOM file");
            }
            return fileformat.getDataset();
        }
};

// ==================== CONSTRUCTOR TESTS ====================

TEST_F(DicomImageConverterTest, ConstructorAcceptsValidQuality) {
    EXPECT_NO_THROW({
        DicomImageConverter converter(test_data_dir_ + "valid_rgb.dcm", 1);
    });
    
    EXPECT_NO_THROW({
        DicomImageConverter converter(test_data_dir_ + "valid_rgb.dcm", 50);
    });
    
    EXPECT_NO_THROW({
        DicomImageConverter converter(test_data_dir_ + "valid_rgb.dcm", 100);
    });
}

TEST_F(DicomImageConverterTest, ConstructorRejectsInvalidQuality) {
    EXPECT_THROW({
        DicomImageConverter converter(test_data_dir_ + "valid_rgb.dcm", 0);
    }, std::invalid_argument);
    
    EXPECT_THROW({
        DicomImageConverter converter(test_data_dir_ + "valid_rgb.dcm", -10);
    }, std::invalid_argument);
    
    // quality > 100
    EXPECT_THROW({
        DicomImageConverter converter(test_data_dir_ + "valid_rgb.dcm", 101);
    }, std::invalid_argument);
    
}

TEST_F(DicomImageConverterTest, ConstructorAcceptsAnyPath) {
    EXPECT_NO_THROW({
        DicomImageConverter converter("nonexistent.dcm", 90);
    });
    
    EXPECT_NO_THROW({
        DicomImageConverter converter("", 90);
    });
    
    EXPECT_NO_THROW({
        DicomImageConverter converter("/very/long/path/to/file.dcm", 90);
    });
}

// ==================== CONTENT TYPE DETECTION TESTS ====================

TEST_F(DicomImageConverterTest, DetectsImageContent) {
    std::string path = test_data_dir_ + "valid_rgb.dcm";
    DicomImageConverter converter(path, 90);
    DcmFileFormat fileformat;
    DcmDataset* dataset = get_dataset(path, fileformat);
    
    
    DicomContentType type = converter.detect_content(dataset);
    
    
    EXPECT_EQ(type, DicomContentType::IMAGE);
}

TEST_F(DicomImageConverterTest, DetectsGrayscaleImageContent) {
    
    std::string path = test_data_dir_ + "valid_grayscale.dcm";
    DicomImageConverter converter(path, 90);
    DcmFileFormat fileformat;
    DcmDataset* dataset = get_dataset(path, fileformat);
    
    
    DicomContentType type = converter.detect_content(dataset);
    
    
    EXPECT_EQ(type, DicomContentType::IMAGE);
}

TEST_F(DicomImageConverterTest, DetectsPdfContent) {
    
    std::string path = test_data_dir_ + "ot_pdf.dcm";
    DicomImageConverter converter(path, 90);
    DcmFileFormat fileformat;
    DcmDataset* dataset = get_dataset(path, fileformat);
    
    
    DicomContentType type = converter.detect_content(dataset);
    
    
    EXPECT_EQ(type, DicomContentType::PDF);
}

TEST_F(DicomImageConverterTest, DetectsStructuredReportContent) {
    
    std::string path = test_data_dir_ + "sr.dcm";
    DicomImageConverter converter(path, 90);
    DcmFileFormat fileformat;
    DcmDataset* dataset = get_dataset(path, fileformat);
    
    
    DicomContentType type = converter.detect_content(dataset);
    
    
    EXPECT_EQ(type, DicomContentType::SR);
}

// ==================== EXTRACT_DICOM INTEGRATION TESTS ====================

TEST_F(DicomImageConverterTest, ExtractsImageAsJpeg) {
    
    std::string path = test_data_dir_ + "valid_rgb.dcm";
    DicomImageConverter converter(path, 90);
    
    
    ConversionResult result = converter.extract_dicom();
    
    
    EXPECT_EQ(result.content_type, "image/jpeg");
    ASSERT_FALSE(result.data.empty());
    EXPECT_TRUE(is_valid_jpeg(result.data));
}

TEST_F(DicomImageConverterTest, ExtractsGrayscaleImageAsJpeg) {
    
    std::string path = test_data_dir_ + "valid_grayscale.dcm";
    DicomImageConverter converter(path, 90);
    
    
    ConversionResult result = converter.extract_dicom();
    
    
    EXPECT_EQ(result.content_type, "image/jpeg");
    ASSERT_FALSE(result.data.empty());
    EXPECT_TRUE(is_valid_jpeg(result.data));
}

TEST_F(DicomImageConverterTest, ExtractsPdfDocument) {
    
    std::string path = test_data_dir_ + "ot_pdf.dcm";
    DicomImageConverter converter(path, 90);
    
    
    ConversionResult result = converter.extract_dicom();
    
    
    EXPECT_EQ(result.content_type, "application/pdf");
    ASSERT_FALSE(result.data.empty());
    EXPECT_TRUE(is_valid_pdf(result.data));
}

TEST_F(DicomImageConverterTest, ExtractsDocumentAsPdf) {
    
    std::string path = test_data_dir_ + "doc.dcm";
    DicomImageConverter converter(path, 90);
    
    
    ConversionResult result = converter.extract_dicom();
    
    
    EXPECT_EQ(result.content_type, "application/pdf");
    ASSERT_FALSE(result.data.empty());
    EXPECT_TRUE(is_valid_pdf(result.data));
}

TEST_F(DicomImageConverterTest, ExtractsStructuredReportAsHtml) {
    
    std::string path = test_data_dir_ + "sr.dcm";
    DicomImageConverter converter(path, 90);
    
    
    ConversionResult result = converter.extract_dicom();
    
    
    EXPECT_EQ(result.content_type, "text/html");
    ASSERT_FALSE(result.data.empty());
    EXPECT_TRUE(is_valid_sr(result.data));
}

TEST_F(DicomImageConverterTest, QualityParameterAffectsJpegSize) {
    
    std::string path = test_data_dir_ + "valid_rgb.dcm";
    DicomImageConverter converter_low(path, 30);
    DicomImageConverter converter_high(path, 95);
    
    
    ConversionResult result_low = converter_low.extract_dicom();
    ConversionResult result_high = converter_high.extract_dicom();
    
    
    EXPECT_TRUE(is_valid_jpeg(result_low.data));
    EXPECT_TRUE(is_valid_jpeg(result_high.data));
    EXPECT_LT(result_low.data.size(), result_high.data.size())
        << "Lower quality should produce smaller file";
}

// ==================== ERROR HANDLING TESTS ====================

TEST_F(DicomImageConverterTest, ThrowsOnNonexistentFile) {
    
    std::string path = test_data_dir_ + "nonexistent.dcm";
    DicomImageConverter converter(path, 90);
    
    
    EXPECT_THROW({
        converter.extract_dicom();
    }, std::runtime_error);
}

TEST_F(DicomImageConverterTest, ThrowsOnCorruptedFile) {
    
    std::string path = test_data_dir_ + "corrupted.dcm";
    DicomImageConverter converter(path, 90);
    
    
    EXPECT_THROW({
        converter.extract_dicom();
    }, std::runtime_error);
}


TEST_F(DicomImageConverterTest, ThrowsOnEmptyPath) {
    
    DicomImageConverter converter("", 90);
    
    
    EXPECT_THROW({
        converter.extract_dicom();
    }, std::runtime_error);
}

// ==================== CONSISTENCY TESTS ====================

TEST_F(DicomImageConverterTest, MultipleExtractionsProduceSameResult) {
    
    std::string path = test_data_dir_ + "valid_rgb.dcm";
    DicomImageConverter converter(path, 90);
    
    
    ConversionResult result1 = converter.extract_dicom();
    ConversionResult result2 = converter.extract_dicom();
    ConversionResult result3 = converter.extract_dicom();
    
    
    EXPECT_EQ(result1.content_type, result2.content_type);
    EXPECT_EQ(result1.data, result2.data);
    EXPECT_EQ(result2.data, result3.data);
}

TEST_F(DicomImageConverterTest, DifferentInstancesSameResult) {
    
    std::string path = test_data_dir_ + "valid_rgb.dcm";
    DicomImageConverter converter1(path, 90);
    DicomImageConverter converter2(path, 90);
    
    
    ConversionResult result1 = converter1.extract_dicom();
    ConversionResult result2 = converter2.extract_dicom();
    
    
    EXPECT_EQ(result1.content_type, result2.content_type);
    EXPECT_EQ(result1.data, result2.data);
}

// ==================== CODEC REGISTRATION TESTS ====================

TEST_F(DicomImageConverterTest, CodecRegistrationIsSingleton) {
    DicomImageConverter converter1(test_data_dir_ + "valid_rgb.dcm", 90);
    DicomImageConverter converter2(test_data_dir_ + "valid_grayscale.dcm", 80);
    DicomImageConverter converter3(test_data_dir_ + "ot_pdf.dcm", 70);
    
    EXPECT_NO_THROW({
        ConversionResult r1 = converter1.extract_dicom();
        ConversionResult r2 = converter2.extract_dicom();
        // PDF doesn't need codecs, but should still work
        ConversionResult r3 = converter3.extract_dicom();
    });
}

TEST_F(DicomImageConverterTest, CodecRegistrationIsThreadSafe) {
    
    const int num_threads = 10;
    std::vector<std::thread> threads;
    std::atomic<int> success{0};
    
    for (int i = 0; i < num_threads; i++) {
        threads.emplace_back([&, i]() {
            try {
                std::string path = (i % 2 == 0) 
                    ? test_data_dir_ + "valid_rgb.dcm"
                    : test_data_dir_ + "valid_grayscale.dcm";
                
                DicomImageConverter converter(path, 90);
                ConversionResult result = converter.extract_dicom();
                
                if (is_valid_jpeg(result.data)) {
                    success++;
                }
            } catch (...) {
                // Failure
            }
        });
    }
    
    for (auto& t : threads) {
        t.join();
    }
    
    
    EXPECT_EQ(success, num_threads);
}

// ==================== THREAD SAFETY TESTS ====================

TEST_F(DicomImageConverterTest, ConcurrentExtractionsSameInstance) {
    
    std::string path = test_data_dir_ + "valid_rgb.dcm";
    DicomImageConverter converter(path, 90);
    
    const int num_threads = 10;
    std::vector<std::thread> threads;
    std::vector<ConversionResult> results(num_threads);
    std::atomic<bool> all_valid{true};
    
    for (int i = 0; i < num_threads; i++) {
        threads.emplace_back([&, i]() {
            try {
                results[i] = converter.extract_dicom();
                
                if (results[i].content_type != "image/jpeg" || 
                    !is_valid_jpeg(results[i].data)) {
                    all_valid = false;
                }
            } catch (...) {
                all_valid = false;
            }
        });
    }
    
    for (auto& thread : threads) {
        thread.join();
    }
    
    
    EXPECT_TRUE(all_valid);
    
    // All results should be identical (mutex protects extract_dicom)
    for (int i = 1; i < num_threads; i++) {
        EXPECT_EQ(results[0].data, results[i].data)
            << "Thread " << i << " produced different output";
    }
}

TEST_F(DicomImageConverterTest, ConcurrentExtractionsMultipleInstances) {
    
    const int num_threads = 20;
    std::atomic<int> success{0};
    std::atomic<int> failures{0};
    
    std::vector<std::thread> threads;
    for (int i = 0; i < num_threads; i++) {
        threads.emplace_back([&, i]() {
            try {
                std::string path = (i % 3 == 0) 
                    ? test_data_dir_ + "valid_rgb.dcm"
                    : (i % 3 == 1)
                    ? test_data_dir_ + "valid_grayscale.dcm"
                    : test_data_dir_ + "ot_pdf.dcm";
                
                DicomImageConverter converter(path, 90);
                ConversionResult result = converter.extract_dicom();
                
                bool valid = false;
                if (result.content_type == "image/jpeg") {
                    valid = is_valid_jpeg(result.data);
                } else if (result.content_type == "application/pdf") {
                    valid = is_valid_pdf(result.data);
                }
                
                if (valid) {
                    success++;
                } else {
                    failures++;
                }
            } catch (...) {
                failures++;
            }
        });
    }
    
    for (auto& t : threads) {
        t.join();
    }
    
    
    std::cout << "Success: " << success << ", Failures: " << failures << std::endl;
    EXPECT_GT(success, 0);
    EXPECT_LT(failures, num_threads / 2) << "Too many failures";
}

TEST_F(DicomImageConverterTest, ConcurrentMixedContentTypes) {
    
    std::vector<std::string> files = {
        test_data_dir_ + "valid_rgb.dcm",      // IMAGE -> JPEG
        test_data_dir_ + "valid_grayscale.dcm", // IMAGE -> JPEG
        test_data_dir_ + "ot_pdf.dcm",         // PDF -> PDF
        test_data_dir_ + "sr.dcm"              // SR -> HTML
    };
    
    const int iterations_per_file = 5;
    std::atomic<int> total_success{0};
    std::atomic<int> total_failures{0};
    
    
    std::vector<std::thread> threads;
    for (const auto& file : files) {
        for (int i = 0; i < iterations_per_file; i++) {
            threads.emplace_back([&, file]() {
                try {
                    DicomImageConverter converter(file, 90);
                    ConversionResult result = converter.extract_dicom();
                    
                    bool valid = false;
                    if (result.content_type == "image/jpeg") {
                        valid = is_valid_jpeg(result.data);
                    } else if (result.content_type == "application/pdf") {
                        valid = is_valid_pdf(result.data);
                    } else if (result.content_type == "text/html") {
                        valid = is_valid_sr(result.data);
                    }
                    
                    if (valid) {
                        total_success++;
                    } else {
                        total_failures++;
                    }
                } catch (...) {
                    total_failures++;
                }
            });
        }
    }
    
    for (auto& t : threads) {
        t.join();
    }
    
    
    int expected = files.size() * iterations_per_file;
    std::cout << "Total: " << total_success << "/" << expected << std::endl;
    EXPECT_EQ(total_success, expected);
    EXPECT_EQ(total_failures, 0);
}

TEST_F(DicomImageConverterTest, StressTest) {
    
    const int iterations = 30;
    const int num_threads = 5;
    std::string path = test_data_dir_ + "valid_rgb.dcm";
    std::atomic<int> total_conversions{0};
    
    
    std::vector<std::thread> threads;
    for (int t = 0; t < num_threads; t++) {
        threads.emplace_back([&]() {
            for (int i = 0; i < iterations; i++) {
                try {
                    DicomImageConverter converter(path, 90);
                    ConversionResult result = converter.extract_dicom();
                    
                    if (is_valid_jpeg(result.data)) {
                        total_conversions++;
                    }
                } catch (...) {
                    // Ignore
                }
            }
        });
    }
    
    for (auto& t : threads) {
        t.join();
    }
    
    
    int expected = iterations * num_threads;
    std::cout << "Total conversions: " << total_conversions << "/" << expected << std::endl;
    EXPECT_EQ(total_conversions, expected);
}

// ==================== PERFORMANCE TESTS ====================

TEST_F(DicomImageConverterTest, ExtractionPerformanceImage) {
    
    std::string path = test_data_dir_ + "valid_rgb.dcm";
    DicomImageConverter converter(path, 90);
    const int iterations = 10;
    
    
    auto start = std::chrono::high_resolution_clock::now();
    
    for (int i = 0; i < iterations; i++) {
        ConversionResult result = converter.extract_dicom();
    }
    
    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    double avg_time = duration.count() / static_cast<double>(iterations);
    
    
    EXPECT_LT(avg_time, 500) << "Average time: " << avg_time << "ms";
    
    std::cout << "Average image extraction time: " << avg_time << "ms" << std::endl;
}

TEST_F(DicomImageConverterTest, ExtractionPerformancePdf) {
    
    std::string path = test_data_dir_ + "ot_pdf.dcm";
    DicomImageConverter converter(path, 90);
    const int iterations = 50;
    
    
    auto start = std::chrono::high_resolution_clock::now();
    
    for (int i = 0; i < iterations; i++) {
        ConversionResult result = converter.extract_dicom();
    }
    
    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    double avg_time = duration.count() / static_cast<double>(iterations);
    
    
    EXPECT_LT(avg_time, 100) << "Average time: " << avg_time << "ms";
    
    std::cout << "Average PDF extraction time: " << avg_time << "ms" << std::endl;
}

TEST_F(DicomImageConverterTest, MemoryStability) {
    
    std::string path = test_data_dir_ + "valid_rgb.dcm";
    const int iterations = 100;
    
    EXPECT_NO_THROW({
        for (int i = 0; i < iterations; i++) {
            DicomImageConverter converter(path, 90);
            ConversionResult result = converter.extract_dicom();
        }
    });
}

// ==================== EDGE CASES ====================

TEST_F(DicomImageConverterTest, HandlesVeryLongPath) {
    
    std::string long_path(500, 'a');
    long_path += ".dcm";
    
    EXPECT_NO_THROW({
        DicomImageConverter converter(long_path, 90);
    });
}

TEST_F(DicomImageConverterTest, HandlesSpecialCharactersInPath) {
    
    std::string special_path = "/tmp/test file with spaces.dcm";
    
    
    EXPECT_NO_THROW({
        DicomImageConverter converter(special_path, 90);
    });
}

TEST_F(DicomImageConverterTest, HandlesMultipleConverterInstances) {
    std::vector<std::unique_ptr<DicomImageConverter>> converters;
    
    for (int i = 0; i < 100; i++) {
        converters.push_back(
            std::make_unique<DicomImageConverter>(
                test_data_dir_ + "valid_rgb.dcm", 
                50 + (i % 50)  // Quality 50-99
            )
        );
    }

    EXPECT_EQ(converters.size(), 100);
    
    // Extract from random converters
    EXPECT_NO_THROW({
        ConversionResult r1 = converters[0]->extract_dicom();
        ConversionResult r2 = converters[50]->extract_dicom();
        ConversionResult r3 = converters[99]->extract_dicom();
    });
}

// ==================== ROUTING TESTS ====================

TEST_F(DicomImageConverterTest, RoutesToCorrectEncoderForImage) {
    
    std::string path = test_data_dir_ + "valid_rgb.dcm";
    DicomImageConverter converter(path, 90);
    
    
    ConversionResult result = converter.extract_dicom();
    
    EXPECT_EQ(result.content_type, "image/jpeg");
    EXPECT_TRUE(is_valid_jpeg(result.data));
}

TEST_F(DicomImageConverterTest, RoutesToCorrectEncoderForPdf) {
    
    std::string path = test_data_dir_ + "ot_pdf.dcm";
    DicomImageConverter converter(path, 90);
    
    
    ConversionResult result = converter.extract_dicom();
    
    EXPECT_EQ(result.content_type, "application/pdf");
    EXPECT_TRUE(is_valid_pdf(result.data));
}

TEST_F(DicomImageConverterTest, RoutesToCorrectEncoderForSr) {
    
    std::string path = test_data_dir_ + "sr.dcm";
    DicomImageConverter converter(path, 90);
    
    
    ConversionResult result = converter.extract_dicom();
    
    EXPECT_EQ(result.content_type, "text/html");
    EXPECT_TRUE(is_valid_sr(result.data));
}

TEST_F(DicomImageConverterTest, RoutesToCorrectEncoderForDoc) {
    
    std::string path = test_data_dir_ + "doc.dcm";
    DicomImageConverter converter(path, 90);
    
    
    ConversionResult result = converter.extract_dicom();
    
    EXPECT_EQ(result.content_type, "application/pdf");
    EXPECT_TRUE(is_valid_pdf(result.data));
}

// ==================== MAIN ====================

int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}