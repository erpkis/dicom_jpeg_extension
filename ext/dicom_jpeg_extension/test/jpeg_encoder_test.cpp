#include <gtest/gtest.h>
#include <random>
#include <thread>
#include <vector>
#include <chrono>
#include <atomic>
#include <dcmtk/dcmdata/dcdatset.h>
#include <dcmtk/dcmdata/dcfilefo.h>
#include "../src/jpeg_encoder/jpeg_encoder.h"
#include "extension_main_class_test.h"

class JpegEncoderTest : public ExtensionMainClass {
    protected:
        // Helper: Create test RGB data with gradient pattern
        std::vector<uint8_t> create_test_rgb(int width, int height) {
            std::vector<uint8_t> rgb_data(width * height * 3);
            
            for (int y = 0; y < height; y++) {
                for (int x = 0; x < width; x++) {
                    int idx = (y * width + x) * 3;
                    rgb_data[idx + 0] = (x * 255) / width;   // R gradient
                    rgb_data[idx + 1] = (y * 255) / height;  // G gradient
                    rgb_data[idx + 2] = 128;                 // B constant
                }
            }
            
            return rgb_data;
        }
        // Helper: Check if data is valid JPEG
        
};

// ==================== BASIC FUNCTIONALITY TESTS ====================

TEST_F(JpegEncoderTest, ConvertRgbDicomToJpeg) {

    std::string path = test_data_dir_ + "valid_rgb.dcm";
    auto dicom_file = load_dicom(path);
    
    std::vector<uint8_t> jpeg = JpegEncoder::dicom_to_jpeg(
        dicom_file.dataset,
        path,
        90
    );
    
    ASSERT_FALSE(jpeg.empty()) << "JPEG data should not be empty";
    EXPECT_TRUE(is_valid_jpeg(jpeg)) << "Output should be valid JPEG";
    EXPECT_GT(jpeg.size(), 1000) << "JPEG should have reasonable size";
    
}

TEST_F(JpegEncoderTest, ConvertGrayscaleDicomToJpeg) {
    std::string path = test_data_dir_ + "valid_grayscale.dcm";
    auto dicom_file = load_dicom(path);
    
    std::vector<uint8_t> jpeg = JpegEncoder::dicom_to_jpeg(
        dicom_file.dataset,
        path,
        90
    );
    
    ASSERT_FALSE(jpeg.empty());
    EXPECT_TRUE(is_valid_jpeg(jpeg));
    EXPECT_GT(jpeg.size(), 1000);
}

TEST_F(JpegEncoderTest, EncodeRgbDataToJpeg) {
    const int width = 256;
    const int height = 256;
    std::vector<uint8_t> rgb_data = create_test_rgb(width, height);
    
    std::vector<uint8_t> jpeg = JpegEncoder::encode_to_jpeg(
        rgb_data.data(),
        width,
        height,
        90
    );
    
    ASSERT_FALSE(jpeg.empty());
    EXPECT_TRUE(is_valid_jpeg(jpeg));
    EXPECT_GT(jpeg.size(), 1000);
}

// ==================== QUALITY PARAMETER TESTS ====================

TEST_F(JpegEncoderTest, QualityAffectsOutputSize) {
    
    std::string path = test_data_dir_ + "valid_rgb.dcm";
    auto dicom_file = load_dicom(path);
    
    std::vector<uint8_t> jpeg_low = JpegEncoder::dicom_to_jpeg(
        dicom_file.dataset, path, 10
    );
    std::vector<uint8_t> jpeg_medium = JpegEncoder::dicom_to_jpeg(
        dicom_file.dataset, path, 50
    );
    std::vector<uint8_t> jpeg_high = JpegEncoder::dicom_to_jpeg(
        dicom_file.dataset, path, 95
    );
    
    EXPECT_TRUE(is_valid_jpeg(jpeg_low));
    EXPECT_TRUE(is_valid_jpeg(jpeg_medium));
    EXPECT_TRUE(is_valid_jpeg(jpeg_high));
    
    // Niższa jakość = mniejszy rozmiar
    EXPECT_LT(jpeg_low.size(), jpeg_medium.size());
    EXPECT_LT(jpeg_medium.size(), jpeg_high.size());
    
    std::cout << "Low quality (10): " << jpeg_low.size() << " bytes\n";
    std::cout << "Medium quality (50): " << jpeg_medium.size() << " bytes\n";
    std::cout << "High quality (95): " << jpeg_high.size() << " bytes\n";
}

TEST_F(JpegEncoderTest, DifferentQualityLevels) {
    const int width = 100;
    const int height = 100;
    std::vector<uint8_t> rgb_data = create_test_rgb(width, height);
    
    // różne poziomy jakości
    for (int quality : {1, 25, 50, 75, 100}) {
        std::vector<uint8_t> jpeg = JpegEncoder::encode_to_jpeg(
            rgb_data.data(), width, height, quality
        );
        
        EXPECT_FALSE(jpeg.empty()) << "Quality " << quality << " failed";
        EXPECT_TRUE(is_valid_jpeg(jpeg)) << "Quality " << quality << " invalid JPEG";
    }
}

