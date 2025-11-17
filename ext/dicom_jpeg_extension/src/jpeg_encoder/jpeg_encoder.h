#ifndef JPEG_ENCODER_H
#define JPEG_ENCODER_H

#include <dcmtk/dcmdata/dcdatset.h>
class JpegEncoder {
  public:
  // klasa utility nie potrzeba konstruktorow
    JpegEncoder() = delete;
    JpegEncoder(const JpegEncoder&) = delete;
    JpegEncoder& operator=(const JpegEncoder&) = delete;
    
    static std::vector<uint8_t> dicom_to_jpeg(DcmDataset* dataset, const std::string& dicom_path, int quality);
    static std::vector<uint8_t> encode_to_jpeg(const uint8_t* rgb_data, int width, int height, int quality);
};

#endif