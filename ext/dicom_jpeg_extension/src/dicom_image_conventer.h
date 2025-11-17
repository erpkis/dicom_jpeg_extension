#ifndef DICOM_IMAGE_CONVENTER_H
#define DICOM_IMAGE_CONVENTER_H


#include <dcmtk/dcmdata/dcdatset.h>
#include <mutex>
#include <string>
#include <vector>

enum class DicomContentType {
  IMAGE,
  DOC,
  PDF,
  SR,
  INVALID
};

struct ConversionResult {
  std::vector<uint8_t> data;
  std::string content_type;
};

class DicomImageConverter {
  private:
    std::string dicom_path;
    int quality;
    
    static bool codex_registered; // dcmtk codecs
    static std::mutex codex_mutex; // raz zainicjalizuj codeki
    static std::mutex dcmtk_mutex; // blokowanie żeby nie bylo race condition

  public:
    DicomImageConverter(const std::string& dicom_path, int quality = 90);
    ~DicomImageConverter();
    void ensure_codecs_registered();
    ConversionResult extract_dicom();
    DicomContentType detect_content(DcmDataset* dataset);
};

#endif