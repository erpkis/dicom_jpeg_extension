#include <dcmtk/dcmdata/dcdeftag.h>
#include <gtest/gtest.h>
#include <stdexcept>
#include <thread>
#include <vector>
#include <atomic>
#include <dcmtk/dcmdata/dcdatset.h>
#include <dcmtk/dcmdata/dcfilefo.h>
#include "../src/pdf_encoder/pdf_encoder.h"
#include "extension_main_class_test.h"


class PdfEncoderTest : public ExtensionMainClass {};

TEST_F(PdfEncoderTest, ConvertDicomToPdf){
    std::string path = test_data_dir_ + "ot_pdf.dcm";
    auto dicom_file = load_dicom(path);
    
    std::vector<uint8_t> pdf = PdfEncoder::extract_dicom_to_pdf(
        dicom_file.dataset
    );
    
    DcmElement* doc_element = nullptr;
    dicom_file.dataset->findAndGetElement(DCM_EncapsulatedDocument, doc_element);
    unsigned long expected_size = doc_element->getLength();

    ASSERT_FALSE(pdf.empty()) << "PDF data should not be empty";
    ASSERT_TRUE(is_valid_pdf(pdf));
    EXPECT_EQ(pdf.size(), expected_size);
};

TEST_F(PdfEncoderTest, WhenDatasetIsNull){
    
    EXPECT_THROW({
        PdfEncoder::extract_dicom_to_pdf(
            nullptr
        );
    }, std::runtime_error);
};

TEST_F(PdfEncoderTest, WhenDocElementNullptr){
    std::string path = test_data_dir_ + "valid_rgb.dcm";
    auto dicom_file = load_dicom(path);
    EXPECT_THROW({
        PdfEncoder::extract_dicom_to_pdf(
            dicom_file.dataset
        );
    }, std::runtime_error);
};

TEST_F(PdfEncoderTest, MultipleExtractionsConsistent) {
    std::string path = test_data_dir_ + "ot_pdf.dcm";
    auto dicom_file = load_dicom(path);
    
    std::vector<uint8_t> pdf1 = PdfEncoder::extract_dicom_to_pdf(dicom_file.dataset);
    std::vector<uint8_t> pdf2 = PdfEncoder::extract_dicom_to_pdf(dicom_file.dataset);
    std::vector<uint8_t> pdf3 = PdfEncoder::extract_dicom_to_pdf(dicom_file.dataset);
    
    EXPECT_EQ(pdf1, pdf2) << "Second extraction differs";
    EXPECT_EQ(pdf2, pdf3) << "Third extraction differs";
}

TEST_F(PdfEncoderTest, ThreadSafety){
    const int num_threads = 10;
    std::string path = test_data_dir_ + "doc.dcm";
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
                
                std::vector<uint8_t> pdf = PdfEncoder::extract_dicom_to_pdf(
                    dicom_file.dataset
                );
                
                if(is_valid_pdf(pdf)){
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

TEST_F(PdfEncoderTest, StressTest) {
    const int iterations = 50;
    const int num_threads = 5;
    std::string path = test_data_dir_ + "ot_pdf.dcm";
    std::atomic<int> total_conversions{0};
    
    std::vector<std::thread> threads;
    for (int t = 0; t < num_threads; t++) {
        threads.emplace_back([&, path]() {
            for (int i = 0; i < iterations; i++) {
                try {
                    auto dicom_file = load_dicom(path);
                    
                    std::vector<uint8_t> pdf = PdfEncoder::extract_dicom_to_pdf(
                        dicom_file.dataset
                    );
                    if(is_valid_pdf(pdf)){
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