// ==================== ERROR HANDLING TESTS ====================

TEST_F(JpegEncoderTest, ThrowsOnNullDataset) {
 
    std::string path = test_data_dir_ + "valid_rgb.dcm";
    
    EXPECT_THROW({
        JpegEncoder::dicom_to_jpeg(nullptr, path, 90);
    }, std::runtime_error);
}

TEST_F(JpegEncoderTest, ThrowsOnCorruptedDicom) {
    std::string path = test_data_dir_ + "corrupted.dcm";
    
    EXPECT_THROW({
        auto dicom_file = load_dicom(path);
        JpegEncoder::dicom_to_jpeg(dicom_file.dataset, path, 90);
    }, std::runtime_error);
}

TEST_F(JpegEncoderTest, ThrowsOnNullRgbData) {
    EXPECT_THROW({
        JpegEncoder::encode_to_jpeg(nullptr, 100, 100, 90);
    }, std::exception);
}

// ==================== EDGE CASES ====================

TEST_F(JpegEncoderTest, HandlesSmallImage) {
 
    const int width = 1;
    const int height = 1;
    std::vector<uint8_t> rgb_data = {255, 0, 0};  // Jeden czerwony piksel
    
    
    std::vector<uint8_t> jpeg = JpegEncoder::encode_to_jpeg(
        rgb_data.data(), width, height, 90
    );
    
    EXPECT_FALSE(jpeg.empty());
    EXPECT_TRUE(is_valid_jpeg(jpeg));
}

TEST_F(JpegEncoderTest, HandlesLargeImage) {

    const int width = 2048;
    const int height = 2048;
    std::vector<uint8_t> rgb_data = create_test_rgb(width, height);
    
    auto start = std::chrono::high_resolution_clock::now();
    
    std::vector<uint8_t> jpeg = JpegEncoder::encode_to_jpeg(
        rgb_data.data(), width, height, 90
    );
    
    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    
    EXPECT_FALSE(jpeg.empty());
    EXPECT_TRUE(is_valid_jpeg(jpeg));
 
    std::cout << "Large image conversion time: " << duration.count() << "ms\n";
}

// ==================== CONSISTENCY TESTS ====================

TEST_F(JpegEncoderTest, MultipleConversionsSameResult) {
    std::string path = test_data_dir_ + "valid_rgb.dcm";
    auto dicom_file = load_dicom(path);
    
    // wielokrotna konwersja tego samego pliku
    std::vector<uint8_t> jpeg1 = JpegEncoder::dicom_to_jpeg(
        dicom_file.dataset, path, 90
    );
    std::vector<uint8_t> jpeg2 = JpegEncoder::dicom_to_jpeg(
        dicom_file.dataset, path, 90
    );
    std::vector<uint8_t> jpeg3 = JpegEncoder::dicom_to_jpeg(
        dicom_file.dataset, path, 90
    );
    
    // Assert - wyniki powinny być identyczne
    EXPECT_EQ(jpeg1, jpeg2) << "Second conversion differs from first";
    EXPECT_EQ(jpeg2, jpeg3) << "Third conversion differs from second";
}

// ==================== THREAD SAFETY TESTS ====================

TEST_F(JpegEncoderTest, ConcurrentConversions) {
    const int num_threads = 10;
    std::string path = test_data_dir_ + "valid_rgb.dcm";
    // atomic żeby uniknąć race condition, jakby byl int to watki mogly by to modyfikowac jednoczesnie
    std::atomic<int> success{0};
    std::atomic<int> failures{0};
    
    std::vector<std::thread> threads;
    for (int i = 0; i < num_threads; i++) {
        // tworzenie wątku w vectorze i przez wyrazenie lambdy sprawienie że od razu się wykona
        // & w [] mówi o tym, że biore wszystkie zmienne co są zdefiniowane powyzej przez referencje, a zmienna path jest przechwytywana jakos wartosc
        // zmienna path musi byc przechwytywana przez wartosc bo to nalezy do dobrych praktyk, wątek może uruchomić się po wyjsciu z tego kodu (tutaj niby nie bo mam na dole t.join) ale to jest dobra praktyka, bo tak to bez tego t.join to będzie wisząca referencja - uzycie zmiennej ktora nie istnieje juz
        threads.emplace_back([&, path]() {
            try {
                auto dicom_file = load_dicom(path);
                
                std::vector<uint8_t> jpeg = JpegEncoder::dicom_to_jpeg(
                    dicom_file.dataset,
                    path,
                    90
                );
                
                if (is_valid_jpeg(jpeg)) {
                    success++;
                } else {
                    failures++;
                }
            } catch (...) {
                failures++;
            }
        });
    }
    
    // czekanie az wszystkie watki sie zakoncza
    for (auto& t : threads) {
        t.join();
    }
    
    std::cout << "Success: " << success << ", Failures: " << failures << std::endl;
    EXPECT_EQ(success, num_threads);
    EXPECT_EQ(failures, 0);
}

