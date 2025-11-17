
#include "extension_main_class_test.h"
#include <dcmtk/dcmdata/dcdeftag.h>
#include <thread>
#include <vector>
#include "../src/sr_encoder/sr_encoder.h"

class SrEncoderTest : public ExtensionMainClass {};

TEST_F(SrEncoderTest, ConvertDicomTosr){
    std::string path = test_data_dir_ + "sr.dcm";
    auto dicom_file = load_dicom(path);
    
    std::vector<uint8_t> sr = SrEncoder::dicom_to_sr(
        dicom_file.dataset
    );
    
    std::string data(sr.begin(), sr.end());

    std::cout << data;

    ASSERT_FALSE(sr.empty()) << "sr data should not be empty";
    ASSERT_TRUE(is_valid_sr(sr));
};

TEST_F(SrEncoderTest, WhenDatasetIsNull){
    
    EXPECT_THROW({
        SrEncoder::dicom_to_sr(
            nullptr
        );
    }, std::runtime_error);
};

TEST_F(SrEncoderTest, WhenSrElementNullptr){
    std::string path = test_data_dir_ + "valid_rgb.dcm";
    auto dicom_file = load_dicom(path);
    EXPECT_THROW({
        SrEncoder::dicom_to_sr(
            dicom_file.dataset
        );
    }, std::runtime_error);
};

TEST_F(SrEncoderTest, MultipleExtractionsConsistent) {
    std::string path = test_data_dir_ + "sr.dcm";
    auto dicom_file = load_dicom(path);
    
    std::vector<uint8_t> sr1 = SrEncoder::dicom_to_sr(dicom_file.dataset);
    std::vector<uint8_t> sr2 = SrEncoder::dicom_to_sr(dicom_file.dataset);
    std::vector<uint8_t> sr3 = SrEncoder::dicom_to_sr(dicom_file.dataset);
    
    EXPECT_EQ(sr1, sr2) << "Second extraction differs";
    EXPECT_EQ(sr2, sr3) << "Third extraction differs";
}

TEST_F(SrEncoderTest, ThreadSafety){
    const int num_threads = 10;
    std::string path = test_data_dir_ + "sr.dcm";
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
                
                std::vector<uint8_t> sr = SrEncoder::dicom_to_sr(
                    dicom_file.dataset
                );
                
                if(is_valid_sr(sr)){
                    success++;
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
};

TEST_F(SrEncoderTest, StressTest) {
    const int iterations = 50;
    const int num_threads = 5;
    std::string path = test_data_dir_ + "sr.dcm";
    std::atomic<int> total_conversions{0};
    
    std::vector<std::thread> threads;
    for (int t = 0; t < num_threads; t++) {
        threads.emplace_back([&, path]() {
            for (int i = 0; i < iterations; i++) {
                try {
                    auto dicom_file = load_dicom(path);
                    
                    std::vector<uint8_t> sr = SrEncoder::dicom_to_sr(
                        dicom_file.dataset
                    );
                    if(is_valid_sr(sr)){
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