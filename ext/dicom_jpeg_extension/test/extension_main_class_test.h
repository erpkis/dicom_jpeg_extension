#ifndef EXTENSION_MAIN_CLASS_H
#define EXTENSION_MAIN_CLASS_H

#include <dcmtk/dcmdata/dcfilefo.h>
#include <gtest/gtest.h>

class ExtensionMainClass : public ::testing::Test {
    protected:
    std::string test_data_dir_;

    void SetUp() override {
        test_data_dir_ = "../test_data/";
        
        // Verify test files exist
        ASSERT_TRUE(std::ifstream(test_data_dir_ + "valid_rgb.dcm").good())
            << "Test data not found!";
    }
        
    void TearDown() override {}
    
    // Helper: Load DICOM file and return dataset
    struct DicomFile {
        DcmFileFormat fileformat;
        DcmDataset* dataset;
    };
    
    DicomFile load_dicom(const std::string& path) {
        DicomFile file;
        OFCondition status = file.fileformat.loadFile(path.c_str());
        
        if (status.bad()) {
            throw std::runtime_error("Failed to load DICOM file: " + path);
        }
        
        file.dataset = file.fileformat.getDataset();
        return file;
    }
    bool is_valid_jpeg(const std::vector<uint8_t>& data) {
        if (data.size() < 3) return false;
        return data[0] == 0xFF && data[1] == 0xD8 && data[2] == 0xFF;// sprawdzenie wartości markera (początek jpeg ma 0xFF a nastepny marker 0xD8)
    }

    bool is_valid_pdf(const std::vector<uint8_t>& data) {
        if (data.size() < 5) return false;
        // PDF magic bytes: "%PDF-"
        return data[0] == '%' && 
            data[1] == 'P' && 
            data[2] == 'D' && 
            data[3] == 'F' && 
            data[4] == '-';
    }

    bool is_valid_sr(const std::vector<uint8_t>& data){
        if (data.size() < 15) return false;
    
        std::string html(data.begin(), data.end());
        
        // Check for HTML5 doctype
        if (html.find("<!DOCTYPE html>") == std::string::npos) {
            return false;
        }

        return true;
    };
};

#endif