TEST_F(JpegEncoderTest, ConcurrentDifferentFiles) {
   
    std::vector<std::string> files = {
        test_data_dir_ + "valid_rgb.dcm",
        test_data_dir_ + "valid_grayscale.dcm"
    };
    
    const int num_threads = 20;
    std::atomic<bool> all_valid{true};
    

    std::vector<std::thread> threads;
    for (int i = 0; i < num_threads; i++) {
        threads.emplace_back([&, i]() {
            try {
                std::string file = files[i % files.size()];
                auto dicom_file = load_dicom(file);
                
                std::vector<uint8_t> jpeg = JpegEncoder::dicom_to_jpeg(
                    dicom_file.dataset,
                    file,
                    90
                );
                
                if (!is_valid_jpeg(jpeg)) {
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
}

TEST_F(JpegEncoderTest, ConcurrentEncode) {
    const int width = 200;
    const int height = 200;
    std::vector<uint8_t> rgb_data = create_test_rgb(width, height);
    
    const int num_threads = 10;
    std::vector<std::thread> threads;
    std::vector<std::vector<uint8_t>> results(num_threads);
    std::atomic<bool> all_valid{true};
    
    // wiele wątków koduje te same dane
    for (int i = 0; i < num_threads; i++) {
        threads.emplace_back([&, i]() {
            try {
                results[i] = JpegEncoder::encode_to_jpeg(
                    rgb_data.data(),
                    width,
                    height,
                    90
                );
                
                if (!is_valid_jpeg(results[i])) {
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
    
    // Wszystkie wyniki powinny być identyczne
    for (int i = 1; i < num_threads; i++) {
        EXPECT_EQ(results[0], results[i])
            << "Thread " << i << " produced different output";
    }
}

TEST_F(JpegEncoderTest, StressTest) {
    const int iterations = 50;
    const int num_threads = 5;
    std::string path = test_data_dir_ + "valid_rgb.dcm";
    std::atomic<int> total_conversions{0};
    
    std::vector<std::thread> threads;
    for (int t = 0; t < num_threads; t++) {
        threads.emplace_back([&, path]() {
            for (int i = 0; i < iterations; i++) {
                try {
                    auto dicom_file = load_dicom(path);
                    
                    std::vector<uint8_t> jpeg = JpegEncoder::dicom_to_jpeg(
                        dicom_file.dataset,
                        path,
                        90
                    );
                    
                    if (is_valid_jpeg(jpeg)) {
                        total_conversions++;
                    }
                } catch (...) {
                    // Ignore failures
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

TEST_F(JpegEncoderTest, AggressiveStressTest) {
    const int num_threads = 50;
    const int iterations = 100;

    std::vector<std::string> paths = {
        test_data_dir_ + "valid_grayscale.dcm",
        test_data_dir_ + "valid_rgb.dcm",
    };

    std::atomic<int> total{0};
    std::atomic<int> errors{0};

    std::vector<std::thread> threads;

    for (int t = 0; t < num_threads; t++) {
        threads.emplace_back([&, t]() {

            std::mt19937 rng(t + 1337);
            std::uniform_int_distribution<int> file_pick(0, paths.size()-1); //losowy plik
            std::uniform_int_distribution<int> sleep_rand(0, 3); // losowa wartosc opoznienia
            std::uniform_int_distribution<int> quality_rand(50, 100); // losowa wartosc quality od 50 do 100

            for (int i = 0; i < iterations; i++) {

                std::string path = paths[file_pick(rng)];

                try {
                    auto dicom_file = load_dicom(path);

                    std::this_thread::sleep_for(
                        std::chrono::milliseconds(sleep_rand(rng))
                    );

                    std::vector<uint8_t> jpeg = JpegEncoder::dicom_to_jpeg(
                        dicom_file.dataset,
                        path,
                        quality_rand(rng)
                    );

                    if (is_valid_jpeg(jpeg)) {
                        total++;
                    } else {
                        errors++;
                    }

                } catch (...) {
                    errors++;
                }
            }
        });
    }

    for (auto &t : threads)
        t.join();

    std::cout << "Success: " << total << ", errors: " << errors << std::endl;

    EXPECT_EQ(errors, 0);
}


TEST_F(JpegEncoderTest, MemoryStability) {
    std::string path = test_data_dir_ + "valid_rgb.dcm";
    const int iterations = 100;
    
    // nie powinno być wycieków pamięci
    EXPECT_NO_THROW({
        for (int i = 0; i < iterations; i++) {
            auto dicom_file = load_dicom(path);
            std::vector<uint8_t> jpeg = JpegEncoder::dicom_to_jpeg(
                dicom_file.dataset, path, 90
            );
        }
    });
}